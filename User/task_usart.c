/**
  ******************************************************************************
  * @file    task_usart.c
  * @brief   串口任务：初始化 USART1，接收 '1'/'0'/'2' 命令并转发到队列
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "app_common.h"
#include "bsp_usart.h"
#include "task_usart.h"

void vUsartTask(void *pvParameters)
{
    uint8_t cmd;
    uint8_t ch;

    (void)pvParameters;

    USART1_Config();

    xSemaphoreTake(g_usart_mutex, portMAX_DELAY);
    USART1_SendString("\r\nFreeRTOS demo ready\r\n");
    USART1_SendString("K1: LED on/off, K2: BEEP on/off\r\n");
    USART1_SendString("USART: '1' LED ON, '0' LED OFF, '2' BEEP ON/OFF\r\n");
    xSemaphoreGive(g_usart_mutex);

    for (;;)
    {
        ch = USART1_GetLastCmd();

        if (ch == '1')
        {
            cmd = CMD_LED_ON;
            xQueueSend(g_led_queue, &cmd, 0);
        }
        else if (ch == '0')
        {
            cmd = CMD_LED_OFF;
            xQueueSend(g_led_queue, &cmd, 0);
        }
        else if (ch == '2')
        {
            cmd = CMD_BEEP_TOGGLE;
            xQueueSend(g_beep_queue, &cmd, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
