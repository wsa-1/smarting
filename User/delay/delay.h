#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/* 毫秒级忙等待延时（72MHz，不使用中断/SysTick 中断） */
void Delay_Ms(uint32_t ms);

#endif /* __DELAY_H */
