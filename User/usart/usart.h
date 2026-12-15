#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/* USART1 调试串口：PA9(TX) / PA10(RX)，115200-8-N-1
 *
 * 收发全部按字节（uint8_t）处理，接口里不出现 char* / 字符串函数：
 *   - 发送：USART_SendByte() 入发送环，USART_SendBytes() 连续送 n 个字节；
 *   - 接收：RXNE 中断把字节塞进接收环，主循环 USART_Process() 攒行，
 *           收到回车后把 (uint8_t 缓冲, 字节数) 交给 USART_HandleLine() 解析。
 */
#define USART_DEBUG             USART1
#define USART_DEBUG_RCC         RCC_APB2Periph_USART1
#define USART_GPIO_RCC          RCC_APB2Periph_GPIOA
#define USART_AFIO_RCC          RCC_APB2Periph_AFIO

#define USART_TX_PORT           GPIOA
#define USART_TX_PIN            GPIO_Pin_9
#define USART_RX_PORT           GPIOA
#define USART_RX_PIN            GPIO_Pin_10

#define USART_BAUDRATE          115200U
#define USART_IRQn              USART1_IRQn

/* 一行最多 64 个字节（不含结尾的 '\0'），超出部分丢弃并提示 */
#define USART_LINE_MAX          64U

void USART_Config(void);                             /* GPIO + USART1 + NVIC（不与库函数 USART_Init 重名） */
void USART_SendByte(uint8_t ch);                     /* 只入发送环，立刻返回 */
void USART_SendBytes(const uint8_t *buf, uint16_t len);   /* 连续送 len 个字节 */
void USART_SendLineBytes(const uint8_t *buf, uint16_t len);/* 同上，末尾补 \r\n */
void USART_PrintBanner(void);                        /* 上电自检信息 */

void USART_IrqHandler(void);                         /* 在 USART1_IRQHandler 里调用：RXNE/TXE 只搬字节 */
void USART_Process(void);                            /* 主循环里调用：取字节、攒行、解析 */
void USART_HandleLine(const uint8_t *buf, uint8_t len);  /* 一整行的字节交给它解析命令 */

#endif
