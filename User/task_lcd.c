/**
  ******************************************************************************
  * @file    task_lcd.c
  * @brief   LCD 任务（分屏）：上半屏 温度/湿度/工作时长，下半屏 姓名/学号
  * @note    野火 3.2 寸 ILI9341 液晶（FSMC），扫描方向 6（竖屏 240x320）
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "stdio.h"
#include "app_common.h"
#include "lcd/bsp_ili9341_lcd.h"
#include "task_dht11.h"
#include "task_lcd.h"

/* 屏幕下半部分显示的学生信息，改成你自己的即可 */
#define STUDENT_NAME        "Chen Jiakai"
#define STUDENT_ID          "249051191043"

#define LCD_X_POS           8U

/* 上半屏：温湿度、工作时长 */
#define LCD_TITLE_Y         8U
#define LCD_TEMP_Y          48U
#define LCD_HUMI_Y          80U
#define LCD_TIME_Y          112U
#define LCD_LINE_Y          152U      /* 分隔线 */

/* 下半屏：姓名、学号 */
#define LCD_NAME_LABEL_Y    160U
#define LCD_NAME_Y          180U
#define LCD_ID_LABEL_Y      216U
#define LCD_ID_Y            236U

/* 最底部状态行 */
#define LCD_STAT_Y          280U

static void LCD_ShowLine(uint16_t y, uint16_t color, const char *str)
{
    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(color);
    LCD_ClearLine(y);
    ILI9341_DispString_EN(LCD_X_POS, y, (char *)str);
}

void vLcdTask(void *pvParameters)
{
    char     buf[32];
    uint32_t sec, hh, mm, ss;

    (void)pvParameters;

    ILI9341_Init();                         /* FSMC + 液晶初始化，点亮背光 */
    ILI9341_GramScan(6);                    /* 竖屏：X=240, Y=320 */
    LCD_SetColors(WHITE, BLACK);
    LCD_SetFont(&Font16x24);
    ILI9341_Clear(0, 0, LCD_X_LENGTH, LCD_Y_LENGTH);

    /* ---- 上半屏标题 ---- */
    LCD_SetTextColor(CYAN);
    ILI9341_DispString_EN(LCD_X_POS, LCD_TITLE_Y, "DHT11 Monitor");

    /* ---- 分隔线（分屏） ---- */
    LCD_SetTextColor(GREY);
    ILI9341_DrawLine(8, LCD_LINE_Y, 232, LCD_LINE_Y);

    /* ---- 下半屏：姓名、学号（静态，只画一次） ---- */
    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(WHITE);
    ILI9341_DispString_EN(LCD_X_POS, LCD_NAME_LABEL_Y, "Name:");
    ILI9341_DispString_EN(LCD_X_POS, LCD_ID_LABEL_Y,   "ID:");

    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(WHITE);
    ILI9341_DispString_EN(LCD_X_POS, LCD_NAME_Y, STUDENT_NAME);
    ILI9341_DispString_EN(LCD_X_POS, LCD_ID_Y,   STUDENT_ID);

    for (;;)
    {
        sec = (uint32_t)(xTaskGetTickCount() / configTICK_RATE_HZ);
        hh  = sec / 3600U;
        mm  = (sec % 3600U) / 60U;
        ss  = sec % 60U;

        /* ---- 上半屏：每 1 s 刷新 ---- */
        if (g_env_valid)
        {
            sprintf(buf, "Temp: %s%u.%u C ",
                    g_env_data.temp_neg ? "-" : "",
                    (unsigned)g_env_data.temp_int, (unsigned)g_env_data.temp_dec);
            LCD_ShowLine(LCD_TEMP_Y, GREEN, buf);

            sprintf(buf, "Humi: %u.%u %%RH ",
                    (unsigned)g_env_data.humi_int, (unsigned)g_env_data.humi_dec);
            LCD_ShowLine(LCD_HUMI_Y, CYAN, buf);
        }
        else
        {
            LCD_ShowLine(LCD_TEMP_Y, GREEN, "Temp: --.- C ");
            LCD_ShowLine(LCD_HUMI_Y, CYAN, "Humi: --.- %RH ");
        }

        sprintf(buf, "Time: %02u:%02u:%02u ",
                (unsigned)hh, (unsigned)mm, (unsigned)ss);
        LCD_ShowLine(LCD_TIME_Y, YELLOW, buf);

        /* ---- 最底部：传感器状态，小字号 ---- */
        LCD_SetFont(&Font8x16);
        LCD_SetTextColor(g_env_valid ? WHITE : RED);
        LCD_ClearLine(LCD_STAT_Y);
        ILI9341_DispString_EN(LCD_X_POS, LCD_STAT_Y,
                              g_env_valid ? "Sensor: OK" : "Sensor: ERROR");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
