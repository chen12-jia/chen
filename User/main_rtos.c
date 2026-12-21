/**
  ******************************************************************************
  * @file    main_rtos.c
  * @brief   FreeRTOS 主程序：创建队列/互斥量并启动 6 个任务
  *          任务：LED、蜂鸣器、按键、串口、DHT11、LCD
  * @note    野火指南者 STM32F103VET6
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "app_common.h"
#include "task_led.h"
#include "task_beep.h"
#include "task_key.h"
#include "task_usart.h"
#include "task_dht11.h"
#include "task_step.h"
#include "task_lcd.h"

QueueHandle_t     g_led_queue;
QueueHandle_t     g_beep_queue;
SemaphoreHandle_t g_usart_mutex;

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    g_led_queue   = xQueueCreate(4, sizeof(uint8_t));
    g_beep_queue  = xQueueCreate(4, sizeof(uint8_t));
    g_usart_mutex = xSemaphoreCreateMutex();

    if (g_led_queue == NULL || g_beep_queue == NULL || g_usart_mutex == NULL)
    {
        while (1)
        {
        }
    }

    xTaskCreate(vLedTask,   "LED",   256, NULL, 2, NULL);
    xTaskCreate(vBeepTask,  "BEEP",  256, NULL, 2, NULL);
    xTaskCreate(vKeyTask,   "KEY",   256, NULL, 3, NULL);
    xTaskCreate(vUsartTask, "USART", 256, NULL, 3, NULL);
    xTaskCreate(vDht11Task, "DHT11", 256, NULL, 1, NULL);
    xTaskCreate(vStepTask,  "STEP",  256, NULL, 1, NULL);
    xTaskCreate(vLcdTask,   "LCD",   384, NULL, 1, NULL);

    vTaskStartScheduler();          /* 启动调度器，正常情况下不会返回 */

    while (1)
    {
    }
}
