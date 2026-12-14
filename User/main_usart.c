/**
  ******************************************************************************
  * @file    main_usart.c
  * @brief   USART1 中断回显（无按键功能）
  * @note    野火指南者 STM32F103VET6
  *            USART1：PA9 TX、PA10 RX，经 CH340 到 USB 串口
  *            115200 8-N-1，收到一个字符就原样回显
  ******************************************************************************
  */

#include "stm32f10x.h"

static void Delay_ms(uint32_t ms)
{
    SysTick->CTRL = 0;
    SysTick->LOAD = (SystemCoreClock / 1000U) - 1U;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while (ms--)
    {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
        {
        }
    }

    SysTick->CTRL = 0;
}

static void USART1_SendChar(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(USART1, (uint16_t)ch);
}

static void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendChar(*str++);
    }
}

/**
  * @brief  USART1 初始化：PA9 TX / PA10 RX，115200 8-N-1，开 RXNE 中断
  */
static void USART1_Config(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    /* PA9：USART1_TX，复用推挽 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10：USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = 115200;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  USART1 中断：收到什么回显什么
  */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART1);   /* 读 DR 自动清 RXNE */

        if (ch == '\r' || ch == '\n')
        {
            USART1_SendString("\r\n");
        }
        else
        {
            USART1_SendChar((char)ch);
        }
    }
}

int main(void)
{
    USART1_Config();
    Delay_ms(300);                       /* 等 USB 串口稳定 */

    USART1_SendString("\r\nTask06 USART1 RXNE interrupt echo\r\n");
    USART1_SendString("Baud 115200 8-N-1, type a char, MCU echoes it back.\r\n");

    while (1)
    {
        /* 回显在 USART1_IRQHandler 里完成，这里不用做事 */
    }
}
