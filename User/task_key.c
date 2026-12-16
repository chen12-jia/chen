/**
  ******************************************************************************
  * @file    task_key.c
  * @brief   按键任务：扫描 K1/K2，把命令投递到对应队列
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "app_common.h"
#include "key.h"
#include "task_key.h"

void vKeyTask(void *pvParameters)
{
    uint8_t key;
    uint8_t cmd;

    (void)pvParameters;

    KEY_Config();

    for (;;)
    {
        key = KEY_Scan();

        if (key == KEY1)
        {
            cmd = CMD_LED_TOGGLE;
            xQueueSend(g_led_queue, &cmd, 0);
        }
        else if (key == KEY2)
        {
            cmd = CMD_BEEP_TOGGLE;
            xQueueSend(g_beep_queue, &cmd, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
