#include "usart.h"

/* USART1 调试串口（PA9/PA10，115200-8-N-1）
 *
 *  - 发送：查询 TXE 后写 DR，用于上电打印自检信息和回显；
 *  - 接收：打开 RXNE 中断，收到一个字符就在中断里把它发回去（echo）；
 *  - 不用 printf，避免半主机/微库配置的坑，直接用寄存器级发送函数。
 */

void USART_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1) 时钟：GPIOA + USART1 + AFIO */
    RCC_APB2PeriphClockCmd(USART_GPIO_RCC | USART_DEBUG_RCC | USART_AFIO_RCC, ENABLE);

    /* 2) PA9 -> 复用推挽输出（TX）；PA10 -> 浮空输入（RX） */
    GPIO_InitStructure.GPIO_Pin   = USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_TX_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART_RX_PORT, &GPIO_InitStructure);

    /* 3) 115200-8-N-1，只收发、无硬件流控 */
    USART_InitStructure.USART_BaudRate            = USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART_DEBUG, &USART_InitStructure);

    /* 4) 接收中断 */
    USART_ITConfig(USART_DEBUG, USART_IT_RXNE, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART_DEBUG, ENABLE);
}

void USART_SendByte(uint8_t ch)
{
    while (USART_GetFlagStatus(USART_DEBUG, USART_FLAG_TXE) == RESET)
        ;
    USART_SendData(USART_DEBUG, ch);
}

void USART_SendString(const char *str)
{
    while (*str)
        USART_SendByte((uint8_t)*str++);
}

void USART_SendLine(const char *str)
{
    USART_SendString(str);
    USART_SendString("\r\n");
}

/* 上电自检信息：和野火调试助手里看到的那几行保持同样格式 */
void USART_PrintBanner(void)
{
    USART_SendLine("");
    USART_SendLine("USART1 RXNE interrupt echo");
    USART_SendLine("Board: STM32F103ZE, 72MHz");
    USART_SendLine("USART1: PA9/PA10, 115200-8N1, type a char, MCU echoes it back.");
    USART_SendLine("KEY1 toggles LED (PB5), KEY2 cycles BEEP (on / blink / off).");
    USART_SendLine("");
}

/* 接收中断处理：RXNE 置位就取字符再发回去；回车自动补成 CRLF 方便看 */
void USART_EchoHandler(void)
{
    uint8_t ch;

    if (USART_GetITStatus(USART_DEBUG, USART_IT_RXNE) != RESET)
    {
        ch = (uint8_t)USART_ReceiveData(USART_DEBUG);   /* 读 DR 会自动清 RXNE */

        if (ch == '\r')
        {
            USART_SendString("\r\n");
        }
        else
        {
            USART_SendByte(ch);                          /* 原样回显 */
        }
    }
}
