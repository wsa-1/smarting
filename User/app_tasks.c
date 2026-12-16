#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_tasks.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "usart.h"
#include "bsp_dht11.h"

/* ==========================================================================
 * 五个任务 + 一个队列，把原来裸机的所有功能接管过来
 * ========================================================================== */

/* ---------------- 任务参数 ---------------- */
#define TASK_PRIO_UART      3U
#define TASK_PRIO_DHT11     2U
#define TASK_PRIO_KEY       2U
#define TASK_PRIO_LED       1U
#define TASK_PRIO_BEEP      1U

#define STACK_UART          256U        /* 单位：字（4 字节），下同 */
#define STACK_DHT11         256U
#define STACK_KEY           160U
#define STACK_LED           128U
#define STACK_BEEP          128U

#define LED_BLINK_PERIOD_MS 500U        /* 心跳：亮 500ms / 灭 500ms */
#define KEY_SCAN_PERIOD_MS  20U         /* 按键扫描周期，兼作消抖间隔 */
#define UART_LOOP_DELAY_MS  20U
#define DHT_PERIOD_MS       2500U       /* 采样周期，说明书要求 >=2s */
#define DHT_MIN_GAP_MS      2000U       /* 两次通信的最小间隔 */
#define DHT_POWERUP_MS      2000U       /* 上电后等传感器稳定 */

/* ---------------- DHT11 结果消息 ---------------- */
typedef struct
{
    uint16_t        seq;        /* 第几次采样 */
    uint8_t         ok;         /* 1 = 读成功 */
    DHT11_DataTypeDef data;
} DhtMsg_t;

static QueueHandle_t s_dht_queue   = NULL;
static TaskHandle_t  s_dht_task    = NULL;

/* ---------------- 文本常量：设备只发 ASCII ---------------- */
static const uint8_t T_HASH[]  = "#";
static const uint8_t T_T[]     = "  T=";
static const uint8_t T_DOT[]   = ".";
static const uint8_t T_C[]     = "C";
static const uint8_t T_H[]     = "  H=";
static const uint8_t T_RH[]    = "%RH";
static const uint8_t T_SP[]    = "  ";
static const uint8_t T_CRLF[]  = "\r\n";
static const uint8_t T_FAIL[]  = "FAIL: no response / checksum error"
                                 " -> check DATA on PE6 and 4.7k pull-up";

#define SEND(t)   USART_SendBytes((const uint8_t *)(t), (uint16_t)(sizeof(t) - 1U))

static void SendUInt16(uint16_t v)
{
    uint8_t buf[5];
    uint8_t n = 0U;

    if (v == 0U)
    {
        USART_SendByte((uint8_t)'0');
        return;
    }
    while (v > 0U)
    {
        buf[n] = (uint8_t)('0' + (v % 10U));
        n++;
        v /= 10U;
    }
    while (n > 0U)
    {
        n--;
        USART_SendByte(buf[n]);
    }
}

static void SendDigit(uint8_t v)
{
    USART_SendByte((uint8_t)('0' + (v % 10U)));
}

static void PrintDht(const DhtMsg_t *m)
{
    SEND(T_HASH);
    SendUInt16(m->seq);
    SEND(T_SP);

    if (m->ok != 0U)
    {
        SEND(T_T);
        if (m->data.temp_sign != 0U)
            USART_SendByte((uint8_t)'-');
        SendUInt16((uint16_t)m->data.temp_int);
        SEND(T_DOT);
        SendDigit(m->data.temp_dec);
        SEND(T_C);

        SEND(T_H);
        SendUInt16((uint16_t)m->data.humi_int);
        SEND(T_DOT);
        SendDigit(m->data.humi_dec);
        SEND(T_RH);
    }
    else
    {
        SEND(T_FAIL);
    }
    SEND(T_CRLF);
}

/* ============================== 串口任务 ==============================
 * 20ms 轮询一次接收环（原 USART_Process 的活儿），顺便等队列里的温湿度，
 * 拿到就打印。用 xQueueReceive 带超时，没数据时任务处于阻塞态，不占 CPU。
 */
static void AppUartTask(void *pvParameters)
{
    DhtMsg_t msg;

    (void)pvParameters;

    for (;;)
    {
        USART_Process();

        if (xQueueReceive(s_dht_queue, &msg, pdMS_TO_TICKS(UART_LOOP_DELAY_MS)) == pdPASS)
        {
            PrintDht(&msg);
        }
    }
}

/* ============================== DHT11 任务 ==============================
 * 上电先等 2s，读一次丢掉（那轮读到的不是当前环境值），等 2s 再读一次拿到真值；
 * 之后用「通知 + 2.5s 超时」等：平时 2.5s 一轮，K1 按下可以立刻插一次，
 * 但仍强制满足 2s 最小间隔（说明书硬约束）。
 *
 * 时序要求最严的是 40bit 接收（约 4ms），这段用 taskENTER_CRITICAL 屏蔽任务切换；
 * 因为 USART 中断优先级是 1（高于 configMAX_SYSCALL_INTERRUPT_PRIORITY=5），
 * 临界区里串口收发照样能进中断，不会丢字节。
 */
static void AppDht11Task(void *pvParameters)
{
    DhtMsg_t msg;
    uint32_t last_tick;
    uint32_t now_tick;
    uint32_t wait_ms;
    uint16_t seq = 0U;
    uint8_t  ok;
    uint8_t  i;

    (void)pvParameters;

    /* 1) 上电稳定期 */
    vTaskDelay(pdMS_TO_TICKS(DHT_POWERUP_MS));

    /* 2) 第一帧丢弃：传感器这轮测的是上电前的环境 */
    DHT11_StartSignalBegin();
    vTaskDelay(pdMS_TO_TICKS(20));           /* 拉低 20ms，阻塞等待不占 CPU */
    taskENTER_CRITICAL();
    (void)DHT11_ReadFrame(&msg.data);
    taskEXIT_CRITICAL();

    vTaskDelay(pdMS_TO_TICKS(DHT_MIN_GAP_MS));

    last_tick = xTaskGetTickCount();

    for (;;)
    {
        /* 等 2.5s 到点，或者被 K1 的通知提前唤醒 */
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(DHT_PERIOD_MS));

        /* 保底：两次通信间隔不足 2s 就补够 */
        now_tick = xTaskGetTickCount();
        if ((uint32_t)(now_tick - last_tick) < pdMS_TO_TICKS(DHT_MIN_GAP_MS))
        {
            wait_ms = DHT_MIN_GAP_MS - (uint32_t)(now_tick - last_tick);
            vTaskDelay(pdMS_TO_TICKS(wait_ms));
        }

        /* 起始信号 + 接收，失败重试 3 次 */
        ok = 0U;
        for (i = 0U; i < 3U; i++)
        {
            DHT11_StartSignalBegin();
            vTaskDelay(pdMS_TO_TICKS(20));

            taskENTER_CRITICAL();
            ok = DHT11_ReadFrame(&msg.data);
            taskEXIT_CRITICAL();

            if (ok != 0U)
                break;

            vTaskDelay(pdMS_TO_TICKS(30));
        }

        last_tick = xTaskGetTickCount();

        seq++;
        msg.seq = seq;
        msg.ok  = ok;

        (void)xQueueSend(s_dht_queue, &msg, 0);   /* 队列满就丢，串口任务优先保证实时 */
    }
}

/* ============================== 按键任务 ==============================
 * 20ms 扫一次，取代原来的 EXTI 双边沿 + 中断里 Delay_Ms 消抖。
 * K1：停闪、翻转一次、继续闪，并通知 DHT11 任务立刻采一次
 * K2：切换蜂鸣器档位（停 -> 持续响 -> 间歇 -> 停）
 */
static void AppKeyTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        if (Key1_Scan() != 0U)
        {
            LED_BlinkStop();
            LED_Toggle();
            LED_BlinkStart();

            if (s_dht_task != NULL)
            {
                (void)xTaskNotifyGive(s_dht_task);
            }
        }

        if (Key2_Scan() != 0U)
        {
            Beep_NextState();
        }

        vTaskDelay(pdMS_TO_TICKS(KEY_SCAN_PERIOD_MS));
    }
}

/* ============================== LED 任务 ==============================
 * 心跳：使能闪烁时每 500ms 翻转一次 PB5，取代 SysTick 里的计数。
 */
static void AppLedTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(LED_BLINK_PERIOD_MS));

        if (LED_BlinkIsOn() != 0U)
        {
            LED_Toggle();
        }
    }
}

/* ============================== 蜂鸣器任务 ==============================
 * 每 500ms 走一次节拍，取代 TIM3 更新中断；只有间歇档位才真的翻转。
 */
static void AppBeepTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(BEEP_BLINK_MS));
        Beep_BlinkTick();
    }
}

/* ============================== 创建任务 ============================== */

void App_TasksStart(void)
{
    s_dht_queue = xQueueCreate(4U, sizeof(DhtMsg_t));

    xTaskCreate(AppUartTask,  "UART",  STACK_UART,  NULL, TASK_PRIO_UART,  NULL);
    xTaskCreate(AppDht11Task, "DHT11", STACK_DHT11, NULL, TASK_PRIO_DHT11, &s_dht_task);
    xTaskCreate(AppKeyTask,   "KEY",   STACK_KEY,   NULL, TASK_PRIO_KEY,   NULL);
    xTaskCreate(AppLedTask,   "LED",   STACK_LED,   NULL, TASK_PRIO_LED,   NULL);
    xTaskCreate(AppBeepTask,  "BEEP",  STACK_BEEP,  NULL, TASK_PRIO_BEEP,  NULL);
}

/* ============================== 钩子函数 ============================== */

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

/*********************************************END OF FILE**********************/
