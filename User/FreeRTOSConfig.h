#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ==========================================================================
 * FreeRTOS V10.4.6 配置（STM32F103VE / 72MHz / Keil ARMCC5 / RVDS CM3 移植）
 *
 * 关键点：
 *   1) 节拍 1kHz，SysTick 归 FreeRTOS 管，业务代码不能再自己配 SysTick；
 *   2) 中断优先级分组必须是 NVIC_PriorityGroup_4（4 位全是抢占优先级），
 *      由 main.c 里 NVIC_PriorityGroupConfig 设置；
 *   3) configMAX_SYSCALL_INTERRUPT_PRIORITY = 5：
 *      优先级 0~4 的中断不受临界区屏蔽（USART 放在 1，收发不会被 DHT11 采样打断）；
 *      优先级 5~15 的中断会被临界区屏蔽，也不能调用 FreeRTOS 的 FromISR 接口。
 * ========================================================================== */

#include "stm32f10x.h"

#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (SystemCoreClock)
#define configTICK_RATE_HZ                      ((TickType_t)1000)

#define configMAX_PRIORITIES                    (7)
#define configMINIMAL_STACK_SIZE                ((unsigned short)128)
#define configMAX_TASK_NAME_LEN                 (16)

#define configTOTAL_HEAP_SIZE                   ((size_t)(8 * 1024))   /* heap_4，8KB 够 5 个任务 + 队列 */
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configQUEUE_REGISTRY_SIZE               0   /* ARMCC5 是 C90：关掉队列注册表，避免 queue.c 里 C99 声明写法报错 */
#define configUSE_QUEUE_SETS                    0
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_APPLICATION_TASK_TAG          0

#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            1

/* 软件定时器先关掉，省 RAM；要学定时器把这几个打开即可 */
#define configUSE_TIMERS                        0

#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configGENERATE_RUN_TIME_STATS           0

/* ---- 可选 API ---- */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xTaskGetIdleTaskHandle          1

/* ---- 中断优先级（Cortex-M3 有 4 位优先级）---- */
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS                     __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS                     4
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5

#define configKERNEL_INTERRUPT_PRIORITY \
        (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ---- 断言：停在这里，方便调试器抓现场 ---- */
#define configASSERT(x) \
    if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;) { } }

/* ---- 把移植层的三个 handler 接到启动文件的向量名上 ---- */
#define vPortSVCHandler                         SVC_Handler
#define xPortPendSVHandler                      PendSV_Handler
#define xPortSysTickHandler                     SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
