#include "beep.h"
#include "delay.h"

/* 电平操作宏：按电路高/低电平有效自动切换 */
#if BEEP_ON_LEVEL
  #define BEEP_SET_ON()    GPIO_SetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_SET_OFF()   GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
#else
  #define BEEP_SET_ON()    GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_SET_OFF()   GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#endif

void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;    /* 推挽输出 */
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

/* ===== 一、两短一长：嘀(150) 嘀(150) 嘟(500)，一轮约 1.6 秒 ===== */
void Beep_TwoShortOneLong(void)
{
    Beep_On();  Delay_Ms(BEEP_SHORT_ON);   Beep_Off();  Delay_Ms(BEEP_SHORT_GAP);   /* 第一短 */
    Beep_On();  Delay_Ms(BEEP_SHORT_ON);   Beep_Off();  Delay_Ms(BEEP_SHORT_GAP);   /* 第二短 */
    Beep_On();  Delay_Ms(BEEP_LONG_ON);    Beep_Off();  Delay_Ms(BEEP_CYCLE_GAP);   /* 一长   */
}

/* ===== 二、SOS：... --- ... （三点 / 三划 / 三点），一轮约 4 秒 ===== */
void Beep_SOS(void)
{
    uint8_t i;

    /* 字母 S：点 点 点 */
    for (i = 0; i < 3; i++)
    {
        Beep_On();  Delay_Ms(BEEP_UNIT);  Beep_Off();  Delay_Ms(BEEP_UNIT);
    }
    Delay_Ms(BEEP_LETTER_GAP - BEEP_UNIT);      /* 补足字母间隔（3 个单位） */

    /* 字母 O：划 划 划 */
    for (i = 0; i < 3; i++)
    {
        Beep_On();  Delay_Ms(BEEP_DASH);  Beep_Off();  Delay_Ms(BEEP_UNIT);
    }
    Delay_Ms(BEEP_LETTER_GAP - BEEP_UNIT);

    /* 字母 S：点 点 点 */
    for (i = 0; i < 3; i++)
    {
        Beep_On();  Delay_Ms(BEEP_UNIT);  Beep_Off();  Delay_Ms(BEEP_UNIT);
    }
}
