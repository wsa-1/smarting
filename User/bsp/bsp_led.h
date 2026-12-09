#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* LED 板级驱动（GPIO 推挽输出，不使用定时器/PWM）
 * 共阳接法：引脚输出低电平点亮。
 *   R(红) = PB5
 */
#define LED_GPIO_CLK        RCC_APB2Periph_GPIOB
#define LED_PORT            GPIOB
#define LED_R_PIN           GPIO_Pin_5
#define LED_G_PIN           GPIO_Pin_1
#define LED_B_PIN           GPIO_Pin_0
#define LED_ALL_PIN         (LED_R_PIN | LED_G_PIN | LED_B_PIN)

#define LED_ON(mask)        GPIO_ResetBits(LED_PORT, (mask))
#define LED_OFF(mask)       GPIO_SetBits(LED_PORT,   (mask))

void  LED_Init(void);
void  LED_On(void);
void  LED_Off(void);
void  LED_Toggle(void);

#endif
