#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/*----------------------------------------------------------------------------
 * 空循环延时（反面教材，故意保留供教学对比）
 *   1 ms 对应的空循环次数随编译器、优化等级、主频而变，
 *   72 MHz、Keil -O0 下约 6000 次，换环境需重新标定。
 *--------------------------------------------------------------------------*/
#define DELAY_LOOPS_PER_MS   6000U

/* 节奏参数：单位毫秒，直接传给 Beep_once() 和 Delay() */
#define DELAY_SHORT          100U      /* 短鸣 */
#define DELAY_GAP            300U      /* 两声之间 */
#define DELAY_LONG           500U      /* 长鸣 */
#define DELAY_ROUND_END      1500U     /* 一轮结束停顿 */

void Delay(__IO uint32_t ms);

#endif /* __BSP_DELAY_H */
