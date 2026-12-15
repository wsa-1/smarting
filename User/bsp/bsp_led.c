#include "bsp_led.h"

/* LED 板级驱动实现：只负责 GPIO 输出和 500ms 闪烁节拍，不写业务流程
 *
 * 闪烁时基来自 SysTick：SysTick 每 1ms 中断一次，调用 LED_BlinkTick()，
 * 数满 LED_BLINK_MS(500) 就翻转一次 PB5。
 */

static volatile uint8_t  s_blink_en  = 0U;      /* 0=不闪，1=闪 */
static volatile uint16_t s_blink_ms  = 0U;      /* 毫秒计数 */

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;        /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_Off();
}

void LED_On(void)
{
    LED_ON(LED_R_PIN);
}

void LED_Off(void)
{
    LED_OFF(LED_R_PIN);
}

void LED_Toggle(void)
{
    if (GPIO_ReadOutputDataBit(LED_PORT, LED_R_PIN) == Bit_SET)
        LED_ON(LED_R_PIN);
    else
        LED_OFF(LED_R_PIN);
}

/* ---------------- SysTick 500ms 闪烁 ---------------- */

void LED_BlinkStart(void)
{
    s_blink_ms = 0U;
    s_blink_en = 1U;
}

void LED_BlinkStop(void)
{
    s_blink_en = 0U;
    s_blink_ms = 0U;
}

uint8_t LED_BlinkIsOn(void)
{
    return s_blink_en;
}

/* 每 1ms 调一次：闪烁使能时数满 500ms 翻转一次 */
void LED_BlinkTick(void)
{
    if (s_blink_en == 0U)
        return;

    s_blink_ms++;
    if (s_blink_ms >= LED_BLINK_MS)
    {
        s_blink_ms = 0U;
        LED_Toggle();
    }
}
