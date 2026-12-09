/**
  ******************************************************************************
  * @file    main.c
  * @brief   RGB 灯七色循环，K1 可开启/关闭循环
  * @note    硬件：野火指南者，PB5 红、PB0 绿、PB1 蓝（共阳极，低电平点亮）
  *          K1：PA0，按一下停止（全灭），再按一下继续；松开电平上电自动识别
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_delay.h"

#define LED_STEP_MS     500U      /* 每个状态保持 500 ms */

static uint8_t g_run      = 1U;   /* 1：循环；0：停止（全灭） */
static uint8_t g_key_idle = 1U;   /* 上电时 PA0 的电平，即“松开”电平 */

/* 一个状态：1 = 亮，0 = 灭 */
typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
} LED_Step;

/* 红 → 绿 → 蓝 → 红绿 → 红蓝 → 蓝绿 → 红绿蓝（共 7 种） */
static const LED_Step s_steps[] =
{
    {1, 0, 0},   /* 红 */
    {0, 1, 0},   /* 绿 */
    {0, 0, 1},   /* 蓝 */
    {1, 1, 0},   /* 红绿 */
    {1, 0, 1},   /* 红蓝 */
    {0, 1, 1},   /* 蓝绿 */
    {1, 1, 1},   /* 三色全亮 = 白光 */
};

#define LED_STEP_NUM    (sizeof(s_steps) / sizeof(s_steps[0]))

/**
  * @brief  按状态点亮/熄灭三色灯
  */
static void LED_Show(const LED_Step *step)
{
    if (step->r) { LED_R_On(); } else { LED_R_Off(); }
    if (step->g) { LED_G_On(); } else { LED_G_Off(); }
    if (step->b) { LED_B_On(); } else { LED_B_Off(); }
}

/**
  * @brief  K1 初始化：PA0 上拉输入，并记录“松开”电平
  */
static void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    Delay(5);
    g_key_idle = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);   /* 松开时的电平 */
}

/**
  * @brief  读 K1 是否按下（与松开电平不同即为按下）
  */
static uint8_t KEY_IsPressed(void)
{
    uint8_t level = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);

    return (level != g_key_idle) ? 1U : 0U;
}

/**
  * @brief  带回抖的按键扫描：按一次只返回一次 1
  */
static uint8_t KEY_Scan(void)
{
    static uint8_t key_up = 1U;

    if (key_up && KEY_IsPressed())
    {
        Delay(20);                   /* 20 ms 消抖 */
        if (KEY_IsPressed())
        {
            key_up = 0U;             /* 等松手，避免连发 */
            return 1U;
        }
    }
    else if (!KEY_IsPressed())
    {
        key_up = 1U;
    }

    return 0U;
}

/**
  * @brief  等待 ms 毫秒，期间每 10 ms 查一次按键
  * @retval 1：按键切换了循环状态；0：正常等满
  */
static uint8_t Delay_WithKey(__IO uint32_t ms)
{
    while (ms >= 10U)
    {
        Delay(10U);
        ms -= 10U;

        if (KEY_Scan())
        {
            g_run = (uint8_t)(!g_run);
            return 1U;
        }
    }

    if (ms)
    {
        Delay(ms);
    }

    return 0U;
}

int main(void)
{
    uint8_t i;

    LED_GPIO_Config();               /* PB5/PB0/PB1 推挽输出，默认全灭 */
    KEY_GPIO_Config();               /* K1：PA0 输入 */

    while (1)
    {
        if (g_run)
        {
            for (i = 0; i < LED_STEP_NUM; i++)
            {
                LED_Show(&s_steps[i]);
                if (Delay_WithKey(LED_STEP_MS) && !g_run)
                {
                    break;           /* 按键关闭循环，跳出本轮 */
                }
            }
        }
        else
        {
            LED_All_Off();           /* 停止时保持全灭 */

            if (KEY_Scan())
            {
                g_run = 1U;          /* 再按一下继续 */
            }
            else
            {
                Delay(10U);
            }
        }
    }
}
