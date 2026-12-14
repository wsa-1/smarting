#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "delay.h"
#include "usart.h"

/* ==========================================================================
 * 按键 + 调试串口（外部中断 / 定时器中断 / 串口接收中断）
 *
 *   USART1 (PA9/PA10) -> 115200-8-N-1，上电打印自检信息，
 *                        之后在野火多功能调试助手里敲字符，MCU 原样回显
 *   K1 (PA0)  -> EXTI0     -> 按一次翻转 LED：亮 / 灭
 *   K2 (PC13) -> EXTI13    -> 每按一次切换蜂鸣器档位：
 *                              第 1 下：持续响
 *                              第 2 下：响一下停一下（500ms 响 / 500ms 停）
 *                              第 3 下：停止
 *                              再按回到“持续响”，如此循环
 *
 * 主循环空转，所有动作都在中断里完成：
 *   - EXTI0 / EXTI15_10：按键事件，消抖确认后执行动作；
 *   - TIM3 更新中断：只在“间歇”档位工作，每 500ms 翻转一次蜂鸣器；
 *   - USART1 接收中断：收到字符就回显。
 * ========================================================================== */

int main(void)
{
    LED_Init();
    Beep_Init();         /* 含 TIM3 时基，默认不启动 */
    Key_Init();          /* GPIO + EXTI + NVIC */
    USART_Config();      /* PA9/PA10 + 115200-8-N-1 + RXNE 中断 */

    USART_PrintBanner(); /* 在调试助手里看到的那几行 */

    while (1)
    {
        /* 空转：所有动作都由中断触发 */
    }
}

/* ---------------- K1：EXTI0 中断服务函数 ---------------- */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);      /* 先清标志，防止重复进入 */

        if (Key1_Confirm())                          /* 消抖后确认是按下（松手那次会被丢弃） */
        {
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

/* ---------------- USART1 接收中断：打字回显 ---------------- */
void USART1_IRQHandler(void)
{
    USART_EchoHandler();
}

/*********************************************END OF FILE**********************/
