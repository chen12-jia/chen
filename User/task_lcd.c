/**
  ******************************************************************************
  * @file    task_lcd.c
  * @brief   触摸屏分页显示：
  *            第 1 页：温度、湿度、工作时长
  *            第 2 页：姓名、学号
  *            点 Next 跳到第 2 页，点 Return 回到第 1 页
  * @note    野火 3.2 寸 ILI9341 + XPT2046 电阻触摸，扫描方向 3（横屏 320x240）
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "stdio.h"
#include "string.h"
#include "app_common.h"
#include "lcd/bsp_ili9341_lcd.h"
#include "lcd/bsp_xpt2046_lcd.h"
#include "task_dht11.h"
#include "task_lcd.h"

/* 姓名、学号改成你自己的 */
#define STUDENT_NAME        "Chen Jiakai"
#define STUDENT_ID          "249051191043"

#define PAGE_ENV            0U      /* 温湿度页 */
#define PAGE_INFO           1U      /* 姓名学号页 */

#define FONT_CHAR_W         16U
#define FONT_CHAR_H         24U

/* 两个按钮的位置（横屏 320x240） */
#define NEXT_BTN_X          210U
#define NEXT_BTN_Y          180U
#define NEXT_BTN_W          100U
#define NEXT_BTN_H          48U

#define RETURN_BTN_X        180U
#define RETURN_BTN_Y        180U
#define RETURN_BTN_W        130U
#define RETURN_BTN_H        48U

static void LCD_DrawButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const char *label)
{
    uint16_t text_w = (uint16_t)(strlen(label) * FONT_CHAR_W);

    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(BLUE);
    ILI9341_DrawRectangle(x, y, w, h, 1);          /* 实心按钮 */
    LCD_SetTextColor(WHITE);
    ILI9341_DispString_EN((uint16_t)(x + (w - text_w) / 2U),
                          (uint16_t)(y + (h - FONT_CHAR_H) / 2U),
                          (char *)label);
}

/* 清一行再写文字（16x24 字体） */
static void LCD_ShowLine(uint16_t y, uint16_t color, const char *str)
{
    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(color);
    LCD_ClearLine(y);
    ILI9341_DispString_EN(8U, y, (char *)str);
}

/* 刷新温湿度页上的动态内容 */
static void LCD_UpdateEnv(void)
{
    char     buf[32];
    uint32_t sec, hh, mm, ss;

    sec = (uint32_t)(xTaskGetTickCount() / configTICK_RATE_HZ);
    hh  = sec / 3600U;
    mm  = (sec % 3600U) / 60U;
    ss  = sec % 60U;

    if (g_env_valid)
    {
        sprintf(buf, "Temp: %s%u.%u C",
                g_env_data.temp_neg ? "-" : "",
                (unsigned)g_env_data.temp_int, (unsigned)g_env_data.temp_dec);
        LCD_ShowLine(50U, GREEN, buf);

        sprintf(buf, "Humi: %u.%u %%RH",
                (unsigned)g_env_data.humi_int, (unsigned)g_env_data.humi_dec);
        LCD_ShowLine(84U, CYAN, buf);
    }
    else
    {
        LCD_ShowLine(50U, GREEN, "Temp: --.- C");
        LCD_ShowLine(84U, CYAN,  "Humi: --.- %RH");
    }

    sprintf(buf, "Time: %02u:%02u:%02u",
            (unsigned)hh, (unsigned)mm, (unsigned)ss);
    LCD_ShowLine(118U, YELLOW, buf);

    /* 传感器状态，小字号 */
    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(g_env_valid ? WHITE : RED);
    LCD_ClearLine(152U);
    ILI9341_DispString_EN(8U, 152U, g_env_valid ? "Sensor: OK" : "Sensor: ERROR");
}

static void LCD_DrawPage(uint8_t page)
{
    LCD_SetColors(WHITE, BLACK);
    LCD_SetFont(&Font16x24);
    ILI9341_Clear(0, 0, LCD_X_LENGTH, LCD_Y_LENGTH);

    if (page == PAGE_ENV)
    {
        LCD_SetTextColor(CYAN);
        ILI9341_DispString_EN(8U, 6U, "DHT11 Monitor");

        LCD_UpdateEnv();                       /* 立即显示当前温湿度 */
        LCD_DrawButton(NEXT_BTN_X, NEXT_BTN_Y, NEXT_BTN_W, NEXT_BTN_H, "Next");
    }
    else
    {
        LCD_SetTextColor(CYAN);
        ILI9341_DispString_EN(8U, 6U, "Student Info");

        LCD_SetTextColor(WHITE);
        ILI9341_DispString_EN(8U, 60U,  "Name: " STUDENT_NAME);
        ILI9341_DispString_EN(8U, 104U, "ID: " STUDENT_ID);

        LCD_DrawButton(RETURN_BTN_X, RETURN_BTN_Y,
                       RETURN_BTN_W, RETURN_BTN_H, "Return");
    }
}

void vLcdTask(void *pvParameters)
{
    uint8_t  page = PAGE_ENV;
    uint8_t  touched = 0U;
    TickType_t last_update;
    strType_XPT2046_Coordinate point;

    (void)pvParameters;

    ILI9341_Init();                         /* FSMC + LCD 初始化 */
    ILI9341_GramScan(3);                    /* 横屏：X=320, Y=240 */
    LCD_SetColors(WHITE, BLACK);
    LCD_SetFont(&Font16x24);

    XPT2046_Init();                         /* 触摸屏初始化 */
    /* 首次运行会进入四点校准界面（十字），校准后可存储到 SPI FLASH，之后直接读取 */
    /* 暂不进入校准界面（无触摸时会卡住），直接使用驱动里的默认触摸参数 */
    /* 触摸硬件修好后，若要精确校准，可去掉下一行的注释 */
    /* Calibrate_or_Get_TouchParaWithFlash(3, 0); */

    LCD_DrawPage(page);
    last_update = xTaskGetTickCount();

    for (;;)
    {
        /* 温湿度页每秒刷新一次 */
        if (page == PAGE_ENV &&
            (xTaskGetTickCount() - last_update) >= configTICK_RATE_HZ)
        {
            last_update += configTICK_RATE_HZ;
            LCD_UpdateEnv();
        }

        /* 触摸检测（按下一次只处理一次） */
        if (XPT2046_TouchDetect() == TOUCH_PRESSED)
        {
            if (!touched)
            {
                touched = 1U;

                if (XPT2046_Get_TouchedPoint(&point, strXPT2046_TouchPara))
                {
                    if (page == PAGE_ENV &&
                        point.x >= 190 && point.y >= 165)
                    {
                        page = PAGE_INFO;
                        LCD_DrawPage(page);
                    }
                    else if (page == PAGE_INFO &&
                             point.x >= 160 && point.y >= 165)
                    {
                        page = PAGE_ENV;
                        LCD_DrawPage(page);
                        last_update = xTaskGetTickCount();
                    }
                }
            }
        }
        else
        {
            touched = 0U;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
