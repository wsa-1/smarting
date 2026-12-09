#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/* 毫秒级忙等待延时（72MHz 主频，不占用定时器、不进入中断） */
void Delay_Ms(uint32_t ms);

#endif /* __DELAY_H */
