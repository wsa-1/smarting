#include "bsp_key.h"
#include "delay.h"

/* 双方向自适应按键扫描：
 *  - 初始化时读取一次作为空闲电平 idle；
 *  - 电平离开 idle（按下，无论变高还是变低）-> 消抖确认 -> 锁存并返回一次；
 *  - 电平回到 idle（松手）-> 清锁存，等待下一次按下。
 * 不使用定时器 / 中断，主循环不被长时间阻塞。
 */

typedef struct {
    uint8_t lock;
    uint8_t idle;
} key_t;

static key_t key1 = {0, 0};
static key_t key2 = {0, 0};

static uint8_t Key_Scan(GPIO_TypeDef *port, uint16_t pin, key_t *k)
{
    uint8_t level;

    level = (GPIO_ReadInputDataBit(port, pin) == Bit_SET) ? 1 : 0;

    if (!k->lock)
    {
        if (level != k->idle)                          /* 离开空闲态：按下 */
        {
            Delay_Ms(KEY_DELAY_MS);                    /* 软件消抖 */
            level = (GPIO_ReadInputDataBit(port, pin) == Bit_SET) ? 1 : 0;
            if (level != k->idle)
            {
                k->lock = 1;
                return 1;
            }
        }
    }
    else
    {
        if (level == k->idle)                          /* 回到空闲态：松手 */
            k->lock = 0;
    }
    return 0;
}

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_RCC, ENABLE);
    RCC_APB2PeriphClockCmd(KEY2_RCC, ENABLE);
    /* PC13 属于后备域引脚，需使能 PWR / BKP 时钟 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;   /* 浮空，由板上电阻决定空闲电平 */

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    /* 记录上电空闲电平作为基准 */
    key1.idle = (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) ? 1 : 0;
    key2.idle = (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) ? 1 : 0;
}

uint8_t Key1_Pressed(void)
{
    return Key_Scan(KEY1_PORT, KEY1_PIN, &key1);
}

uint8_t Key2_Pressed(void)
{
    return Key_Scan(KEY2_PORT, KEY2_PIN, &key2);
}
