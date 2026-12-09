#include "beep.h"

/* 电平动作宏：方便整体切换触发极性 */
#if BEEP_ON_LEVEL
  #define BEEP_SET_ON()    GPIO_SetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_SET_OFF()   GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
#else
  #define BEEP_SET_ON()    GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_SET_OFF()   GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#endif

/* SysTick 做毫秒延时：72MHz 内核时钟，不占用定时器。
 * 若工程里已有 delay_ms()（如 delay.c），可直接删掉本函数改用现成的。 */
void Beep_DelayMs(uint32_t ms)
{
    SysTick->CTRL = 0;
    SysTick->LOAD = 72000 - 1;      /* 72MHz / 1000 = 72000 次 = 1ms */
    SysTick->VAL  = 0;
    SysTick->CTRL = 5;              /* bit2=1 用 HCLK，bit0=1 使能 */
    while (ms--)
    {
        while ((SysTick->CTRL & (1 << 16)) == 0);   /* 等 COUNTFLAG 置位 */
    }
    SysTick->CTRL = 0;
}

void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    Beep_Off();                      /* 上电先不响，避免复位瞬间乱叫 */
}

void Beep_On(void)
{
    BEEP_SET_ON();
}

void Beep_Off(void)
{
    BEEP_SET_OFF();
}

/* 两短一长：150ms 响 / 150ms 停 / 150ms 响 / 150ms 停 / 500ms 响 / 800ms 停 */
void Beep_TwoShortOneLong(void)
{
    /* 第一短 */
    Beep_On();  Beep_DelayMs(BEEP_SHORT_ON);   Beep_Off();  Beep_DelayMs(BEEP_SHORT_GAP);
    /* 第二短 */
    Beep_On();  Beep_DelayMs(BEEP_SHORT_ON);   Beep_Off();  Beep_DelayMs(BEEP_SHORT_GAP);
    /* 一长 */
    Beep_On();  Beep_DelayMs(BEEP_LONG_ON);    Beep_Off();  Beep_DelayMs(BEEP_CYCLE_GAP);
}
