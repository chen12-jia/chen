#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/* 空循环延时：1 ms 对应的循环次数，72 MHz、Keil -O0 下约 6000 次，换环境需重新标定 */
#define DELAY_LOOPS_PER_MS   6000U

void Delay(__IO uint32_t ms);

#endif /* __BSP_DELAY_H */
