#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* ===== 硬件连接（见原理图）：PA8 -> R19(1K) -> Q4(S8050) 基极，蜂鸣器接 3V3 与集电极 ===== */
#define BEEP_RCC        RCC_APB2Periph_GPIOA
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8

/* 高电平有效：PA8 = 1 时 Q4 导通，蜂鸣器得电发声 */
#define BEEP_ON_LEVEL   1

/* ===== 摩尔斯电码时间参数（ms），1 个单位 = 150ms ===== */
#define BEEP_UNIT        150                    /* 一个单位（点） */
#define BEEP_DASH        (BEEP_UNIT * 3)        /* 划 = 3 个单位 */
#define BEEP_LETTER_GAP  (BEEP_UNIT * 3)        /* 字母之间的停顿 = 3 个单位 */

void Beep_Init(void);
void Beep_On(void);
void Beep_Off(void);
void Beep_DelayMs(uint32_t ms);
void Beep_SOS(void);

#endif
