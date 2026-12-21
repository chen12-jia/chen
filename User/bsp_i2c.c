/**
  ******************************************************************************
  * @file    bsp_i2c.c
  * @brief   软件模拟 I2C：SCL=PB6、SDA=PB7
  ******************************************************************************
  */

#include "bsp_i2c.h"

#define I2C_SCL_H()      GPIO_SetBits(GPIOB, GPIO_Pin_6)
#define I2C_SCL_L()      GPIO_ResetBits(GPIOB, GPIO_Pin_6)
#define I2C_SDA_H()      GPIO_SetBits(GPIOB, GPIO_Pin_7)
#define I2C_SDA_L()      GPIO_ResetBits(GPIOB, GPIO_Pin_7)
#define I2C_SDA_READ()   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7)

static void I2C_Delay(void)
{
    volatile uint16_t i = 40U;

    while (i--)
    {
    }
}

void I2C_Soft_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_OD;      /* 开漏，靠模块上拉拉高 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    I2C_SCL_H();
    I2C_SDA_H();
}

static void I2C_Start(void)
{
    I2C_SDA_H();
    I2C_SCL_H();
    I2C_Delay();
    I2C_SDA_L();
    I2C_Delay();
    I2C_SCL_L();
    I2C_Delay();
}

static void I2C_Stop(void)
{
    I2C_SDA_L();
    I2C_Delay();
    I2C_SCL_H();
    I2C_Delay();
    I2C_SDA_H();
    I2C_Delay();
}

/* 写一字节，返回 0 表示收到 ACK */
static uint8_t I2C_WriteByte(uint8_t data)
{
    uint8_t i, ack;

    for (i = 0U; i < 8U; i++)
    {
        if (data & 0x80U)
        {
            I2C_SDA_H();
        }
        else
        {
            I2C_SDA_L();
        }
        data <<= 1;
        I2C_SCL_H();
        I2C_Delay();
        I2C_SCL_L();
        I2C_Delay();
    }

    I2C_SDA_H();                      /* 释放 SDA，准备读 ACK */
    I2C_Delay();
    I2C_SCL_H();
    I2C_Delay();
    ack = I2C_SDA_READ();
    I2C_SCL_L();
    I2C_Delay();

    return ack;
}

/* 读一字节，ack=1 发 ACK（还有后续字节），ack=0 发 NACK */
static uint8_t I2C_ReadByte(uint8_t ack)
{
    uint8_t i, data = 0U;

    I2C_SDA_H();
    for (i = 0U; i < 8U; i++)
    {
        I2C_SCL_H();
        I2C_Delay();
        data <<= 1;
        if (I2C_SDA_READ() != 0U)
        {
            data |= 1U;
        }
        I2C_SCL_L();
        I2C_Delay();
    }

    if (ack)
    {
        I2C_SDA_L();
    }
    else
    {
        I2C_SDA_H();
    }
    I2C_Delay();
    I2C_SCL_H();
    I2C_Delay();
    I2C_SCL_L();
    I2C_Delay();
    I2C_SDA_H();

    return data;
}

uint8_t I2C_WriteReg(uint8_t dev, uint8_t reg, uint8_t data)
{
    I2C_Start();
    if (I2C_WriteByte((uint8_t)(dev << 1)))           { I2C_Stop(); return 1U; }
    if (I2C_WriteByte(reg))                            { I2C_Stop(); return 2U; }
    if (I2C_WriteByte(data))                           { I2C_Stop(); return 3U; }
    I2C_Stop();
    return 0U;
}

uint8_t I2C_ReadRegs(uint8_t dev, uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    I2C_Start();
    if (I2C_WriteByte((uint8_t)(dev << 1)))           { I2C_Stop(); return 1U; }
    if (I2C_WriteByte(reg))                            { I2C_Stop(); return 2U; }

    I2C_Start();
    if (I2C_WriteByte((uint8_t)((dev << 1) | 1U)))     { I2C_Stop(); return 3U; }

    for (i = 0U; i < len; i++)
    {
        buf[i] = I2C_ReadByte((uint8_t)((i + 1U) < len));
    }
    I2C_Stop();
    return 0U;
}
