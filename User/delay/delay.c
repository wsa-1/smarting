#include "delay.h"

/* 简易毫秒延时：72MHz 纯忙等，内部循环常数按实测调校 */
void Delay_Ms(uint32_t ms)
{
    uint32_t i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 8000; j++);
}
