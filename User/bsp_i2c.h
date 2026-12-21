#ifndef __BSP_I2C_H
#define __BSP_I2C_H

#include "stm32f10x.h"

/* 软件 I2C：SCL=PB6，SDA=PB7（野火 MPU6050 接口，模块自带上拉） */
void I2C_Soft_Init(void);

/* 写一个寄存器，dev 为 7 位地址；返回 0 成功 */
uint8_t I2C_WriteReg(uint8_t dev, uint8_t reg, uint8_t data);

/* 连续读 len 个寄存器；返回 0 成功 */
uint8_t I2C_ReadRegs(uint8_t dev, uint8_t reg, uint8_t *buf, uint8_t len);

#endif /* __BSP_I2C_H */
