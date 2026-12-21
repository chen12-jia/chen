#ifndef __TASK_DHT11_H
#define __TASK_DHT11_H

#include "bsp_dht11.h"

void vDht11Task(void *pvParameters);

/* 供 LCD 任务显示的温湿度数据 */
extern volatile DHT11_Data g_env_data;
extern volatile uint8_t  g_env_valid;

#endif
