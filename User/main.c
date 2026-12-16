#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "delay.h"
#include "usart.h"
#include "bsp_dht11.h"

/* ==========================================================================
 * DHT11 温湿度实时监测（串口输出）—— 野火 指南者 STM32F103VE
 *
 *   DHT11  DATA -> PE6，板载温湿度接口，模块有洞的一面朝板外插
 *   USART1 PA9(TX)/PA10(RX) -> 115200-8-N-1，插上板子的 USB 转串口就能看
 *   上电等 2s，然后连读两次（第一次是传感器上一轮的值，丢弃），之后每 2.5s 采一次
 *   失败自动重试 3 次，两次通信间隔始终 >= 2s（说明书要求）
 *   LED(PB5) 500ms 闪烁 = 程序在跑（心跳）
 *   K1(PA0) 按下 = 不等周期，立即采一次
 *   K2(PC13) 保留原蜂鸣器档位切换，本程序默认静音
 *
 * 串口输出只发 ASCII，任何串口助手都不会乱码：
 *   #12  T=23.0C  H=45%RH
 * ========================================================================== */

#define PRINT_PERIOD_MS     2500U        /* 采样周期 2.5s：说明书要求两次间隔 >=2s，留点余量 */
#define MIN_GAP_MS          2000U        /* 两次通信的最小间隔（硬约束，低于它数据会不准） */
#define POWER_UP_WAIT_MS    2000U        /* 上电后等 2s 再通信，让传感器稳定 */
#define READ_RETRY          3U           /* 一次采样最多试 3 遍              */

/* ---------------- 文本常量（uint8_t 数组，不用字符串库） ---------------- */
static const uint8_t T_LINE[]  = "----------------------------------------------";
static const uint8_t T_B1[]    = " DHT11 Temperature & Humidity Monitor";
static const uint8_t T_B2[]    = " Board : STM32F103VE 72MHz (EmbedFire ZhiNanZhe)";
static const uint8_t T_B3[]    = " Sensor: DHT11, DATA -> PE6 (onboard TH socket)";
static const uint8_t T_B4[]    = " UART  : USART1 PA9/PA10, 115200-8-N-1";
static const uint8_t T_B5[]    = " Period: 2.5s (min gap 2s)   K1(PA0) = read now";
static const uint8_t T_B6[]    = " Format: #n  T=xx.xC  H=xx%RH";

static const uint8_t T_HASH[]  = "#";
static const uint8_t T_T[]     = "  T=";
static const uint8_t T_DOT[]   = ".";
static const uint8_t T_C[]     = "C";
static const uint8_t T_H[]     = "  H=";
static const uint8_t T_RH[]    = "%RH";
static const uint8_t T_SP[]    = "  ";
static const uint8_t T_FAIL[]  = "FAIL: no response / checksum error"
                                 " -> check DATA on PE6 and 4.7k pull-up";
static const uint8_t T_FIRST[] = " First read: ";
static const uint8_t T_OK[]    = "OK";
static const uint8_t T_NG[]    = "no sensor";
static const uint8_t T_CRLF[]  = "\r\n";

#define SEND(t)   USART_SendBytes((const uint8_t *)(t), (uint16_t)(sizeof(t) - 1U))

/* ---------------- 全局状态 ---------------- */
static volatile uint32_t s_ms    = 0U;      /* SysTick 累计毫秒 */
static volatile uint8_t  s_force = 0U;      /* K1 触发立即采样 */

/* ---------------- 毫秒等待：以 SysTick 时基为准，等待期间串口照常收发 ---------------- */
static void WaitMs(uint32_t ms)
{
    uint32_t start = s_ms;

    while ((uint32_t)(s_ms - start) < ms)
        USART_Process();          /* 等待时顺手处理串口，别把接收缓冲憋满 */
}

/* ---------------- 数字转 ASCII 发送 ---------------- */
static void SendUInt16(uint16_t v)
{
    uint8_t  buf[5];
    uint8_t  n = 0U;

    if (v == 0U)
    {
        USART_SendByte((uint8_t)'0');
        return;
    }

    while (v > 0U)
    {
        buf[n] = (uint8_t)('0' + (v % 10U));
        n++;
        v /= 10U;
    }
    while (n > 0U)
    {
        n--;
        USART_SendByte(buf[n]);
    }
}

/* 一位十进制（温度小数、湿度用） */
static void SendDigit(uint8_t v)
{
    USART_SendByte((uint8_t)('0' + (v % 10U)));
}

/* ---------------- 上电说明 ---------------- */
static void PrintBanner(void)
{
    SEND(T_LINE); SEND(T_CRLF);
    SEND(T_B1);   SEND(T_CRLF);
    SEND(T_B2);   SEND(T_CRLF);
    SEND(T_B3);   SEND(T_CRLF);
    SEND(T_B4);   SEND(T_CRLF);
    SEND(T_B5);   SEND(T_CRLF);
    SEND(T_B6);   SEND(T_CRLF);
    SEND(T_LINE); SEND(T_CRLF);
}

/* ---------------- 打印一次结果 ---------------- */
static void PrintResult(uint16_t seq, uint8_t ok, const DHT11_DataTypeDef *th)
{
    SEND(T_HASH);
    SendUInt16(seq);
    SEND(T_SP);

    if (ok != 0U)
    {
        SEND(T_T);
        if (th->temp_sign != 0U)
            USART_SendByte((uint8_t)'-');        /* 温度低字节 bit7 = 零下 */
        SendUInt16((uint16_t)th->temp_int);
        SEND(T_DOT);
        SendDigit(th->temp_dec);
        SEND(T_C);

        SEND(T_H);
        SendUInt16((uint16_t)th->humi_int);
        SEND(T_DOT);
        SendDigit(th->humi_dec);
        SEND(T_RH);
    }
    else
    {
        SEND(T_FAIL);
    }

    SEND(T_CRLF);
}

/* ============================== 主函数 ============================== */

int main(void)
{
    DHT11_DataTypeDef th;
    uint32_t last_ms;
    uint16_t seq = 0U;
    uint8_t  ok  = 0U;
    uint8_t  i;

    LED_Init();          /* PB5/PB1/PB0 熄灭 */
    Beep_Init();         /* 蜂鸣器默认不响 */
    Key_Init();          /* K1=PA0/EXTI0, K2=PC13/EXTI13 */
    USART_Config();      /* PA9/PA10, 115200-8-N-1, RXNE 中断 */
    DHT11_Init();        /* PE6 推挽输出，空闲拉高 */

    SysTick_Config(SystemCoreClock / 1000U);   /* 1ms 时基 */

    LED_BlinkStart();    /* 心跳：500ms 亮灭 */

    PrintBanner();

    /* 说明书：上电后等 2s 再和 DHT11 通信，否则可能不响应 */
    WaitMs(POWER_UP_WAIT_MS);

    /* 第 1 次读取只是让传感器完成一次测量，拿到的不是当前环境值，直接丢弃 */
    for (i = 0U; i < READ_RETRY; i++)
    {
        if (DHT11_Read(&th) != 0U)
        {
            break;
        }
        WaitMs(30U);
    }

    /* 等够 2s 再读第 2 次，这次才是当前温湿度 */
    WaitMs(MIN_GAP_MS);

    ok = 0U;
    for (i = 0U; i < READ_RETRY; i++)
    {
        if (DHT11_Read(&th) != 0U)
        {
            ok = 1U;
            break;
        }
        WaitMs(30U);
    }

    seq = 1U;
    SEND(T_FIRST);
    if (ok != 0U)
    {
        SEND(T_OK);
        PrintResult(seq, 1U, &th);
    }
    else
    {
        SEND(T_NG);
        SEND(T_CRLF);
    }

    last_ms = s_ms;

    while (1)
    {
        USART_Process();     /* 串口收到的字节在这里处理（原命令表仍可用） */

        /* 到点就采；K1 只是把下次采样提前，仍守住 2s 最小间隔 */
        if (((s_force != 0U) && ((uint32_t)(s_ms - last_ms) >= MIN_GAP_MS))
            || ((uint32_t)(s_ms - last_ms) >= PRINT_PERIOD_MS))
        {
            s_force = 0U;

            ok = 0U;
            for (i = 0U; i < READ_RETRY; i++)
            {
                if (DHT11_Read(&th) != 0U)
                {
                    ok = 1U;
                    break;
                }
                Delay_Ms(30U);          /* 失败等 30ms 再试，别把总线粘住 */
            }

            last_ms = s_ms;             /* 从这次通信结束开始算下一个 2s 间隔 */

            seq++;
            PrintResult(seq, ok, &th);
        }
    }
}

/* ---------------- SysTick：1ms 一次，既是时基也是心跳 ---------------- */
void SysTick_Handler(void)
{
    s_ms++;
    LED_BlinkTick();
}

/* ---------------- K1：EXTI0，立即采一次 ---------------- */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);

        if (Key1_Confirm() != 0U)
        {
            s_force = 1U;
            LED_BlinkStop();          /* 按一下有反馈：跳一次灯，再继续闪 */
            LED_Toggle();
            LED_BlinkStart();
        }
    }
}

/* ---------------- K2：EXTI13，保留原蜂鸣器档位切换 ---------------- */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);

        if (Key2_Confirm() != 0U)
        {
            Beep_NextState();
        }
    }
}

/* ---------------- TIM3：蜂鸣器间歇档位的节拍 ---------------- */
void TIM3_IRQHandler(void)
{
    if (TIM_GetITStatus(BEEP_TIM, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(BEEP_TIM, TIM_IT_Update);
        Beep_BlinkTick();
    }
}

/* ---------------- USART1：收发都交给 usart.c ---------------- */
void USART1_IRQHandler(void)
{
    USART_IrqHandler();
}

/*********************************************END OF FILE**********************/
