#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* ==========================================================================
 * 蜂鸣器（PA8 -> R19(1K) -> Q4(S8050)，高电平导通发声）
 *
 * FreeRTOS 版本：不再用 TIM3。
 *   - 档位切换由 Key 任务（K2）或串口任务调用 Beep_NextState()/Beep_SetState()；
 *   - 间歇鸣叫的 500ms 节拍由 Beep 任务每 500ms 调一次 Beep_BlinkTick() 翻转。
 * ========================================================================== */
#define BEEP_RCC        RCC_APB2Periph_GPIOA
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8

#define BEEP_BLINK_MS   500U        /* 间歇鸣叫的半周期：响 0.5s / 停 0.5s */

/* 蜂鸣器状态（K2 每按一次往下走一档，走到头回到 OFF） */
#define BEEP_STATE_OFF      0U      /* 停 */
#define BEEP_STATE_ON       1U      /* 持续响 */
#define BEEP_STATE_BLINK    2U      /* 响一下停一下 */

void    Beep_Init(void);
void    Beep_On(void);
void    Beep_Off(void);
void    Beep_Toggle(void);
void    Beep_NextState(void);           /* 停 -> 持续响 -> 间歇 -> 停 */
void    Beep_SetState(uint8_t state);   /* 直接指定档位（串口命令用） */
void    Beep_BlinkTick(void);           /* Beep 任务每 500ms 调一次 */
uint8_t Beep_GetState(void);

#endif
