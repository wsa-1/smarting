#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "beep.h"
#include "delay.h"

/* ==========================================================================
 * 按键独立控制（GPIO 轮询查询，不使用定时器 / 外部中断 / SysTick）
 *
 *   K1 (PA0)  -> 按一次翻转 LED：亮 / 灭
 *   K2 (PC13) -> 按一次翻转蜂鸣器：响 / 停
 *
 * 两路状态变量、引脚完全独立，互不影响。
 * ========================================================================== */

static uint8_t led_on   = 0;   /* K1 专用：灯亮/灭 */
static uint8_t beep_on  = 0;   /* K2 专用：蜂鸣器响/停 */

int main(void)
{
    LED_Init();
    Beep_Init();
    Key_Init();

    while (1)
    {
        /* K1：只管 LED，不碰蜂鸣器 */
        if (Key1_Pressed())
        {
            led_on = !led_on;
            if (led_on)
                LED_On();
            else
                LED_Off();
        }

        /* K2：只管蜂鸣器，不碰 LED */
        if (Key2_Pressed())
        {
            beep_on = !beep_on;
            if (beep_on)
                Beep_On();
            else
                Beep_Off();
        }
    }
}

/*********************************************END OF FILE**********************/
