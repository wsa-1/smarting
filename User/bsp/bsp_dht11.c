#include "bsp_dht11.h"

/* ==========================================================================
 * DHT11 驱动实现（单总线，纯 GPIO 位操作，不占用定时器）
 *
 * 微秒延时用 Cortex-M3 的 DWT 周期计数器（72MHz 下 1us = 72 个周期），
 * 不抢 SysTick（SysTick 已经交给 FreeRTOS 当 1ms 节拍），也不会被空循环
 * 的编译器优化带偏。
 *
 * 读取流程：
 *   1) DHT11_StartSignalBegin()：主机拉低总线，持续 >=18ms（RTOS 里用 vTaskDelay）；
 *   2) DHT11_ReadFrame()：释放总线 30us -> 等应答(低83us + 高87us)
 *      -> 逐位收 40bit -> 校验和比对。
 * ========================================================================== */

#define DHT11_TIMEOUT_US        120U     /* 等电平变化的超时，单位 us      */
#define DHT11_START_LOW_MS      20U      /* 起始信号：拉低 20ms（要求 >=18ms） */
#define DHT11_RELEASE_US        30U      /* 释放总线后等待 DHT11 拉低       */
#define DHT11_BIT_SAMPLE_US     40U      /* 每位在 40us 处采样判 0/1       */

/* ---------------- DWT 周期计数器做微秒延时 ---------------- */

/* CMSIS 的 core_cm3.h 里没有放出 DWT 的结构体，这里直接用寄存器地址：
 *   DEMCR 0xE000EDFC bit24 = TRCENA（跟踪模块总开关）
 *   DWT_CTRL 0xE0001000 bit0 = CYCCNTENA（周期计数器使能）
 *   DWT_CYCCNT 0xE0001004 = 72MHz 下的周期计数
 */
#define DHT11_DEMCR          (*(volatile uint32_t *)0xE000EDFCUL)
#define DHT11_DWT_CTRL       (*(volatile uint32_t *)0xE0001000UL)
#define DHT11_DWT_CYCCNT     (*(volatile uint32_t *)0xE0001004UL)
#define DHT11_DEMCR_TRCENA   (1UL << 24)
#define DHT11_DWT_CYCCNTENA  (1UL << 0)

static void DHT11_DelayInit(void)
{
    DHT11_DEMCR      |= DHT11_DEMCR_TRCENA;      /* 打开跟踪与调试模块 */
    DHT11_DWT_CYCCNT  = 0U;
    DHT11_DWT_CTRL   |= DHT11_DWT_CYCCNTENA;     /* 使能周期计数器 */
}

static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start  = DHT11_DWT_CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000U);

    while ((uint32_t)(DHT11_DWT_CYCCNT - start) < cycles)
        ;
}

static void DHT11_DelayMs(uint32_t ms)
{
    while (ms-- != 0U)
        DHT11_DelayUs(1000U);
}

/* ---------------- 引脚方向切换 ---------------- */

static void DHT11_PinOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static void DHT11_PinInput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;    /* 上拉输入，没模块上拉也能用 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/* 等引脚变成指定电平，超时返回 0 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint16_t timeout_us)
{
    while (timeout_us-- != 0U)
    {
        if (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == level)
            return 1U;
        DHT11_DelayUs(1U);
    }
    return 0U;
}

/* ---------------- 对外接口 ---------------- */

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    DHT11_DelayInit();
    DHT11_PinOutput();
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);   /* 空闲态总线拉高 */
}

void DHT11_StartSignalBegin(void)
{
    DHT11_PinOutput();
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);  /* 起始信号：拉低 */
}

uint8_t DHT11_ReadFrame(DHT11_DataTypeDef *out)
{
    uint8_t buf[5];
    uint8_t i, j;

    if (out == 0)
        return 0U;

    /* 1) 释放总线，等 DHT11 应答 */
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    DHT11_DelayUs(DHT11_RELEASE_US);
    DHT11_PinInput();

    if (DHT11_WaitLevel(0U, DHT11_TIMEOUT_US) == 0U)   /* 等 DHT11 把总线拉低 */
        return 0U;
    if (DHT11_WaitLevel(1U, DHT11_TIMEOUT_US) == 0U)   /* 应答低电平结束      */
        return 0U;
    if (DHT11_WaitLevel(0U, DHT11_TIMEOUT_US) == 0U)   /* 应答高电平结束      */
        return 0U;

    /* 2) 连续收 5 个字节（40bit，高位在前） */
    for (i = 0U; i < 5U; i++)
    {
        buf[i] = 0U;
        for (j = 0U; j < 8U; j++)
        {
            if (DHT11_WaitLevel(1U, DHT11_TIMEOUT_US) == 0U)   /* 每 bit 前的 50us 低电平 */
                return 0U;

            DHT11_DelayUs(DHT11_BIT_SAMPLE_US);                /* 40us 后采样 */

            buf[i] <<= 1;
            if (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) != 0U)
            {
                buf[i] |= 1U;
                if (DHT11_WaitLevel(0U, DHT11_TIMEOUT_US) == 0U)   /* 等高电平结束 */
                    return 0U;
            }
        }
    }

    /* 3) 校验：前 4 字节之和的低 8 位 == 校验字节 */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
        return 0U;

    out->humi_int  = buf[0];
    out->humi_dec  = buf[1];
    out->temp_int  = buf[2];
    out->temp_dec  = (uint8_t)(buf[3] & 0x7FU);                 /* 低 7 位是小数 */
    out->temp_sign = ((buf[3] & 0x80U) != 0U) ? 1U : 0U;        /* bit7 = 负温度 */

    return 1U;
}

uint8_t DHT11_Read(DHT11_DataTypeDef *out)
{
    DHT11_StartSignalBegin();
    DHT11_DelayMs(DHT11_START_LOW_MS);
    return DHT11_ReadFrame(out);
}

/*********************************************END OF FILE**********************/
