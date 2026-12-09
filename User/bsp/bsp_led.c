#include "bsp_led.h"

/* LED 板级驱动实现：只负责 GPIO 输出，不写业务流程 */

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    /* 先写高电平（共阳 = 熄灭），再配置推挽输出，避免复位瞬间误点亮 */
    GPIO_SetBits(LED_PORT, LED_ALL_PIN);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;      /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_AllOff();
}

/* 按掩码点亮：先把三色全灭，再点亮指定颜色 */
void LED_Set(uint16_t mask)
{
    LED_OFF(LED_ALL_PIN);
    if (mask != 0)
        LED_ON(mask);
}

void LED_AllOff(void)
{
    GPIO_SetBits(LED_PORT, LED_ALL_PIN);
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
