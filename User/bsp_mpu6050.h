#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

#include "stm32f10x.h"

/* MPU6050 7 位地址：AD0 接地为 0x68 */
#define MPU6050_ADDR        0x68U

/* 初始化：返回 0 成功，非 0 失败 */
uint8_t MPU6050_Init(void);

/* 读取 WHO_AM_I，正常返回 0x68 */
uint8_t MPU6050_ReadID(void);

/* 读三轴加速度原始值（±2g 量程，16384≈1g）；返回 0 成功 */
uint8_t MPU6050_ReadAcc(int16_t *ax, int16_t *ay, int16_t *az);

#endif /* __BSP_MPU6050_H */
