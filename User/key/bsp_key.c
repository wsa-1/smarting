#include "bsp_key.h"

/* 按键轮询实现（FreeRTOS 下由 Key 任务每 20ms 调一次）
 *
 * 每次扫描做三件事：
 *   1) 读当前电平，和上电时记录的“空闲电平”比较；
 *   2) 电平离开空闲 -> 若还没上锁，判定为新按下，上锁并返回 1；
 *   3) 电平回到空闲 -> 解锁，等下一次按下。
 * 消抖不需要额外延时：20ms 的扫描周期本身就大于按键抖动时间（<10ms）。
 */

static uint8_t key1_idle = 0U;      /* K1 空闲电平（上电实测） */
static uint8_t key2_idle = 0U;
static uint8_t key1_lock = 0U;      /* 已判定按下，等松手 */
static uint8_t key2_lock = 0U;

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_RCC | KEY2_RCC, ENABLE);

    /* 浮空输入：板载已有 10k 上拉，PC13 也不适合用内部上拉 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    key1_idle = (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) ? 1U : 0U;
    key2_idle = (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) ? 1U : 0U;

    key1_lock = 0U;
    key2_lock = 0U;
}

uint8_t Key1_Scan(void)
{
    uint8_t level = (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) ? 1U : 0U;

    if (level == key1_idle)             /* 回到空闲：解锁 */
    {
        key1_lock = 0U;
        return 0U;
    }

    if (key1_lock != 0U)                /* 还没松手，不重复触发 */
        return 0U;

    key1_lock = 1U;                     /* 新按下 */
    return 1U;
}

uint8_t Key2_Scan(void)
{
    uint8_t level = (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) ? 1U : 0U;

    if (level == key2_idle)
    {
        key2_lock = 0U;
        return 0U;
    }

    if (key2_lock != 0U)
        return 0U;

    key2_lock = 1U;
    return 1U;
}

/*********************************************END OF FILE**********************/
