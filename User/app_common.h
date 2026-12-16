#ifndef __APP_COMMON_H
#define __APP_COMMON_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* 队列：由 main_rtos.c 创建 */
extern QueueHandle_t     g_led_queue;
extern QueueHandle_t     g_beep_queue;
extern SemaphoreHandle_t g_usart_mutex;

/* 发给 LED 任务的命令 */
#define CMD_LED_ON          1U
#define CMD_LED_OFF         2U
#define CMD_LED_TOGGLE      3U

/* 发给 BEEP 任务的命令 */
#define CMD_BEEP_ON         1U
#define CMD_BEEP_OFF        2U
#define CMD_BEEP_TOGGLE     3U

#endif /* __APP_COMMON_H */
