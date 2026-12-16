#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* ==========================================================================
 * 按键模块 —— FreeRTOS 轮询方式（不再用 EXTI 中断）
 *
 *   K1 -> PA0
 *   K2 -> PC13
 *
 * 板载按键一端接地、一端 10k 上拉到 3.3V，所以“空闲=高电平、按下=低电平”。
 * 上电时把两个脚的实测电平记成空闲值，按下时读到的电平只要和它不同，
 * 就认为是一次按下（这样共阳/共阴两种板子都能用）。
 *
 * 用法：按键任务每 20ms 调一次 Key1_Scan() / Key2_Scan()，
 *       返回 1 表示“这一次是新按下”（内部上锁，等松手才解锁，
 *       所以按住不放只会产生一次动作）。
 * ========================================================================== */
#define KEY1_RCC            RCC_APB2Periph_GPIOA
#define KEY1_PORT           GPIOA
#define KEY1_PIN            GPIO_Pin_0

#define KEY2_RCC            RCC_APB2Periph_GPIOC
#define KEY2_PORT           GPIOC
#define KEY2_PIN            GPIO_Pin_13

void    Key_Init(void);         /* GPIO 输入初始化，记录空闲电平 */
uint8_t Key1_Scan(void);        /* 1 = 本次扫描到一次新的按下 */
uint8_t Key2_Scan(void);

#endif /* __BSP_KEY_H */
