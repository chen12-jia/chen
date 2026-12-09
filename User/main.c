/**
  ******************************************************************************
  * @file    main.c
  * @brief   任务 2：K1 控制蜂鸣器「短-短-短-长-长-长」循环
  * @note    上电即开始循环；按一下 K1 暂停，再按一下继续。
  *          BEEP_MODE = 0 有源（直流），= 1 无源（2.7 kHz 方波）
  *          KEY_PRESS_LEVEL = 0 低电平有效（上拉），= 1 高电平有效（下拉）
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_beep.h"
#include "bsp_delay.h"

#define BEEP_MODE           0        /* 0：有源（直流）  1：无源（方波） */
#define BEEP_TONE_HZ        2700U    /* 方波频率，2~4 kHz 都可以 */

#define KEY_PRESS_LEVEL     0        /* 按下时的电平：0 低有效  1 高有效 */

static uint8_t g_run = 1U;           /* 1：循环响；0：暂停（上电默认响） */

#if (BEEP_MODE == 1)
/**
  * @brief  微秒级延时（SysTick 单次计时，用于产生方波）
  */
static void Delay_us(uint32_t us)
{
    SysTick->CTRL = 0;
    SysTick->LOAD = (SystemCoreClock / 1000000U) * us - 1U;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
    {
    }

    SysTick->CTRL = 0;
}

/**
  * @brief  无源蜂鸣器：输出 ms 毫秒的方波
  */
static void BEEP_Tone(uint32_t ms)
{
    uint32_t half   = 500000U / BEEP_TONE_HZ;         /* 半周期 us，2.7 kHz -> 185 us */
    uint32_t cycles = (ms * BEEP_TONE_HZ) / 1000U;    /* 总周期数 */

    while (cycles--)
    {
        BEEP_On();
        Delay_us(half);
        BEEP_Off();
        Delay_us(half);
    }
}
#endif /* BEEP_MODE == 1 */

/**
  * @brief  响一声，时长 ms 毫秒
  */
static void Beep_once(uint32_t ms)
{
#if (BEEP_MODE == 0)
    BEEP_On();
    Delay(ms);
    BEEP_Off();
#else
    BEEP_Tone(ms);
#endif
}

/**
  * @brief  K1 初始化：PA0
  */
static void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
#if (KEY_PRESS_LEVEL == 0)
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;    /* 上拉输入，按下为低 */
#else
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;    /* 下拉输入，按下为高 */
#endif
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/**
  * @brief  读 K1 当前是否按下
  */
static uint8_t KEY_IsPressed(void)
{
    uint8_t level = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);

    return (level == (uint8_t)KEY_PRESS_LEVEL) ? 1U : 0U;
}

/**
  * @brief  带回抖的按键扫描：按一次只返回一次 1
  */
static uint8_t KEY_Scan(void)
{
    static uint8_t key_up = 1U;      /* 1：松开状态 */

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
  * @retval 1：按键切换了循环状态，提前返回；0：正常等满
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
            if (!g_run)
            {
                BEEP_Off();          /* 暂停时立即静音 */
            }
            return 1U;
        }
    }

    if (ms)
    {
        Delay(ms);
    }

    return 0U;
}

/**
  * @brief  播一轮「短 短 长」，期间响应按键
  * @retval 1：被按键中断；0：完整播完一轮
  */
static uint8_t Beep_three_Check(void)
{
    Beep_once(DELAY_SHORT);                      /* 第一声：短 */
    if (Delay_WithKey(DELAY_GAP)) return 1U;

    Beep_once(DELAY_SHORT);                      /* 第二声：短 */
    if (Delay_WithKey(DELAY_GAP)) return 1U;
	
    Beep_once(DELAY_SHORT);                      /* 第三声：短 */
    if (Delay_WithKey(DELAY_ROUND_END)) return 1U;
	
    Beep_once(DELAY_LONG);                       /* 第四声：长 */
    if (Delay_WithKey(DELAY_LONG)) return 1U;

	  Beep_once(DELAY_LONG);                       /* 第五声：长 */
    if (Delay_WithKey(DELAY_LONG)) return 1U;
	
  	Beep_once(DELAY_LONG);                       /* 第六声：长 */
    if (Delay_WithKey(DELAY_ROUND_END)) return 1U;
	
    return 0U;
}

int main(void)
{
    BEEP_GPIO_Config();              /* PA8 推挽输出，上电默认静音 */
    KEY_GPIO_Config();               /* K1：PA0 输入 */

    while (1)
    {
        if (g_run)
        {
            Beep_three_Check();      /* 循环播放，按键随时可打断 */
        }
        else
        {
            if (KEY_Scan())          /* 暂停中按 K1 恢复 */
            {
                g_run = 1U;
            }
            else
            {
                Delay(10U);
            }
        }
    }
}
