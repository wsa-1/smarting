#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 按键模块 —— 外部中断（EXTI）方式
 *
 *   K1 -> PA0  -> EXTI0  -> 中断向量 EXTI0_IRQn
 *   K2 -> PC13 -> EXTI13 -> 中断向量 EXTI15_10_IRQn（与 EXTI10~15 共用）
 *
 * 上下沿都触发：按下和松手都会进中断，中断里先消抖再复读电平判断
 * “是否真的按下”，所以不关心按键是高电平有效还是低电平有效，
 * 空闲电平在上电初始化时自动记录。
 */
#define KEY1_RCC            RCC_APB2Periph_GPIOA
#define KEY1_PORT           GPIOA
#define KEY1_PIN            GPIO_Pin_0
#define KEY1_PORT_SOURCE    GPIO_PortSourceGPIOA
#define KEY1_PIN_SOURCE     GPIO_PinSource0
#define KEY1_EXTI_LINE      EXTI_Line0
#define KEY1_IRQn           EXTI0_IRQn

#define KEY2_RCC            RCC_APB2Periph_GPIOC
#define KEY2_PORT           GPIOC
#define KEY2_PIN            GPIO_Pin_13
#define KEY2_PORT_SOURCE    GPIO_PortSourceGPIOC
#define KEY2_PIN_SOURCE     GPIO_PinSource13
#define KEY2_EXTI_LINE      EXTI_Line13
#define KEY2_IRQn           EXTI15_10_IRQn

#define KEY_DELAY_MS        20U     /* 中断内消抖延时 */

void    Key_Init(void);         /* GPIO + EXTI + NVIC 初始化 */
uint8_t Key1_Confirm(void);     /* 在 EXTI0 中断里调用：消抖后确认是否按下 */
uint8_t Key2_Confirm(void);     /* 在 EXTI15_10 中断里调用：消抖后确认是否按下 */

#endif
