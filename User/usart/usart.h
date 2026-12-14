#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/* USART1 调试串口：PA9(TX) / PA10(RX)，115200-8-N-1
 * 用接收中断（RXNE）做“打字回显”，配合野火多功能调试助手的串口调试页使用。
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

void USART_Config(void);                    /* GPIO + USART1 + NVIC（不与库函数 USART_Init 重名） */
void USART_SendByte(uint8_t ch);
void USART_SendString(const char *str);
void USART_SendLine(const char *str);       /* 末尾自动补 \r\n */
void USART_PrintBanner(void);               /* 上电自检信息 */
void USART_EchoHandler(void);               /* 在 USART1_IRQHandler 里调用 */

#endif
