#include "beep.h"

/* 电平操作宏：按电路改为高电平或低电平有效 */
#if BEEP_ON_LEVEL
  #define BEEP_SET_ON()    GPIO_SetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_SET_OFF()   GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
#else
  #define BEEP_SET_ON()    GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_SET_OFF()   GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#endif

/* SysTick 做毫秒延时（72MHz 内核时钟），不占用定时器
 * 工程里如果已有 delay_ms()，可以把本函数删掉换成现成的。 */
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

    Beep_Off();                      /* 上电先不响，避免复位瞬间误响 */
}

void Beep_On(void)
{
    BEEP_SET_ON();
}

void Beep_Off(void)
{
    BEEP_SET_OFF();
}

/* ===== SOS 国际求救信号：  ... --- ...   （三点 / 三划 / 三点） ===== *
 * 时序：点 = 1 单位，划 = 3 单位，码内间隔 1 单位，字母间隔 3 单位
 * 一次完整 SOS 约 4 秒 */
void Beep_SOS(void)
{
    uint8_t i;

    /* 字母 S：点 点 点 */
    for (i = 0; i < 3; i++)
    {
        Beep_On();  Beep_DelayMs(BEEP_UNIT);  Beep_Off();  Beep_DelayMs(BEEP_UNIT);
    }
    Beep_DelayMs(BEEP_LETTER_GAP - BEEP_UNIT);      /* 补足字母间隔（3 单位） */

    /* 字母 O：划 划 划 */
    for (i = 0; i < 3; i++)
    {
        Beep_On();  Beep_DelayMs(BEEP_DASH);  Beep_Off();  Beep_DelayMs(BEEP_UNIT);
    }
    Beep_DelayMs(BEEP_LETTER_GAP - BEEP_UNIT);

    /* 字母 S：点 点 点 */
    for (i = 0; i < 3; i++)
    {
        Beep_On();  Beep_DelayMs(BEEP_UNIT);  Beep_Off();  Beep_DelayMs(BEEP_UNIT);
    }
}
