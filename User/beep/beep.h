#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* ==========================================================================
 * 蜂鸣器驱动（GPIO 推挽输出直驱三极管）
 *
 * 接线（见原理图）：PA8 -> R19(1K) -> Q4(S8050) 基极，
 *                   蜂鸣器接 3V3 与集电极。
 * 高电平有效：PA8 = 1 时 Q4 导通，蜂鸣器得电发声。
 * 延时统一由 delay.c 的 Delay_Ms() 提供，不占用定时器 / SysTick 中断。
 * ========================================================================== */

#define BEEP_RCC        RCC_APB2Periph_GPIOA
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8

#define BEEP_ON_LEVEL   1       /* 1 = 高电平发声，0 = 低电平发声 */

/* ---- 一、两短一长报警（单位 ms） ---- */
#define BEEP_SHORT_ON   150     /* 短响 */
#define BEEP_SHORT_GAP  150     /* 短响之间的停顿 */
#define BEEP_LONG_ON    500     /* 长响 */
#define BEEP_CYCLE_GAP  800     /* 响完一轮后的停顿 */

/* ---- 二、SOS 求救信号（摩尔斯电码，1 个单位 = 150ms） ---- */
#define BEEP_UNIT        150                    /* 一个单位（点） */
#define BEEP_DASH        (BEEP_UNIT * 3)        /* 划 = 3 个单位 */
#define BEEP_LETTER_GAP  (BEEP_UNIT * 3)        /* 字母之间的停顿 = 3 个单位 */

void Beep_Init(void);
void Beep_On(void);
void Beep_Off(void);
void Beep_TwoShortOneLong(void);    /* 两短一长：嘀 嘀 嘟 */
void Beep_SOS(void);                /* SOS：... --- ... */

#endif /* __BEEP_H */
