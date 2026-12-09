#include "stm32f10x.h"
#include "beep.h"

/**
  * @brief  主函数：循环输出“两短一长”蜂鸣提示
  * @param  无
  * @retval 无
  */
int main(void)
{
	Beep_Init();                    /* 初始化蜂鸣器控制脚 PA8 */

	while (1)
	{
		Beep_TwoShortOneLong();     /* 短 - 短 - 长 */
		Beep_DelayMs(1200);         /* 一组结束后的额外停顿，可删 */
	}
}

/*********************************************END OF FILE**********************/
