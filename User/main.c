#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "delay.h"

/* ==========================================================================
 * 智能手环 · 综合演示版（几天来全部功能的合并版，STM32F103 + 标准外设库）
 *
 * 【按键】
 *   K1 (PA0)  短按：切换模式，循环  RGB 全彩演示 -> 红灯常亮 -> 三色全灭 -> 回到演示
 *   K2 (PC13) 短按：蜂鸣器响一轮 SOS（... --- ...），约 4 秒
 *
 * 【RGB 演示脚本】共阳低电平点亮，每色 800ms：
 *   红 -> 绿 -> 蓝 -> 黄(红+绿) -> 青(绿+蓝) -> 品红(红+蓝) -> 白(全亮) -> 全灭 300ms -> 循环
 *
 * 【说明】
 *   - 全程只用 GPIO 轮询 + 忙等延时，不使用定时器、外部中断、SysTick 中断；
 *   - 演示按 20ms 节拍推进，所以按键在任何时候都能立刻响应；
 *   - 引脚和电平宏都在 bsp_led.h / bsp_key.h / beep.h 里，换板只改头文件。
 * ========================================================================== */

#define TICK_MS     20U     /* 主循环节拍 (ms) */

/* ---- RGB 演示脚本：每一步点亮的引脚掩码，0 表示全灭 ---- */
static const uint16_t rgb_script[] = {
    LED_R_PIN,
    LED_G_PIN,
    LED_B_PIN,
    LED_R_PIN | LED_G_PIN,                        /* 红 + 绿 = 黄   */
    LED_G_PIN | LED_B_PIN,                        /* 绿 + 蓝 = 青   */
    LED_R_PIN | LED_B_PIN,                        /* 红 + 蓝 = 品红 */
    LED_R_PIN | LED_G_PIN | LED_B_PIN,            /* 三色全亮 = 白  */
    0                                             /* 全灭，做间隔   */
};

/* ---- 每一步保持的时间 (ms)，与上面一一对应 ---- */
static const uint16_t rgb_hold[] = { 800, 800, 800, 800, 800, 800, 800, 300 };

#define RGB_STEPS   (sizeof(rgb_script) / sizeof(rgb_script[0]))

/* ---- 工作模式 ---- */
typedef enum
{
    MODE_RGB = 0,       /* RGB 全彩循环演示 */
    MODE_LED_ON,        /* 红灯常亮         */
    MODE_LED_OFF,       /* 三色全灭         */
    MODE_MAX
} mode_t;

static mode_t   g_mode  = MODE_RGB;
static uint8_t  g_step  = 0;
static uint16_t g_ticks = 0;

/* 显示脚本中的某一步 */
static void ShowStep(uint8_t step)
{
    if (rgb_script[step] == 0)
        LED_AllOff();
    else
        LED_Set(rgb_script[step]);
}

int main(void)
{
    LED_Init();                 /* RGB LED：PB5 / PB1 / PB0   */
    Beep_Init();                /* 蜂鸣器：PA8                */
    Key_Init();                 /* 按键：PA0 / PC13           */

    ShowStep(0);                /* 上电先点亮演示第一步        */

    while (1)
    {
        /* ---------- K1：切换模式 ---------- */
        if (Key1_Pressed())
        {
            g_mode  = (mode_t)(((uint8_t)g_mode + 1U) % (uint8_t)MODE_MAX);
            g_step  = 0;
            g_ticks = 0;

            if (g_mode == MODE_RGB)
                ShowStep(0);
            else if (g_mode == MODE_LED_ON)
                LED_On();
            else
                LED_AllOff();
        }

        /* ---------- K2：SOS 求救信号 ---------- */
        if (Key2_Pressed())
        {
            Beep_SOS();
        }

        /* ---------- RGB 演示：按节拍推进 ---------- */
        if (g_mode == MODE_RGB)
        {
            Delay_Ms(TICK_MS);
            g_ticks++;
            if (g_ticks >= (rgb_hold[g_step] / TICK_MS))
            {
                g_ticks = 0;
                g_step  = (uint8_t)((g_step + 1U) % RGB_STEPS);
                ShowStep(g_step);
            }
        }
        else
        {
            Delay_Ms(TICK_MS);
        }
    }
}

/*********************************************END OF FILE**********************/
