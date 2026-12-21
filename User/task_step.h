#ifndef __TASK_STEP_H
#define __TASK_STEP_H

#include "stm32f10x.h"

extern volatile uint32_t g_step_count;
extern volatile uint8_t  g_mpu_ok;

void vStepTask(void *pvParameters);

#endif /* __TASK_STEP_H */
