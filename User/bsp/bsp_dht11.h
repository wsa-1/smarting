#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/* ==========================================================================
 * DHT11 单总线温湿度传感器驱动
 *
 * 接线（野火 指南者 F103VE 板载温湿度接口，模块有洞的一面朝板外插）：
 *   VCC  -> 3.3V
 *   GND  -> GND
 *   DATA -> PE6        <-- 只改下面三个宏就能换到别的引脚
 *
 * 注意：模块自带 4.7k 上拉就不用再加电阻；裸传感器必须在 DATA 与 VCC
 *       之间接 4.7k~10k 上拉，否则读出来永远是“无应答”。
 *
 * 时序（按奥松 2022-12 版说明书）：
 *   主机拉低 18~30ms -> 释放总线 -> DHT11 应答(拉低 83us + 拉高 87us)
 *   -> 40bit 数据(每 bit 低 50us + 高 26~28us=0 / 70us=1)
 *   5 字节 = 湿度整数, 湿度小数, 温度整数, 温度小数(bit7=符号), 校验和
 *
 * 说明书里的三条硬约束，调用方要遵守：
 *   1) 上电后等 2s 再读，传感器需要稳定；
 *   2) 两次通信间隔不得小于 2s，否则数据不准甚至通信失败；
 *   3) 每轮通信结束进入待机，下次读到的是上一轮的测量值，
 *      所以要求“连读两次，取第二次”才是当前环境值。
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

void    DHT11_Init(void);                        /* GPIO 配置，总线释放为高 */
uint8_t DHT11_Read(DHT11_DataTypeDef *out);      /* 1 = 读取成功，0 = 失败   */

#endif /* __BSP_DHT11_H */
