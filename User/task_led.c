/**
  ******************************************************************************
  * @file    task_led.c
  * @brief   LED 任务：七色循环，由队列命令控制开/关
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "app_common.h"
#include "bsp_led.h"
#include "bsp_usart.h"
#include "task_led.h"

typedef struct
{
    uint8_t r, g, b;
} LED_Step;

static const LED_Step s_steps[] =
{
    {1, 0, 0},   /* 红 */
    {0, 1, 0},   /* 绿 */
    {0, 0, 1},   /* 蓝 */
    {1, 1, 0},   /* 红绿 */
    {1, 0, 1},   /* 红蓝 */
    {0, 1, 1},   /* 蓝绿 */
    {1, 1, 1},   /* 红绿蓝 = 白光 */
};

#define LED_STEP_NUM   (sizeof(s_steps) / sizeof(s_steps[0]))
#define LED_STEP_MS    500U

static void LED_Show(const LED_Step *step)
{
    if (step->r) { LED_R_On(); } else { LED_R_Off(); }
    if (step->g) { LED_G_On(); } else { LED_G_Off(); }
    if (step->b) { LED_B_On(); } else { LED_B_Off(); }
}

static void LED_Report(const char *msg)
{
    xSemaphoreTake(g_usart_mutex, portMAX_DELAY);
    USART1_SendString(msg);
    xSemaphoreGive(g_usart_mutex);
}

void vLedTask(void *pvParameters)
{
    uint8_t  run = 0U;
    uint8_t  idx = 0U;
    uint8_t  cmd;
    TickType_t next;

    (void)pvParameters;

    LED_GPIO_Config();
    LED_All_Off();
    next = xTaskGetTickCount();

    for (;;)
    {
        if (xQueueReceive(g_led_queue, &cmd, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            if (cmd == CMD_LED_TOGGLE)
            {
                run = (uint8_t)(!run);
            }
            else if (cmd == CMD_LED_ON)
            {
                run = 1U;
            }
            else if (cmd == CMD_LED_OFF)
            {
                run = 0U;
            }

            if (run)
            {
                idx  = 0U;
                next = xTaskGetTickCount() + pdMS_TO_TICKS(LED_STEP_MS);
                LED_Show(&s_steps[0]);
                LED_Report("LED: ON\r\n");
            }
            else
            {
                LED_All_Off();
                LED_Report("LED: OFF\r\n");
            }
        }

        if (run && ((int32_t)(xTaskGetTickCount() - next) >= 0))
        {
            next += pdMS_TO_TICKS(LED_STEP_MS);
            idx = (uint8_t)((idx + 1U) % LED_STEP_NUM);
            LED_Show(&s_steps[idx]);
        }
    }
}
