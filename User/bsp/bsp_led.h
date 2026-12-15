#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* ==========================================================================
 * LED 板级驱动模块（GPIO 推挽输出，不使用定时器/PWM）
 *
 * 受控指示灯：红灯 R -> PB5（RGBLED 5MM，共阳，低电平点亮）。
 * 另两路绿 PB1、蓝 PB0 一并初始化，保持熄灭。
 *
 * 说明：本板 LED 为共阳接法，引脚输出低电平点亮；
 *       若板子是共阴（高电平点亮），把 LED_ON / LED_OFF 两个宏对调即可。
 * ========================================================================== */

/* ---- 引脚定义 ---- */
#define LED_GPIO_CLK        RCC_APB2Periph_GPIOB
#define LED_PORT            GPIOB

#define LED_R_PIN           GPIO_Pin_5   /* 受控红灯 R -> PB5 */
#define LED_G_PIN           GPIO_Pin_1   /* 绿 G -> PB1（初始化后熄灭） */
#define LED_B_PIN           GPIO_Pin_0   /* 蓝 B -> PB0（初始化后熄灭） */

#define LED_ALL_PIN         (LED_R_PIN | LED_G_PIN | LED_B_PIN)

/* ---- 点亮/熄灭电平（共阳：低电平点亮） ---- */
#define LED_ON(mask)        GPIO_ResetBits(LED_PORT, (mask))
#define LED_OFF(mask)       GPIO_SetBits(LED_PORT,   (mask))

/* ---- 对外接口 ---- */
void  LED_Init(void);                 /* GPIO 初始化，上电全部熄灭 */
void  LED_On(void);                   /* 点亮受控红灯             */
void  LED_Off(void);                  /* 熄灭受控红灯             */
void  LED_Toggle(void);               /* 翻转受控红灯             */

/* ---- SysTick 500ms 闪烁 ---- */
#define LED_BLINK_MS        500U      /* 半周期：亮 500ms / 灭 500ms */

void    LED_BlinkStart(void);         /* 开始 500ms 闪烁（从“灭”计时） */
void    LED_BlinkStop(void);          /* 停止闪烁，灯保持当前状态      */
void    LED_BlinkTick(void);          /* 每 1ms 调一次，内部每 500ms 翻转 */
uint8_t LED_BlinkIsOn(void);          /* 是否正在闪烁                  */

#endif /* __BSP_LED_H */
