#include "bsp_led.h"

/* LED 板级驱动实现：只负责 GPIO 输出和“闪不闪”的开关
 *
 * FreeRTOS 版本里没有 LED_BlinkTick 了：500ms 节拍由 AppLedTask 用
 * vTaskDelay(pdMS_TO_TICKS(500)) 驱动，主循环/中断里都不用再数毫秒。
 */

static volatile uint8_t s_blink_en = 0U;      /* 0=不闪，1=闪 */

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

/* ---------------- 闪烁开关 ---------------- */

void LED_BlinkStart(void)
{
    s_blink_en = 1U;
}

void LED_BlinkStop(void)
{
    s_blink_en = 0U;
}

uint8_t LED_BlinkIsOn(void)
{
    return s_blink_en;
}

/*********************************************END OF FILE**********************/
