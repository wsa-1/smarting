#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/* ==========================================================================
 * DHT11 单总线温湿度传感器驱动（野火 指南者 F103VE）
 *
 * 接线：VCC 3.3V / GND / DATA -> PE6（板载温湿度接口，模块有网格孔一面朝板外）
 *       裸传感器要在 DATA 与 VCC 之间加 4.7k 上拉；3.3V 供电时连线别超 1m
 *
 * 时序（奥松 DHT11 说明书）：
 *   主机拉低 18~30ms -> 释放总线 -> DHT11 应答(低83us + 高87us)
 *   -> 40bit 数据(每 bit 低50us + 高26~28us=0 / 70us=1)
 *   5 字节 = 湿度整数, 湿度小数, 温度整数, 温度小数(bit7=符号), 校验和
 *
 * 三条硬约束（调用方负责）：
 *   1) 上电等 2s 再通信；
 *   2) 两次通信间隔 >= 2s；
 *   3) 每轮结束进待机，下次读到的是上一轮的测量值，要连读两次取第二次。
 *
 * 两种用法：
 *   裸机：DHT11_Read()，内部把 20ms 起始信号也一起做完；
 *   有 RTOS：DHT11_StartSignalBegin() -> vTaskDelay(20ms) -> DHT11_ReadFrame()，
 *            这样 20ms 可以让出 CPU，只有 4ms 的收码阶段需要临界区保护。
 * ========================================================================== */

/* ---- 引脚定义：改这里就能换引脚 ---- */
#define DHT11_GPIO_CLK      RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PORT     GPIOE
#define DHT11_GPIO_PIN      GPIO_Pin_6

/* ---- 读回的数据 ---- */
typedef struct
{
    uint8_t humi_int;      /* 湿度整数部分 %RH   */
    uint8_t humi_dec;      /* 湿度小数部分       */
    uint8_t temp_int;      /* 温度整数部分 ℃     */
    uint8_t temp_dec;      /* 温度小数部分（已去掉符号位） */
    uint8_t temp_sign;     /* 1 = 零下（原始字节 bit7 为 1），0 = 零上 */
} DHT11_DataTypeDef;

void    DHT11_Init(void);                            /* GPIO 配置，总线释放为高 */

/* 起始信号第一步：把总线拉低（调用方自己保证低电平持续 >=18ms） */
void    DHT11_StartSignalBegin(void);

/* 释放总线并接收一帧：内含 30us 释放延时 + 应答检测 + 40bit + 校验
 * 整段约 4ms，期间不能被别的任务抢走，RTOS 里请用 taskENTER_CRITICAL 包住 */
uint8_t DHT11_ReadFrame(DHT11_DataTypeDef *out);     /* 1 = 成功，0 = 失败 */

/* 裸机版：起始拉低 20ms 也在里面，纯忙等 */
uint8_t DHT11_Read(DHT11_DataTypeDef *out);

#endif /* __BSP_DHT11_H */
