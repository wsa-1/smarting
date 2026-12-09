#include "stm32f10x.h"
#include "beep.h"

/* ===== 手动触发按键：KEY1 接 PA0（见原理图"按键"部分） =====
 * 电路：3V3 -> R4(4.7K) 上拉 -> 按键 K1 到 GND，节点经 R7(1K) 到 PA0
 * 所以：松开 = 高电平，按下 = 低电平 */
#define KEY_RCC     RCC_APB2Periph_GPIOA
#define KEY_PORT    GPIOA
#define KEY_PIN     GPIO_Pin_0

static void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin  = KEY_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;      /* 上拉输入 */
    GPIO_Init(KEY_PORT, &GPIO_InitStructure);
}

/* 检测一次按下，返回 1 表示有效按下（已消抖，并等待松手） */
static uint8_t Key_Pressed(void)
{
    if (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET)
    {
        Beep_DelayMs(20);                              /* 消抖 20ms */
        if (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET)
        {
            while (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET);  /* 等松手 */
            return 1;
        }
    }
    return 0;
}

/**
  * @brief  主函数：手动按 KEY1 响一次 SOS 求救信号
  */
int main(void)
{
    Beep_Init();                    /* 初始化蜂鸣器控制脚 PA8 */
    Key_Init();                     /* 初始化手动触发按键 PA0 */

    while (1)
    {
        if (Key_Pressed())          /* 手动触发：不按键就不响 */
        {
            Beep_SOS();             /* ... --- ... */
            Beep_DelayMs(800);      /* 响完停一下，方便连续按 */
        }
    }
}

/*********************************************END OF FILE**********************/
