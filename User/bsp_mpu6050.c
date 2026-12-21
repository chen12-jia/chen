/**
  ******************************************************************************
  * @file    bsp_mpu6050.c
  * @brief   MPU6050 驱动：软件 I2C，加速度 ±2g，采样 100Hz
  ******************************************************************************
  */

#include "bsp_mpu6050.h"
#include "bsp_i2c.h"

static uint8_t MPU_Write(uint8_t reg, uint8_t data)
{
    return I2C_WriteReg(MPU6050_ADDR, reg, data);
}

static uint8_t MPU_Read(uint8_t reg, uint8_t *buf, uint8_t len)
{
    return I2C_ReadRegs(MPU6050_ADDR, reg, buf, len);
}

uint8_t MPU6050_ReadID(void)
{
    uint8_t id = 0U;

    if (MPU_Read(0x75U, &id, 1U) != 0U)
    {
        return 0U;
    }
    return id;
}

uint8_t MPU6050_Init(void)
{
    uint8_t  id;
    volatile uint32_t i;

    for (i = 0U; i < 200000U; i++)      /* 上电稳定延时 */
    {
    }

    if (MPU6050_ReadID() != 0x68U)
    {
        return 6U;
    }

    if (MPU_Write(0x6BU, 0x00U))        /* 退出睡眠 */
    {
        return 1U;
    }
    if (MPU_Write(0x19U, 0x09U))        /* 采样率 100Hz */
    {
        return 2U;
    }
    if (MPU_Write(0x1AU, 0x03U))        /* DLPF 44Hz */
    {
        return 3U;
    }
    if (MPU_Write(0x1BU, 0x00U))        /* 陀螺仪 ±250°/s */
    {
        return 4U;
    }
    if (MPU_Write(0x1CU, 0x00U))        /* 加速度 ±2g */
    {
        return 5U;
    }

    id = MPU6050_ReadID();
    return (id == 0x68U) ? 0U : 6U;
}

uint8_t MPU6050_ReadAcc(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];

    if (MPU_Read(0x3BU, buf, 6U) != 0U)
    {
        return 1U;
    }

    *ax = (int16_t)((buf[0] << 8) | buf[1]);
    *ay = (int16_t)((buf[2] << 8) | buf[3]);
    *az = (int16_t)((buf[4] << 8) | buf[5]);
    return 0U;
}
