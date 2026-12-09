#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* 蜂鸣器1：PA8 -> R19(1K) -> Q4(S8050)，高电平导通发声。
 * 不使用定时器/中断，延时由 delay.c 提供。 */
#define BEEP_RCC        RCC_APB2Periph_GPIOA
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8

void Beep_Init(void);
void Beep_On(void);
void Beep_Off(void);

#endif
