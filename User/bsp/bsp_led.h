#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* ==========================================================================
 * RGB LED 板级驱动（GPIO 推挽输出，不使用定时器 / PWM）
 *
 * 接线（RGBLED 5MM，共阳，引脚输出低电平点亮）：
 *   红灯 R -> PB5
 *   绿灯 G -> PB1
 *   蓝灯 B -> PB0
 *
 * 若你的板子是共阴（高电平点亮），把 LED_ON / LED_OFF 两个宏对调即可。
 * ========================================================================== */

#define LED_GPIO_CLK   RCC_APB2Periph_GPIOB
#define LED_PORT       GPIOB

#define LED_R_PIN      GPIO_Pin_5
#define LED_G_PIN      GPIO_Pin_1
#define LED_B_PIN      GPIO_Pin_0
#define LED_ALL_PIN    (LED_R_PIN | LED_G_PIN | LED_B_PIN)

/* 点亮 / 熄灭电平（共阳：低电平点亮） */
#define LED_ON(mask)   GPIO_ResetBits(LED_PORT, (mask))
#define LED_OFF(mask)  GPIO_SetBits(LED_PORT,   (mask))

/* ---- 对外接口 ---- */
void LED_Init(void);              /* GPIO 初始化，上电全部熄灭            */
void LED_Set(uint16_t mask);      /* 按掩码点亮指定颜色，其余熄灭          */
void LED_AllOff(void);            /* 三色全灭                             */
void LED_On(void);                /* 点亮受控红灯                         */
void LED_Off(void);               /* 熄灭受控红灯                         */
void LED_Toggle(void);            /* 翻转受控红灯                         */

#endif /* __BSP_LED_H */
