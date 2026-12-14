#include "bsp_key.h"
#include "delay.h"

/* 按键外部中断（EXTI）实现
 *
 * 初始化流程：
 *   1) 开 GPIO / AFIO 时钟（EXTI 线映射在 AFIO 里配），PC13 属后备域还要开 PWR+BKP；
 *   2) 两个按键引脚配成浮空输入，并记录上电时的空闲电平；
 *   3) GPIO_EXTILineConfig 把 PA0->EXTI0、PC13->EXTI13；
 *   4) EXTI 配成中断模式，上升沿 + 下降沿都触发；
 *   5) NVIC 使能 EXTI0_IRQn 和 EXTI15_10_IRQn。
 *
 * 中断里（见 main.c）先清中断标志，再调用 Keyx_Confirm()：
 *   - 延时消抖后复读电平，与空闲电平不同 -> 判定为一次“按下”，并上锁；
 *   - 上锁期间的所有边沿（抖动、松手）都直接忽略，直到电平回到空闲态才解锁。
 * 这样按一次只产生一次动作，不会因为抖动或松手再翻一次。
 */

static uint8_t key1_idle = 0;   /* K1 上电时的空闲电平 */
static uint8_t key2_idle = 0;   /* K2 上电时的空闲电平 */

static uint8_t key1_lock = 0;   /* K1：已判定按下，等待松手 */
static uint8_t key2_lock = 0;   /* K2：已判定按下，等待松手 */

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1) 时钟 */
    RCC_APB2PeriphClockCmd(KEY1_RCC | KEY2_RCC | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);

    /* 2) 按键引脚：浮空输入 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    /* 记录空闲电平，按下时电平会离开这个值 */
    key1_idle = (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) ? 1 : 0;
    key2_idle = (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) ? 1 : 0;

    /* 3) 引脚映射到 EXTI 线（必须先开 AFIO 时钟） */
    GPIO_EXTILineConfig(KEY1_PORT_SOURCE, KEY1_PIN_SOURCE);
    GPIO_EXTILineConfig(KEY2_PORT_SOURCE, KEY2_PIN_SOURCE);

    /* 4) EXTI：中断模式 + 双边沿触发 */
    EXTI_InitStructure.EXTI_Mode      = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger   = EXTI_Trigger_Rising_Falling;
    EXTI_InitStructure.EXTI_LineCmd   = ENABLE;

    EXTI_InitStructure.EXTI_Line = KEY1_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* 5) NVIC：两个中断都开，优先级相同 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/* K1：中断内消抖 + 按下锁定，返回 1 表示“这一次确实是按下” */
uint8_t Key1_Confirm(void)
{
    uint8_t level;

    Delay_Ms(KEY_DELAY_MS);                                      /* 消抖 */
    level = (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) ? 1 : 0;

    if (key1_lock)                                               /* 已按过，等松手 */
    {
        if (level == key1_idle)
            key1_lock = 0;                                       /* 回到空闲：解锁 */
        return 0;
    }

    if (level != key1_idle)                                      /* 离开空闲：按下 */
    {
        key1_lock = 1;
        return 1;
    }
    return 0;
}

/* K2：同上 */
uint8_t Key2_Confirm(void)
{
    uint8_t level;

    Delay_Ms(KEY_DELAY_MS);
    level = (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) ? 1 : 0;

    if (key2_lock)
    {
        if (level == key2_idle)
            key2_lock = 0;
        return 0;
    }

    if (level != key2_idle)
    {
        key2_lock = 1;
        return 1;
    }
    return 0;
}
