#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 按键模块（GPIO 轮询 + 软件消抖，不使用定时器/外部中断）
 * K1 -> PA0，K2 -> PC13。
 * 双方向自适应：按下为高电平或低电平均可识别，
 * 初始化时记录空闲电平，离开空闲态即判定按下。
 */
#define KEY1_RCC        RCC_APB2Periph_GPIOA
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0

#define KEY2_RCC        RCC_APB2Periph_GPIOC
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13

#define KEY_DELAY_MS    20U

void  Key_Init(void);
uint8_t Key1_Pressed(void);
uint8_t Key2_Pressed(void);

#endif
