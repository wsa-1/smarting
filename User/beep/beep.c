#include "beep.h"

/* 蜂鸣器（K2 控制）
 *
 *   上电默认：停
 *   K2 第 1 下 -> 持续响
 *   K2 第 2 下 -> 响一下停一下（500ms 响 / 500ms 停，靠 TIM3 更新中断翻转）
 *   K2 第 3 下 -> 停止
 *   再按又回到“持续响”，如此循环。
 *
 * TIM3 只在“间歇”状态下使能，其他状态关掉计数器，不进中断。
 */

static volatile uint8_t beep_state = BEEP_STATE_OFF;

/* TIM3 时基：72MHz / (7199+1) = 10kHz，1 个数 0.1ms；5000 个数 = 500ms */
static void Beep_TimInit(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(BEEP_TIM_RCC, ENABLE);

    TIM_TimeBaseStructure.TIM_Prescaler         = 7199;
    TIM_TimeBaseStructure.TIM_Period            = (BEEP_BLINK_MS * 10) - 1;   /* 5000-1 = 4999 */
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(BEEP_TIM, &TIM_TimeBaseStructure);

    TIM_ClearFlag(BEEP_TIM, TIM_FLAG_Update);
    TIM_ITConfig(BEEP_TIM, TIM_IT_Update, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = BEEP_TIM_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(BEEP_TIM, DISABLE);          /* 先不开，进间歇状态再启动 */
}

void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    Beep_Off();

    Beep_TimInit();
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

/* K2 中断里调用：三档循环 停 -> 持续响 -> 间歇 -> 停 */
void Beep_NextState(void)
{
    switch (beep_state)
    {
    case BEEP_STATE_OFF:                 /* 停 -> 持续响 */
        beep_state = BEEP_STATE_ON;
        TIM_Cmd(BEEP_TIM, DISABLE);
        Beep_On();
        break;

    case BEEP_STATE_ON:                  /* 持续响 -> 间歇（从“响”开始） */
        beep_state = BEEP_STATE_BLINK;
        Beep_On();
        TIM_SetCounter(BEEP_TIM, 0);
        TIM_Cmd(BEEP_TIM, ENABLE);
        break;

    default:                             /* 间歇 -> 停 */
        beep_state = BEEP_STATE_OFF;
        TIM_Cmd(BEEP_TIM, DISABLE);
        Beep_Off();
        break;
    }
}

/* 直接指定档位：串口命令 "beep on / beep blink / beep off" 用 */
void Beep_SetState(uint8_t state)
{
    switch (state)
    {
    case BEEP_STATE_ON:                  /* 持续响 */
        beep_state = BEEP_STATE_ON;
        TIM_Cmd(BEEP_TIM, DISABLE);
        Beep_On();
        break;

    case BEEP_STATE_BLINK:               /* 间歇，从“响”开始 */
        beep_state = BEEP_STATE_BLINK;
        Beep_On();
        TIM_SetCounter(BEEP_TIM, 0);
        TIM_Cmd(BEEP_TIM, ENABLE);
        break;

    default:                             /* 停 */
        beep_state = BEEP_STATE_OFF;
        TIM_Cmd(BEEP_TIM, DISABLE);
        Beep_Off();
        break;
    }
}

/* TIM3 500ms 中断里调用：只有间歇状态才翻转，响 -> 停 -> 响 ... */
void Beep_BlinkTick(void)
{
    if (beep_state == BEEP_STATE_BLINK)
        Beep_Toggle();
}

uint8_t Beep_GetState(void)
{
    return beep_state;
}
