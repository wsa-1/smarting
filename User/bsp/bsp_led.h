#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* ==========================================================================
 * LED 板级驱动模块（GPIO 推挽输出）
 *
 * 受控指示灯：红灯 R -> PB5（RGBLED 5MM，共阳，低电平点亮）。
 * 另两路绿 PB1、蓝 PB0 一并初始化，保持熄灭。
 *
 * FreeRTOS 版本：这里只做 GPIO 和“要不要闪”的开关，
 * 真正的 500ms 节拍由 LED 任务（app_tasks.c 的 AppLedTask）用 vTaskDelay 驱动，
 * 不再占用 SysTick 中断。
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

/* ---- 闪烁开关：由 LED 任务按 LED_BLINK_MS 翻转 ---- */
#define LED_BLINK_MS        500U      /* 半周期：亮 500ms / 灭 500ms */

void    LED_BlinkStart(void);         /* 允许闪 */
void    LED_BlinkStop(void);          /* 停止闪，灯保持当前状态 */
uint8_t LED_BlinkIsOn(void);          /* 是否允许闪 */

#endif /* __BSP_LED_H */
