/**
  ******************************************************************************
  * @file    task_beep.c
  * @brief   蜂鸣器任务：按节奏表循环，队列命令控制开/关
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "app_common.h"
#include "bsp_beep.h"
#include "bsp_usart.h"
#include "task_beep.h"

typedef struct
{
    uint16_t on_ms;
    uint16_t off_ms;
} BeepStep;

static const BeepStep s_beep[] =
{
    {100, 150},   /* 短 */
    {100, 150},   /* 短 */
    {300, 1500},  /* 长，之后停 1.5 s */
};

#define BEEP_STEP_NUM   (sizeof(s_beep) / sizeof(s_beep[0]))

static void Beep_Report(const char *msg)
{
    xSemaphoreTake(g_usart_mutex, portMAX_DELAY);
    USART1_SendString(msg);
    xSemaphoreGive(g_usart_mutex);
}

void vBeepTask(void *pvParameters)
{
    uint8_t  run = 0U;
    uint8_t  idx = 0U;
    uint8_t  phase_on = 0U;
    uint8_t  cmd;
    TickType_t next;

    (void)pvParameters;

    BEEP_GPIO_Config();
    BEEP_Off();
    next = xTaskGetTickCount();

    for (;;)
    {
        if (xQueueReceive(g_beep_queue, &cmd, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            if (cmd == CMD_BEEP_TOGGLE)
            {
                run = (uint8_t)(!run);
            }
            else if (cmd == CMD_BEEP_ON)
            {
                run = 1U;
            }
            else if (cmd == CMD_BEEP_OFF)
            {
                run = 0U;
            }

            if (run)
            {
                idx      = 0U;
                phase_on = 1U;
                next     = xTaskGetTickCount() + pdMS_TO_TICKS(s_beep[0].on_ms);
                BEEP_On();
                Beep_Report("BEEP: ON\r\n");
            }
            else
            {
                BEEP_Off();
                Beep_Report("BEEP: OFF\r\n");
            }
        }

        if (run && ((int32_t)(xTaskGetTickCount() - next) >= 0))
        {
            if (phase_on)
            {
                BEEP_Off();
                phase_on = 0U;
                next = xTaskGetTickCount() + pdMS_TO_TICKS(s_beep[idx].off_ms);
            }
            else
            {
                idx = (uint8_t)((idx + 1U) % BEEP_STEP_NUM);
                BEEP_On();
                phase_on = 1U;
                next = xTaskGetTickCount() + pdMS_TO_TICKS(s_beep[idx].on_ms);
            }
        }
    }
}
