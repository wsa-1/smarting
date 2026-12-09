#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* ==========================================================================
 * 按键模块（GPIO 轮询 + 软件消抖，不使用定时器 / 外部中断）
 *
 *   K1 -> PA0    切换模式
 *   K2 -> PC13   蜂鸣器 SOS（PC13 属后备域，需开 PWR/BKP 时钟）
 *
 * 双方向自适应：初始化时记录空闲电平，电平离开空闲态即判定按下。
 * 板子按键接上拉（按下为低）或下拉（按下为高）都能正确识别。
 * ========================================================================== */

#define KEY1_RCC        RCC_APB2Periph_GPIOA
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0

#define KEY2_RCC        RCC_APB2Periph_GPIOC
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13

#define KEY_DELAY_MS    20U     /* 软件消抖时间 (ms) */

void    Key_Init(void);
uint8_t Key1_Pressed(void);     /* 按下一次返回 1，等待松手后才会再次触发 */
uint8_t Key2_Pressed(void);

#endif /* __BSP_KEY_H */
