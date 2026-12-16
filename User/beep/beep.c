#include "beep.h"

/* 蜂鸣器（K2 / 串口命令控制）
 *
 *   上电默认：停
 *   K2 第 1 下 -> 持续响
 *   K2 第 2 下 -> 响一下停一下（500ms 响 / 500ms 停）
 *   K2 第 3 下 -> 停止
 *   再按又回到“持续响”，如此循环。
 *
 * FreeRTOS 版本：去掉了 TIM3 及其更新中断，间歇的节拍改为
 * AppBeepTask 每 500ms 调一次 Beep_BlinkTick()，翻转一次引脚。
 */

static volatile uint8_t beep_state = BEEP_STATE_OFF;

void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    Beep_Off();
}

void Beep_On(void)
{
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);
}

void Beep_Off(void)
{
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}

void Beep_Toggle(void)
{
    if (GPIO_ReadOutputDataBit(BEEP_PORT, BEEP_PIN) == Bit_SET)
        Beep_Off();
    else
        Beep_On();
}

/* 三档循环：停 -> 持续响 -> 间歇 -> 停 */
void Beep_NextState(void)
{
    switch (beep_state)
    {
    case BEEP_STATE_OFF:                 /* 停 -> 持续响 */
        beep_state = BEEP_STATE_ON;
        Beep_On();
        break;

    case BEEP_STATE_ON:                  /* 持续响 -> 间歇（从“响”开始） */
        beep_state = BEEP_STATE_BLINK;
        Beep_On();
        break;

    default:                             /* 间歇 -> 停 */
        beep_state = BEEP_STATE_OFF;
        Beep_Off();
        break;
    }
}

/* 直接指定档位：串口命令 "beep on / beep blink / beep off" 用 */
void Beep_SetState(uint8_t state)
{
    switch (state)
    {
    case BEEP_STATE_ON:
        beep_state = BEEP_STATE_ON;
        Beep_On();
        break;

    case BEEP_STATE_BLINK:
        beep_state = BEEP_STATE_BLINK;
        Beep_On();
        break;

    default:
        beep_state = BEEP_STATE_OFF;
        Beep_Off();
        break;
    }
}

/* Beep 任务每 500ms 调一次：只有间歇状态才翻转，响 -> 停 -> 响 ... */
void Beep_BlinkTick(void)
{
    if (beep_state == BEEP_STATE_BLINK)
        Beep_Toggle();
}

uint8_t Beep_GetState(void)
{
    return beep_state;
}

/*********************************************END OF FILE**********************/
