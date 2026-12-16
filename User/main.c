#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "usart.h"
#include "bsp_dht11.h"
#include "app_tasks.h"

/* ==========================================================================
 * FreeRTOS 版主程序（STM32F103VE / 72MHz）
 *
 * 和原来裸机版最大的区别：
 *   1) SysTick 交给 FreeRTOS 当 1kHz 系统节拍，这里不再 SysTick_Config；
 *   2) main 只做硬件初始化 + 建任务，然后 vTaskStartScheduler() 交权；
 *   3) 所有业务（LED 心跳、按键、蜂鸣器节拍、DHT11 采样、串口命令）
 *      都在 app_tasks.c 的任务里跑，没有任何业务循环留在 main 里。
 *
 * 中断优先级分组必须用 NVIC_PriorityGroup_4（4 位全是抢占优先级），
 * 否则 FreeRTOS 的 configMAX_SYSCALL_INTERRUPT_PRIORITY 判断会出错。
 * ========================================================================== */

int main(void)
{
    /* 1) 中断优先级分组：FreeRTOS 要求 4 位全给抢占优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    /* 2) 硬件初始化（要在调度器启动前做完） */
    LED_Init();          /* PB5/PB1/PB0，先全灭 */
    Beep_Init();         /* PA8 */
    Key_Init();          /* PA0 / PC13，纯输入 + 记录空闲电平 */
    USART_Config();      /* PA9/PA10, 115200-8-N-1，RXNE/TXE 中断 + 环形缓冲 */
    DHT11_Init();        /* PE6，空闲拉高 */

    /* 3) 建队列和任务（UART / DHT11 / KEY / LED / BEEP） */
    App_TasksStart();

    /* 4) 上电自检信息（调度器还没起来，先把 banner 打出去） */
    USART_PrintBanner();

    /* 5) 启动调度器：正常情况下不会返回 */
    vTaskStartScheduler();

    /* 堆不够导致调度器起不来时会走到这里 */
    for (;;)
    {
    }
}

/* ---------------- 中断服务函数 ---------------- */

/* USART1：RXNE 收字节入环 / TXE 从环取字节发
 * 中断里只搬字节，不调用 FreeRTOS 接口，所以可以放在优先级 1（不被临界区屏蔽），
 * 这样 DHT11 收码的 4ms 临界区里串口也不会丢数据。 */
void USART1_IRQHandler(void)
{
    USART_IrqHandler();
}

/*********************************************END OF FILE**********************/
