#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* ===== 硬件连接（依据原理图）：PA8 -> R19(1K) -> Q4 基极，蜂鸣器接 3V3 与集电极 ===== */
#define BEEP_RCC        RCC_APB2Periph_GPIOA
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8

/* 高电平有效：PA8 = 1 时 Q4 导通，蜂鸣器得电发声 */
#define BEEP_ON_LEVEL   1

/* ===== 节奏参数（单位 ms）===== */
#define BEEP_SHORT_ON   150     /* 短响 */
#define BEEP_SHORT_GAP  150     /* 短响之间的停顿 */
#define BEEP_LONG_ON    500     /* 长响 */
#define BEEP_CYCLE_GAP  800     /* 一组结束后的停顿 */

void Beep_Init(void);
void Beep_On(void);
void Beep_Off(void);
void Beep_TwoShortOneLong(void);
void Beep_DelayMs(uint32_t ms);

#endif
