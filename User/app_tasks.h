#ifndef __APP_TASKS_H
#define __APP_TASKS_H

#include "stm32f10x.h"

/* ==========================================================================
 * 应用层：原来的裸机功能全部拆成 FreeRTOS 任务
 *
 *   任务名            优先级  周期/触发              原来靠什么
 *   AppUartTask       3     20ms 轮询 + 队列等待      main 里 while(1) 调 USART_Process
 *   AppDht11Task      2     2.5s 或 K1 通知           main 里 2.5s 轮询
 *   AppKeyTask        2     20ms 轮询                EXTI0 / EXTI15_10 中断
 *   AppLedTask        1     500ms                   SysTick 1ms 中断计数
 *   AppBeepTask       1     500ms                   TIM3 更新中断
 *
 * DHT11 采到的数据通过队列交给串口任务打印，任务之间不共享全局变量。
 * ========================================================================== */

void App_TasksStart(void);      /* 建队列 + 建任务，调用前硬件必须先初始化好 */

#endif /* __APP_TASKS_H */
