#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

#define KEY_NONE     0U
#define KEY1         1U
#define KEY2         2U

/* K1 -> PA0，K2 -> PC13，上拉输入，上电自动识别松开电平 */
void KEY_Config(void);

/* 扫描一次：有按键按下返回 KEY1/KEY2，否则 KEY_NONE；按住只触发一次 */
uint8_t KEY_Scan(void);

#endif /* __KEY_H */
