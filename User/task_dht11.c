/**
  ******************************************************************************
  * @file    task_dht11.c
  * @brief   DHT11 任务：每 2 s 读一次温湿度，串口输出并更新 LCD 用全局数据
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "stdio.h"
#include "app_common.h"
#include "bsp_dht11.h"
#include "bsp_usart.h"
#include "task_dht11.h"

/* LCD 任务读取这两个变量 */
volatile DHT11_Data g_env_data;
volatile uint8_t  g_env_valid = 0U;

void vDht11Task(void *pvParameters)
{
    DHT11_Data data;
    uint8_t    ret;
    char       buf[64];

    (void)pvParameters;

    DHT11_Init();
    vTaskDelay(pdMS_TO_TICKS(2000));         /* 传感器上电稳定 */

    for (;;)
    {
        ret = DHT11_Read(&data);

        if (ret == 0U)
        {
            g_env_data  = data;              /* 更新给 LCD 任务 */
            g_env_valid = 1U;

            sprintf(buf, "DHT11: Temp = %s%u.%u C, Humi = %u.%u %%RH\r\n",
                    data.temp_neg ? "-" : "",
                    data.temp_int, data.temp_dec,
                    data.humi_int, data.humi_dec);
        }
        else if (ret == 1U)
        {
            g_env_valid = 0U;
            sprintf(buf, "DHT11: no response\r\n");
        }
        else
        {
            g_env_valid = 0U;
            sprintf(buf, "DHT11: checksum error\r\n");
        }

        xSemaphoreTake(g_usart_mutex, portMAX_DELAY);
        USART1_SendString(buf);
        xSemaphoreGive(g_usart_mutex);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
