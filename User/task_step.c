/**
  ******************************************************************************
  * @file    task_step.c
  * @brief   计步任务：读取 MPU6050 加速度，晃一下板子步数 +1
  * @note    三轴合成加速度 |a| 超过阈值（约 1.28g）判定一次晃动，
  *          低于恢复阈值（约 1.03g）后才能再次触发，防止一次晃动多次计数
  ******************************************************************************
  */

#include "FreeRTOS.h"
#include "task.h"
#include "bsp_i2c.h"
#include "bsp_mpu6050.h"
#include "task_step.h"

#define STEP_HIGH_SQ          441000000UL   /* (21000)^2，约 1.28g */
#define STEP_LOW_SQ           289000000UL   /* (17000)^2，约 1.03g */
#define STEP_REFRACTORY_MS    300U

volatile uint32_t g_step_count = 0U;
volatile uint8_t  g_mpu_ok     = 0U;

void vStepTask(void *pvParameters)
{
    int16_t  ax, ay, az;
    uint32_t mag2;
    uint8_t  armed = 1U;
    TickType_t last_tick;

    (void)pvParameters;

    I2C_Soft_Init();
    vTaskDelay(pdMS_TO_TICKS(50));          /* 上电等待模块稳定 */

    g_mpu_ok = (MPU6050_Init() == 0U) ? 1U : 0U;

    last_tick = xTaskGetTickCount() - pdMS_TO_TICKS(STEP_REFRACTORY_MS);

    for (;;)
    {
        if (g_mpu_ok && (MPU6050_ReadAcc(&ax, &ay, &az) == 0U))
        {
            /* 三轴合成加速度平方（避免开方，用平方比较） */
            mag2 = (uint32_t)((int32_t)ax * ax)
                 + (uint32_t)((int32_t)ay * ay)
                 + (uint32_t)((int32_t)az * az);

            if (armed && (mag2 > STEP_HIGH_SQ))
            {
                if ((xTaskGetTickCount() - last_tick) >= pdMS_TO_TICKS(STEP_REFRACTORY_MS))
                {
                    g_step_count++;
                    last_tick = xTaskGetTickCount();
                }
                armed = 0U;
            }
            else if (mag2 < STEP_LOW_SQ)
            {
                armed = 1U;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
