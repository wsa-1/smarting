#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "delay.h"
#include "usart.h"

/* ==========================================================================
 * SysTick 500ms 闪灯 + 串口单字节命令 + 按键中断
 *
 *   SysTick     -> 1ms 中断，累计到 500ms 翻转一次 LED（PB5）
 *   USART1 (PA9/PA10) -> 115200-8-N-1，发单个数字立即生效，不用回车：
 *                        1 -> 灯亮（停闪）   2 -> 灯灭（停闪）
 *                        3 -> 蜂鸣器响       4 -> 蜂鸣器停
 *                        5 -> 全部暂停（停闪 + 灯灭 + 蜂鸣器停）
 *                      另支持整行文字命令：led / beep / info / help
 *   K1 (PA0)  -> EXTI0     -> 按一次翻转 LED：亮 / 灭
 *   K2 (PC13) -> EXTI13    -> 每按一次切换蜂鸣器档位：
 *                              第 1 下：持续响
 *                              第 2 下：响一下停一下（500ms 响 / 500ms 停）
 *                              第 3 下：停止
 *                              再按回到“持续响”，如此循环
 *
 * 主循环调用 USART_Process() 处理串口数据，其余动作都在中断里完成：
 *   - SysTick：1ms 节拍，驱动 LED 500ms 闪烁；
 *   - EXTI0 / EXTI15_10：按键事件，消抖确认后执行动作；
 *   - TIM3 更新中断：只在“间歇”档位工作，每 500ms 翻转一次蜂鸣器；
 *   - USART1 中断：RXNE 把字节塞进接收环，TXE 从发送环取字节发出。
 * ========================================================================== */

int main(void)
{
    LED_Init();
    Beep_Init();         /* 含 TIM3 时基，默认不启动 */
    Key_Init();          /* GPIO + EXTI + NVIC */
    USART_Config();      /* PA9/PA10 + 115200-8-N-1 + RXNE 中断 */

    /* 1ms 时基：72MHz / 1000 = 72000 */
    SysTick_Config(SystemCoreClock / 1000U);

    LED_BlinkStart();    /* 上电即开始 500ms 亮灭 */

    USART_PrintBanner(); /* 在调试助手里看到的那几行 */

    while (1)
    {
        USART_Process();     /* 串口来的字节在这里攒成一行并解析命令 */
    }
}

/* ---------------- SysTick 中断：1ms 一次 ---------------- */
void SysTick_Handler(void)
{
    LED_BlinkTick();                             /* 数满 500ms 翻转一次 LED */
}

/* ---------------- K1：EXTI0 中断服务函数 ---------------- */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);      /* 先清标志，防止重复进入 */

        if (Key1_Confirm())                          /* 消抖后确认是按下（松手那次会被丢弃） */
        {
            LED_BlinkStop();                         /* 先停 500ms 闪烁，否则按了看不出来 */
            LED_Toggle();
        }
    }
}

/* ---------------- K2：EXTI13，与 EXTI10~15 共用同一个中断服务函数 ---------------- */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);

        if (Key2_Confirm())
        {
            Beep_NextState();                        /* 停 -> 持续响 -> 间歇 -> 停 */
        }
    }
}

/* ---------------- TIM3 更新中断：500ms 一次，给间歇鸣叫打节拍 ---------------- */
void TIM3_IRQHandler(void)
{
    if (TIM_GetITStatus(BEEP_TIM, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(BEEP_TIM, TIM_IT_Update);
        Beep_BlinkTick();                            /* 只有间歇档位才真的翻转 */
    }
}

/* ---------------- USART1 中断：RXNE 收字节入环 / TXE 从环取字节发 ---------------- */
void USART1_IRQHandler(void)
{
    USART_IrqHandler();
}

/*********************************************END OF FILE**********************/
