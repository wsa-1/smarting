#include "usart.h"
#include "bsp_led.h"
#include "beep.h"

/* USART1 调试串口（PA9/PA10，115200-8-N-1）
 *
 * 全部按字节（uint8_t）处理，没有 char* 字符串接口：
 *   - RXNE 中断：收 1 个字节塞进接收环，立即返回；
 *   - TXE  中断：发送环有数据就写 DR，环空就关 TXE 中断；
 *   - UART 任务（app_tasks.c 的 AppUartTask）每 20ms 调一次 USART_Process()，
 *     从接收环取字节攒成一行，遇到 '\r'/'\n' 就把
 *     (行缓冲, 字节数) 交给 USART_HandleLine()。
 *
 * 文本常量也全用 uint8_t 数组存，长度靠 sizeof - 1 得到。
 */

/* ---------------- 环形缓冲 ---------------- */
#define USART_RX_BUF_SIZE       128U
#define USART_TX_BUF_SIZE       256U

static volatile uint8_t  s_rx_buf[USART_RX_BUF_SIZE];
static volatile uint16_t s_rx_head = 0, s_rx_tail = 0;

static volatile uint8_t  s_tx_buf[USART_TX_BUF_SIZE];
static volatile uint16_t s_tx_head = 0, s_tx_tail = 0;

/* ---------------- 行缓冲（字节缓冲 + 长度） ---------------- */
static uint8_t s_line[USART_LINE_MAX + 1U];
static uint8_t s_len  = 0;
static uint8_t s_full = 0;

/* ---------------- 文本常量：uint8_t 数组 ---------------- */
static const uint8_t TXT_CRLF[]        = "\r\n";
static const uint8_t TXT_BS_SP_BS[]    = "\b \b";

static const uint8_t TXT_LED[]         = "led";
static const uint8_t TXT_LED_TOGGLE[]  = "led toggle";
static const uint8_t TXT_LED_ON[]      = "led on";
static const uint8_t TXT_LED_OFF[]     = "led off";
static const uint8_t TXT_LED_1[]       = "led1";
static const uint8_t TXT_LED_0[]       = "led0";
static const uint8_t TXT_LED_Q[]       = "led?";

static const uint8_t TXT_BEEP[]        = "beep";
static const uint8_t TXT_BEEP_NEXT[]   = "beep next";
static const uint8_t TXT_BEEP_ON[]     = "beep on";
static const uint8_t TXT_BEEP_BLINK[]  = "beep blink";
static const uint8_t TXT_BEEP_OFF[]    = "beep off";
static const uint8_t TXT_BEEP_Q[]      = "beep?";

static const uint8_t TXT_INFO[]        = "info";
static const uint8_t TXT_HELP[]        = "help";
static const uint8_t TXT_QMARK[]       = "?";

/* 单字节命令 1~5 */
static const uint8_t TXT_1[]           = "1";
static const uint8_t TXT_2[]           = "2";
static const uint8_t TXT_3[]           = "3";
static const uint8_t TXT_4[]           = "4";
static const uint8_t TXT_5[]           = "5";

static const uint8_t TXT_UNKNOWN[]     = "unknown: ";
static const uint8_t TXT_HINT[]        = "type help for commands";
static const uint8_t TXT_TOO_LONG[]    = "[line too long, truncated]";

static const uint8_t TXT_LED_ON_ST[]   = "LED(PB5): ON";
static const uint8_t TXT_LED_OFF_ST[]  = "LED(PB5): OFF";

static const uint8_t TXT_BEEP_ON_ST[]  = "BEEP(PA8): ON, steady";
static const uint8_t TXT_BEEP_BL_ST[]  = "BEEP(PA8): BLINK, 500ms on / 500ms off";
static const uint8_t TXT_BEEP_OFF_ST[] = "BEEP(PA8): OFF";

static const uint8_t TXT_HELP_1[]      = "commands (case-insensitive):";
static const uint8_t TXT_HELP_2[]      = "  1=led on  2=led off  3=beep on  4=beep off  5=pause all";
static const uint8_t TXT_HELP_3[]      = "  led | led on | led off | led?";
static const uint8_t TXT_HELP_4[]      = "  beep | beep on | beep blink | beep off | beep?";
static const uint8_t TXT_HELP_5[]      = "  info | help";

static const uint8_t TXT_ST_PAUSE[]    = "ALL PAUSED: blink stopped, LED off, BEEP off";
static const uint8_t TXT_ST_BLINK[]    = "LED(PB5): BLINK 500ms";
static const uint8_t TXT_BLINK_CMD[]   = "blink";

static const uint8_t TXT_BN1[] = "";
static const uint8_t TXT_BN2[] = "FreeRTOS V10.4.6, 5 tasks, 1kHz tick, heap_4";
static const uint8_t TXT_BN3[] = "Board: STM32F103VE, 72MHz";
static const uint8_t TXT_BN4[] = "Tasks: LED/KEY/BEEP/UART/DHT11 (DHT11 print every 2.5s)";
static const uint8_t TXT_BN5[] = "USART1: PA9/PA10, 115200-8N1, send a digit, no Enter needed";
static const uint8_t TXT_BN6[] = "1=led on  2=led off  3=beep on  4=beep off  5=pause all";
static const uint8_t TXT_BN7[] = "KEY1 toggles LED, KEY2 cycles BEEP; DHT11 DATA on PE6.";
static const uint8_t TXT_BN8[] = "type help for commands";

/* 发送文本常数：数组名 + 长度自动算 */
#define SEND(t)        USART_SendBytes((const uint8_t *)(t), (uint16_t)(sizeof(t) - 1U))
#define SEND_LINE(t)   USART_SendLineBytes((const uint8_t *)(t), (uint16_t)(sizeof(t) - 1U))

/* ============================== 字节工具 ============================== */

/* A-Z 转小写，令 "LED ON" 与 "led on" 等价 */
static uint8_t LowerByte(uint8_t c)
{
    if (c >= (uint8_t)'A' && c <= (uint8_t)'Z')
        return (uint8_t)(c + 32U);
    return c;
}

/* 两个字节块比较（忽略大小写），长度不同直接判不等 */
static uint8_t SameBytes(const uint8_t *a, uint16_t alen, const uint8_t *b, uint16_t blen)
{
    uint16_t i;

    if (alen != blen)
        return 0;

    for (i = 0; i < alen; i++)
    {
        if (LowerByte(a[i]) != LowerByte(b[i]))
            return 0;
    }
    return 1;
}

/* ============================== 状态打印 ============================== */

/* 共阳接法：引脚为低电平才是点亮 */
static void ActLedState(void)
{
    if (GPIO_ReadOutputDataBit(LED_PORT, LED_R_PIN) == Bit_RESET)
        SEND_LINE(TXT_LED_ON_ST);
    else
        SEND_LINE(TXT_LED_OFF_ST);
}

static void ActBeepState(void)
{
    switch (Beep_GetState())
    {
    case BEEP_STATE_ON:
        SEND_LINE(TXT_BEEP_ON_ST);
        break;
    case BEEP_STATE_BLINK:
        SEND_LINE(TXT_BEEP_BL_ST);
        break;
    default:
        SEND_LINE(TXT_BEEP_OFF_ST);
        break;
    }
}

static void ActHelp(void)
{
    SEND_LINE(TXT_HELP_1);
    SEND_LINE(TXT_HELP_2);
    SEND_LINE(TXT_HELP_3);
    SEND_LINE(TXT_HELP_4);
    SEND_LINE(TXT_HELP_5);
}

/* ============================== 各条命令的动作 ============================== */

static void ActLedToggle(void)
{
    LED_BlinkStop();                  /* 手动控制前先停掉 LED 任务的闪烁 */
    LED_Toggle();
    ActLedState();
}

static void ActLedOn(void)
{
    LED_BlinkStop();
    LED_On();
    ActLedState();
}

static void ActLedOff(void)
{
    LED_BlinkStop();
    LED_Off();
    ActLedState();
}

/* 重新开始 500ms 闪烁（由 LED 任务用 vTaskDelay 计时） */
static void ActLedBlink(void)
{
    LED_BlinkStart();
    SEND_LINE(TXT_ST_BLINK);
}

static void ActBeepNext(void)
{
    Beep_NextState();                 /* 停 -> 持续响 -> 间歇 -> 停 */
    ActBeepState();
}

static void ActBeepOn(void)
{
    Beep_SetState(BEEP_STATE_ON);
    ActBeepState();
}

static void ActBeepBlink(void)
{
    Beep_SetState(BEEP_STATE_BLINK);
    ActBeepState();
}

static void ActBeepOff(void)
{
    Beep_SetState(BEEP_STATE_OFF);
    ActBeepState();
}

static void ActInfo(void)
{
    USART_PrintBanner();
}

/* 命令 5：全部暂停 —— 停闪 + 灯灭 + 蜂鸣器停 */
static void ActAllPause(void)
{
    LED_BlinkStop();
    LED_Off();
    Beep_SetState(BEEP_STATE_OFF);
    SEND_LINE(TXT_ST_PAUSE);
}

/* ============================== 命令表 ============================== */

typedef struct
{
    const uint8_t *text;
    uint8_t        len;
    void         (*action)(void);
} UsartCmd_t;

static const UsartCmd_t s_cmds[] =
{
    /* 单数字命令：1 灯亮 / 2 灯灭 / 3 蜂鸣器响 / 4 蜂鸣器停 / 5 全部暂停 */
    { TXT_1,          (uint8_t)(sizeof(TXT_1)          - 1U), ActLedOn     },
    { TXT_2,          (uint8_t)(sizeof(TXT_2)          - 1U), ActLedOff    },
    { TXT_3,          (uint8_t)(sizeof(TXT_3)          - 1U), ActBeepOn    },
    { TXT_4,          (uint8_t)(sizeof(TXT_4)          - 1U), ActBeepOff   },
    { TXT_5,          (uint8_t)(sizeof(TXT_5)          - 1U), ActAllPause  },

    { TXT_LED,        (uint8_t)(sizeof(TXT_LED)        - 1U), ActLedToggle },
    { TXT_LED_TOGGLE, (uint8_t)(sizeof(TXT_LED_TOGGLE) - 1U), ActLedToggle },
    { TXT_LED_ON,     (uint8_t)(sizeof(TXT_LED_ON)     - 1U), ActLedOn     },
    { TXT_LED_1,      (uint8_t)(sizeof(TXT_LED_1)      - 1U), ActLedOn     },
    { TXT_LED_OFF,    (uint8_t)(sizeof(TXT_LED_OFF)    - 1U), ActLedOff    },
    { TXT_LED_0,      (uint8_t)(sizeof(TXT_LED_0)      - 1U), ActLedOff    },
    { TXT_LED_Q,      (uint8_t)(sizeof(TXT_LED_Q)      - 1U), ActLedState  },
    { TXT_BLINK_CMD,  (uint8_t)(sizeof(TXT_BLINK_CMD)  - 1U), ActLedBlink  },

    { TXT_BEEP,       (uint8_t)(sizeof(TXT_BEEP)       - 1U), ActBeepNext  },
    { TXT_BEEP_NEXT,  (uint8_t)(sizeof(TXT_BEEP_NEXT)  - 1U), ActBeepNext  },
    { TXT_BEEP_ON,    (uint8_t)(sizeof(TXT_BEEP_ON)    - 1U), ActBeepOn    },
    { TXT_BEEP_BLINK, (uint8_t)(sizeof(TXT_BEEP_BLINK) - 1U), ActBeepBlink },
    { TXT_BEEP_OFF,   (uint8_t)(sizeof(TXT_BEEP_OFF)   - 1U), ActBeepOff   },
    { TXT_BEEP_Q,     (uint8_t)(sizeof(TXT_BEEP_Q)     - 1U), ActBeepState },

    { TXT_INFO,       (uint8_t)(sizeof(TXT_INFO)       - 1U), ActInfo      },
    { TXT_HELP,       (uint8_t)(sizeof(TXT_HELP)       - 1U), ActHelp      },
    { TXT_QMARK,      (uint8_t)(sizeof(TXT_QMARK)      - 1U), ActHelp      }
};

/* ============================== 整行解析 ============================== */

void USART_HandleLine(const uint8_t *buf, uint8_t len)
{
    uint8_t i;

    if (len == 0U)                     /* 空行忽略 */
        return;

    for (i = 0U; i < (uint8_t)(sizeof(s_cmds) / sizeof(s_cmds[0])); i++)
    {
        if (SameBytes(buf, len, s_cmds[i].text, s_cmds[i].len) != 0U)
        {
            s_cmds[i].action();
            return;
        }
    }

    /* 不认识：原样回显这一行的字节 */
    SEND(TXT_UNKNOWN);
    USART_SendLineBytes(buf, len);
    SEND_LINE(TXT_HINT);
}

/* ============================== 初始化 ============================== */

void USART_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    s_rx_head = 0; s_rx_tail = 0;
    s_tx_head = 0; s_tx_tail = 0;
    s_len = 0;     s_full = 0;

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

    /* 4) 先只开接收中断；TXE 中断等有数据要发时再打开 */
    USART_ITConfig(USART_DEBUG, USART_IT_RXNE, ENABLE);
    USART_ITConfig(USART_DEBUG, USART_IT_TXE,  DISABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART_DEBUG, ENABLE);
}

/* ============================== 发送：只入队 ============================== */

void USART_SendByte(uint8_t ch)
{
    uint16_t next = (uint16_t)((s_tx_head + 1U) % USART_TX_BUF_SIZE);

    while (next == s_tx_tail)               /* 发送环满则等中断腾位置 */
        ;

    s_tx_buf[s_tx_head] = ch;
    s_tx_head = next;

    USART_ITConfig(USART_DEBUG, USART_IT_TXE, ENABLE);   /* 让 TXE 中断去搬 */
}

void USART_SendBytes(const uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if (buf == 0)
        return;

    for (i = 0U; i < len; i++)
        USART_SendByte(buf[i]);
}

void USART_SendLineBytes(const uint8_t *buf, uint16_t len)
{
    USART_SendBytes(buf, len);
    USART_SendBytes(TXT_CRLF, (uint16_t)(sizeof(TXT_CRLF) - 1U));
}

/* 上电自检信息 */
void USART_PrintBanner(void)
{
    SEND_LINE(TXT_BN1);
    SEND_LINE(TXT_BN2);
    SEND_LINE(TXT_BN3);
    SEND_LINE(TXT_BN4);
    SEND_LINE(TXT_BN5);
    SEND_LINE(TXT_BN6);
    SEND_LINE(TXT_BN7);
    SEND_LINE(TXT_BN8);
    SEND_LINE(TXT_BN1);
}

/* ============================== 中断服务 ============================== */

/* 在 USART1_IRQHandler 里调用。只搬字节，不解析、不等待 */
void USART_IrqHandler(void)
{
    uint16_t next;

    /* --- 收：塞进接收环就返回 --- */
    if (USART_GetITStatus(USART_DEBUG, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART_DEBUG);   /* 读 DR 清 RXNE/ORE */

        next = (uint16_t)((s_rx_head + 1U) % USART_RX_BUF_SIZE);
        if (next != s_rx_tail)                                  /* 环满就丢，不阻塞 */
        {
            s_rx_buf[s_rx_head] = ch;
            s_rx_head = next;
        }
    }

    /* --- 发：环里有数据就写 DR，环空就关 TXE 中断 --- */
    if (USART_GetITStatus(USART_DEBUG, USART_IT_TXE) != RESET)
    {
        if (s_tx_tail != s_tx_head)
        {
            USART_SendData(USART_DEBUG, s_tx_buf[s_tx_tail]);
            s_tx_tail = (uint16_t)((s_tx_tail + 1U) % USART_TX_BUF_SIZE);
        }
        else
        {
            USART_ITConfig(USART_DEBUG, USART_IT_TXE, DISABLE);
        }
    }
}

/* 单字节数字命令：收到 1~5 立即执行，不需要回车 */
static void ExecDigit(uint8_t ch)
{
    switch (ch)
    {
    case (uint8_t)'1': ActLedOn();    break;    /* 灯亮 */
    case (uint8_t)'2': ActLedOff();   break;    /* 灯灭 */
    case (uint8_t)'3': ActBeepOn();   break;    /* 蜂鸣器响 */
    case (uint8_t)'4': ActBeepOff();  break;    /* 蜂鸣器停 */
    case (uint8_t)'5': ActAllPause(); break;    /* 全部暂停 */
    default: break;
    }
}

/* ============================== 主循环处理 ============================== */

/* 主循环里反复调用：取字节 -> 攒行 -> 回车时解析
 *   '\r' / '\n'  -> 一行结束
 *   '\b' / 0x7F  -> 退格（同时让调试助手显示退一格）
 *   其他         -> 存进 s_line[] 并原样回显
 */
void USART_Process(void)
{
    uint8_t ch;

    while (s_rx_tail != s_rx_head)
    {
        ch = s_rx_buf[s_rx_tail];
        s_rx_tail = (uint16_t)((s_rx_tail + 1U) % USART_RX_BUF_SIZE);

        if (ch == (uint8_t)'\r' || ch == (uint8_t)'\n')
        {
            SEND(TXT_CRLF);

            if (s_full != 0U)
                SEND_LINE(TXT_TOO_LONG);

            s_line[s_len] = 0U;
            USART_HandleLine(s_line, s_len);

            s_len  = 0U;
            s_full = 0U;
        }
        else if (ch >= (uint8_t)'1' && ch <= (uint8_t)'5' && s_len == 0U)
        {
            USART_SendByte(ch);                  /* 回显这个数字 */
            SEND(TXT_CRLF);
            ExecDigit(ch);                       /* 立即执行，不等回车 */
        }
        else if (ch == (uint8_t)'\b' || ch == 0x7FU)
        {
            if (s_len > 0U)
            {
                s_len--;
                USART_SendBytes(TXT_BS_SP_BS, (uint16_t)(sizeof(TXT_BS_SP_BS) - 1U));
            }
        }
        else if (s_len < USART_LINE_MAX)
        {
            s_line[s_len] = ch;
            s_len++;
            USART_SendByte(ch);                  /* 本地回显 */
        }
        else
        {
            s_full = 1U;
        }
    }
}
