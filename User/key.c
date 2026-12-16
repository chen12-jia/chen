/**
  ******************************************************************************
  * @file    key.c
  * @brief   K1(PA0)、K2(PC13) 按键驱动：上拉输入、上电识别松开电平、20 ms 消抖
  ******************************************************************************
  */

#include "key.h"

static uint8_t g_k1_idle = 1U;      /* K1 上电时的松开电平 */
static uint8_t g_k2_idle = 1U;      /* K2 上电时的松开电平 */
static uint8_t g_k1_up   = 1U;      /* 1：已松开，可再次触发 */
static uint8_t g_k2_up   = 1U;

static void Delay_ms(__IO uint32_t ms)
{
    __IO uint32_t nCount = ms * 6000U;   /* 空循环延时，不碰 SysTick，避免停掉 FreeRTOS 时基 */

    for (; nCount != 0; nCount--)
    {
    }
}

/**
  * @brief  K1(PA0)、K2(PC13) 初始化，并记录各自的松开电平
  */
void KEY_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    Delay_ms(5);
    g_k1_idle = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);
    g_k2_idle = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);
}

/**
  * @brief  扫描一个按键：按下并松开后只返回一次 1
  */
static uint8_t KEY_ScanOne(GPIO_TypeDef *port, uint16_t pin, uint8_t idle, uint8_t *up)
{
    uint8_t pressed = (GPIO_ReadInputDataBit(port, pin) != idle) ? 1U : 0U;

    if (*up && pressed)
    {
        Delay_ms(20);                                   /* 20 ms 消抖 */
        if ((GPIO_ReadInputDataBit(port, pin) != idle) ? 1U : 0U)
        {
            *up = 0U;
            return 1U;
        }
    }
    else if (!pressed)
    {
        *up = 1U;
    }

    return 0U;
}

/**
  * @brief  扫描两个按键，返回 KEY1 / KEY2 / KEY_NONE
  */
uint8_t KEY_Scan(void)
{
    if (KEY_ScanOne(GPIOA, GPIO_Pin_0, g_k1_idle, &g_k1_up))
    {
        return KEY1;
    }

    if (KEY_ScanOne(GPIOC, GPIO_Pin_13, g_k2_idle, &g_k2_up))
    {
        return KEY2;
    }

    return KEY_NONE;
}
