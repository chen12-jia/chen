/**
  ******************************************************************************
  * @file    main_k1k2.c
  * @brief   K1 控制 RGB 七色循环的启停，K2 控制蜂鸣器「短-短-长」提示音的启停
  * @note    硬件：野火指南者
  *            RGB 灯：PB5 红、PB0 绿、PB1 蓝（共阳极，低电平点亮）
  *            蜂鸣器：PA8（高电平响）
  *            K1：PA0        K2：PC13
  *          主循环 10 ms 一拍，两个任务用计数器推进，谁都不阻塞谁
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"

#define DELAY_LOOPS_PER_MS   6000U      /* 72 MHz、Keil -O0 下 1 ms 约 6000 次空循环 */

#define LED_STEP_MS          500U       /* 每个颜色 500 ms */

static uint8_t g_k1_idle = 1U;
static uint8_t g_k2_idle = 1U;

static uint8_t  g_led_run  = 0U;        /* 0：灯不循环；1：循环 */
static uint8_t  g_beep_run = 0U;        /* 0：不响；1：循环提示音 */

typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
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

#define LED_STEP_NUM    (sizeof(s_steps) / sizeof(s_steps[0]))

/* 蜂鸣器节奏：响 on_ms，再停 off_ms，然后进入下一段 */
typedef struct
{
    uint16_t on_ms;
    uint16_t off_ms;
} BeepStep;

static const BeepStep s_beep[] =
{
    {100, 150},   /* 第一声：短 */
    {100, 150},   /* 第二声：短 */
		{100, 1500},	/* 第三声：短，之后停 1.5s */
	  {300, 150},  /* 第四声：长 */
		{300, 150},  /* 第五声：长 */
    {300, 1500},  /* 第六声：长，之后停 1.5 s 再循环 */
};

#define BEEP_STEP_NUM   (sizeof(s_beep) / sizeof(s_beep[0]))

/**
  * @brief  毫秒延时（空循环，本文件私有）
  */
static void Delay_ms(__IO uint32_t ms)
{
    __IO uint32_t nCount = ms * DELAY_LOOPS_PER_MS;

    for (; nCount != 0; nCount--)
    {
    }
}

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
  * @brief  K1(PA0)、K2(PC13) 初始化，并记录各自的松开电平
  */
static void KEY_GPIO_Config(void)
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
static uint8_t KEY_Scan(GPIO_TypeDef *port, uint16_t pin, uint8_t idle, uint8_t *up)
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

int main(void)
{
    uint8_t  k1_up = 1U, k2_up = 1U;
    uint8_t  led_idx = 0U, beep_idx = 0U;
    uint8_t  beep_phase_on = 0U;            /* 1：正在响；0：间隔中 */
    uint16_t led_timer = 0U, beep_timer = 0U;

    LED_GPIO_Config();                      /* PB5/PB0/PB1 推挽输出 */
    BEEP_GPIO_Config();                     /* PA8 推挽输出 */
    KEY_GPIO_Config();                      /* K1=PA0，K2=PC13 */

    LED_All_Off();
    BEEP_Off();

    while (1)
    {
        /* ---- K1：七色循环开/关 ---- */
        if (KEY_Scan(GPIOA, GPIO_Pin_0, g_k1_idle, &k1_up))
        {
            g_led_run = (uint8_t)(!g_led_run);

            if (g_led_run)
            {
                led_idx   = 0U;
                led_timer = 0U;
                LED_Show(&s_steps[0]);       /* 立即点亮第一种颜色 */
            }
            else
            {
                LED_All_Off();               /* 关闭循环时全灭 */
            }
        }

        /* ---- K2：提示音开/关 ---- */
        if (KEY_Scan(GPIOC, GPIO_Pin_13, g_k2_idle, &k2_up))
        {
            g_beep_run = (uint8_t)(!g_beep_run);

            if (g_beep_run)
            {
                beep_idx       = 0U;
                beep_phase_on  = 1U;
                beep_timer     = s_beep[0].on_ms;
                BEEP_On();                   /* 立即响第一声 */
            }
            else
            {
                BEEP_Off();
            }
        }

        /* ---- LED 每 500 ms 换一种颜色 ---- */
        if (g_led_run)
        {
            led_timer += 10U;

            if (led_timer >= LED_STEP_MS)
            {
                led_timer = 0U;
                led_idx   = (uint8_t)((led_idx + 1U) % LED_STEP_NUM);
                LED_Show(&s_steps[led_idx]);
            }
        }

        /* ---- 蜂鸣器节奏推进 ---- */
        if (g_beep_run)
        {
            if (beep_timer > 10U)
            {
                beep_timer -= 10U;
            }
            else
            {
                beep_timer = 0U;

                if (beep_phase_on)
                {
                    BEEP_Off();                         /* 这一声结束，进入间隔 */
                    beep_timer    = s_beep[beep_idx].off_ms;
                    beep_phase_on = 0U;
                }
                else
                {
                    beep_idx      = (uint8_t)((beep_idx + 1U) % BEEP_STEP_NUM);
                    BEEP_On();                          /* 进入下一声 */
                    beep_timer    = s_beep[beep_idx].on_ms;
                    beep_phase_on = 1U;
                }
            }
        }

        Delay_ms(10);                   /* 主循环节拍 */
    }
}
