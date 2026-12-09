#include "stm32f10x.h"

/* ==========================================================================
 * RGB 全彩 LED 演示（STM32F103，标准外设库）
 *
 * 原理图接线（RGBLED 5MM，共阳，引脚接 GND 点亮）：
 *   红灯 R  -> PB5   (TIM3 CH2)
 *   绿灯 G  -> PB1   (TIM3 CH4)
 *   蓝灯 B  -> PB0   (TIM3 CH3)
 *
 * 演示流程（每个状态保持约 800ms）：
 *   1. 依次单色亮：红 -> 绿 -> 蓝
 *   2. 两两融合：红+绿(黄) -> 绿+蓝(青) -> 红+蓝(品红)
 *   3. 三色全亮（白）
 *   然后循环。
 *
 * 说明：本板 LED 为共阳接法，引脚输出低电平点亮；
 *       若你的板子是共阴（高电平点亮），把下面 ON/OFF 电平对调即可。
 * ========================================================================== */

/* ---- 引脚定义 ---- */
#define RGB_R_RCC      RCC_APB2Periph_GPIOB
#define RGB_PORT       GPIOB
#define RGB_R_PIN      GPIO_Pin_5
#define RGB_G_PIN      GPIO_Pin_1
#define RGB_B_PIN      GPIO_Pin_0

/* 点亮/熄灭电平（共阳：低电平点亮） */
#define LED_ON(mask)   GPIO_ResetBits(RGB_PORT, (mask))
#define LED_OFF(mask)  GPIO_SetBits(RGB_PORT,   (mask))

static void RGB_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RGB_R_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGB_R_PIN | RGB_G_PIN | RGB_B_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;        /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RGB_PORT, &GPIO_InitStructure);

    /* 上电先全部熄灭（共阳：写高电平） */
    GPIO_SetBits(RGB_PORT, RGB_R_PIN | RGB_G_PIN | RGB_B_PIN);
}

/* ---- 简易毫秒延时（72MHz，不使用中断，纯忙等） ---- */
static void Delay_Ms(uint32_t ms)
{
    uint32_t i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 8000; j++);
}

/* ---- 按位掩码点亮指定颜色 ----
 * mask: 由 RGB_R_PIN / RGB_G_PIN / RGB_B_PIN 组合
 */
static void RGB_Set(uint16_t rgb_pin_mask)
{
    LED_OFF(RGB_R_PIN | RGB_G_PIN | RGB_B_PIN);   /* 先全部熄灭 */
    LED_ON(rgb_pin_mask);                          /* 再点亮指定颜色 */
}

/* 熄灭全部 */
static void RGB_AllOff(void)
{
    GPIO_SetBits(RGB_PORT, RGB_R_PIN | RGB_G_PIN | RGB_B_PIN);
}

int main(void)
{
    RGB_GPIO_Init();

    while (1)
    {
        /* 1. 三原色依次亮 */
        RGB_Set(RGB_R_PIN);                 /* 红 */
        Delay_Ms(800);
        RGB_Set(RGB_G_PIN);                 /* 绿 */
        Delay_Ms(800);
        RGB_Set(RGB_B_PIN);                 /* 蓝 */
        Delay_Ms(800);

        /* 2. 两两融合 */
        RGB_Set(RGB_R_PIN | RGB_G_PIN);     /* 红+绿 = 黄 */
        Delay_Ms(800);
        RGB_Set(RGB_G_PIN | RGB_B_PIN);     /* 绿+蓝 = 青 */
        Delay_Ms(800);
        RGB_Set(RGB_R_PIN | RGB_B_PIN);     /* 红+蓝 = 品红 */
        Delay_Ms(800);

        /* 3. 三色全亮 = 白 */
        RGB_Set(RGB_R_PIN | RGB_G_PIN | RGB_B_PIN);
        Delay_Ms(800);

        RGB_AllOff();
        Delay_Ms(300);
    }
}

/*********************************************END OF FILE**********************/
