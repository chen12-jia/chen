/**
  ******************************************************************************
  * @file    task_lcd.c
  * @brief   触摸屏三页界面（美化版）：
  *            第 1 页：温度、湿度、工作时长
  *            第 2 页：计步步数
  *            第 3 页：姓名、学号
  *            Next 切换下一页，Return 返回上一页
  * @note    野火 3.2 寸 ILI9341 + XPT2046，横屏 320x240
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "stdio.h"
#include "string.h"
#include "app_common.h"
#include "lcd/bsp_ili9341_lcd.h"
#include "lcd/bsp_xpt2046_lcd.h"
#include "task_dht11.h"
#include "task_step.h"
#include "task_lcd.h"

/* 学生信息 */
#define STUDENT_NAME        "Chen Jiakai"
#define STUDENT_ID          "249051191043"

/* 界面配色（RGB565） */
#define UI_BG               0x0861U     /* 背景：深色 */
#define UI_CARD             0x10E5U     /* 卡片底色 */
#define UI_HEAD             0x02B2U     /* 标题栏 / 按钮底色 */
#define UI_ACCENT           0x07FFU     /* 青色强调 */
#define UI_GREEN            0x07E0U
#define UI_YELLOW           0xFFE0U
#define UI_WHITE            0xFFFFU
#define UI_GREY             0x8410U
#define UI_RED              0xF800U

#define PAGE_ENV            0U
#define PAGE_STEP           1U
#define PAGE_INFO           2U
#define PAGE_NUM            3U

#define HEADER_H            40U
#define BTN_Y               188U
#define BTN_H               44U

/* 按钮 */
#define NEXT_BTN_X          180U
#define NEXT_BTN_W          130U
#define RETURN_BTN_X        10U
#define RETURN_BTN_W        130U

static char     s_last_time[12];
static char     s_last_temp[16];
static char     s_last_humi[16];
static uint8_t  s_last_valid = 0xFFU;
static uint32_t s_last_steps = 0xFFFFFFFFU;
static uint8_t  s_last_mpu   = 0xFFU;

static void UI_Text(uint16_t x, uint16_t y, sFONT *font,
                    uint16_t fg, uint16_t bg, const char *str)
{
    LCD_SetFont(font);
    LCD_SetColors(fg, bg);
    ILI9341_DispString_EN(x, y, (char *)str);
}

static void UI_Clear(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t bg)
{
    LCD_SetBackColor(bg);
    ILI9341_Clear(x, y, w, h);
}

static void UI_DrawHeader(const char *title)
{
    LCD_SetTextColor(UI_HEAD);
    ILI9341_DrawRectangle(0U, 0U, LCD_X_LENGTH, HEADER_H, 1);

    LCD_SetTextColor(UI_ACCENT);
    ILI9341_DrawLine(0U, HEADER_H - 1U, LCD_X_LENGTH - 1U, HEADER_H - 1U);

    UI_Text(10U, 8U, &Font16x24, UI_WHITE, UI_HEAD, title);
}

static void UI_DrawCard(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    LCD_SetTextColor(UI_CARD);
    ILI9341_DrawRectangle(x, y, w, h, 1);          /* 卡片底色 */
    LCD_SetTextColor(UI_GREY);
    ILI9341_DrawRectangle(x, y, w, h, 0);          /* 边框 */
}

static void UI_DrawButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const char *label)
{
    uint16_t tw = (uint16_t)(strlen(label) * 16U);

    LCD_SetTextColor(UI_ACCENT);
    ILI9341_DrawRectangle(x, y, w, h, 0);          /* 外边框 */
    LCD_SetTextColor(UI_HEAD);
    ILI9341_DrawRectangle((uint16_t)(x + 1U), (uint16_t)(y + 1U),
                          (uint16_t)(w - 2U), (uint16_t)(h - 2U), 1);

    UI_Text((uint16_t)(x + (w - tw) / 2U),
            (uint16_t)(y + (h - 24U) / 2U),
            &Font16x24, UI_WHITE, UI_HEAD, label);
}

static void UI_DrawButtons(void)
{
    UI_DrawButton(RETURN_BTN_X, BTN_Y, RETURN_BTN_W, BTN_H, "Return");
    UI_DrawButton(NEXT_BTN_X,   BTN_Y, NEXT_BTN_W,   BTN_H, "Next");
}

static void LCD_UpdateEnv(void)
{
    char     buf[24];
    uint32_t sec, hh, mm, ss;

    sec = (uint32_t)(xTaskGetTickCount() / configTICK_RATE_HZ);
    hh  = sec / 3600U;
    mm  = (sec % 3600U) / 60U;
    ss  = sec % 60U;

    /* 标题栏右侧时间 */
    sprintf(buf, "%02u:%02u:%02u", (unsigned)hh, (unsigned)mm, (unsigned)ss);
    if (strcmp(buf, s_last_time) != 0)
    {
        strcpy(s_last_time, buf);
        UI_Clear(240U, 12U, 72U, 16U, UI_HEAD);
        UI_Text(244U, 12U, &Font8x16, UI_WHITE, UI_HEAD, buf);
    }

    /* 温度 */
    if (g_env_valid)
    {
        sprintf(buf, "%s%u.%u C",
                g_env_data.temp_neg ? "-" : "",
                (unsigned)g_env_data.temp_int, (unsigned)g_env_data.temp_dec);
    }
    else
    {
        strcpy(buf, "--.- C");
    }
    if (strcmp(buf, s_last_temp) != 0)
    {
        strcpy(s_last_temp, buf);
        UI_Clear(20U, 72U, 280U, 32U, UI_CARD);
        UI_Text(20U, 72U, &Font24x32, UI_WHITE, UI_CARD, buf);
    }

    /* 湿度 */
    if (g_env_valid)
    {
        sprintf(buf, "%u.%u %%RH",
                (unsigned)g_env_data.humi_int, (unsigned)g_env_data.humi_dec);
    }
    else
    {
        strcpy(buf, "--.- %RH");
    }
    if (strcmp(buf, s_last_humi) != 0)
    {
        strcpy(s_last_humi, buf);
        UI_Clear(20U, 140U, 280U, 32U, UI_CARD);
        UI_Text(20U, 140U, &Font24x32, UI_WHITE, UI_CARD, buf);
    }

    /* 传感器状态 */
    if (g_env_valid != s_last_valid)
    {
        s_last_valid = g_env_valid;
        UI_Clear(236U, 54U, 64U, 16U, UI_CARD);
        UI_Text(250U, 54U, &Font8x16,
                g_env_valid ? UI_GREEN : UI_RED, UI_CARD,
                g_env_valid ? "OK" : "ERR");
    }
}

static void LCD_UpdateStep(void)
{
    char     buf[16];
    uint16_t x;

    if (g_step_count != s_last_steps)
    {
        s_last_steps = g_step_count;
        sprintf(buf, "%lu", (unsigned long)g_step_count);

        UI_Clear(10U, 78U, 300U, 36U, UI_CARD);
        x = (uint16_t)((LCD_X_LENGTH - (uint16_t)(strlen(buf) * 24U)) / 2U);
        UI_Text(x, 78U, &Font24x32, UI_WHITE, UI_CARD, buf);
    }

    if (g_mpu_ok != s_last_mpu)
    {
        s_last_mpu = g_mpu_ok;
        UI_Clear(200U, 54U, 100U, 16U, UI_CARD);
        UI_Text(210U, 54U, &Font8x16,
                g_mpu_ok ? UI_GREEN : UI_RED, UI_CARD,
                g_mpu_ok ? "MPU OK" : "MPU ERR");
    }
}

static void LCD_DrawPage(uint8_t page)
{
    LCD_SetColors(UI_WHITE, UI_BG);
    LCD_SetFont(&Font16x24);
    ILI9341_Clear(0U, 0U, LCD_X_LENGTH, LCD_Y_LENGTH);

    if (page == PAGE_ENV)
    {
        UI_DrawHeader("DHT11 Monitor");
        UI_DrawCard(10U, 48U, 300U, 62U);
        UI_DrawCard(10U, 116U, 300U, 62U);
        UI_Text(20U, 54U,  &Font8x16, UI_ACCENT, UI_CARD, "TEMPERATURE");
        UI_Text(20U, 122U, &Font8x16, UI_ACCENT, UI_CARD, "HUMIDITY");

        s_last_time[0] = '\0';
        s_last_temp[0] = '\0';
        s_last_humi[0] = '\0';
        s_last_valid   = 0xFFU;
        LCD_UpdateEnv();
    }
    else if (page == PAGE_STEP)
    {
        UI_DrawHeader("Step Counter");
        UI_DrawCard(10U, 48U, 300U, 132U);
        UI_Text(20U, 54U,  &Font8x16, UI_ACCENT, UI_CARD, "STEPS");
        UI_Text(20U, 126U, &Font8x16, UI_ACCENT, UI_CARD, "SHAKE TO COUNT");

        s_last_steps = 0xFFFFFFFFU;
        s_last_mpu   = 0xFFU;
        LCD_UpdateStep();
    }
    else
    {
        UI_DrawHeader("Student Info");
        UI_DrawCard(10U, 48U, 300U, 132U);
        UI_Text(20U, 54U,  &Font8x16, UI_ACCENT, UI_CARD, "NAME");
        UI_Text(20U, 74U,  &Font16x24, UI_WHITE, UI_CARD, STUDENT_NAME);
        UI_Text(20U, 112U, &Font8x16, UI_ACCENT, UI_CARD, "ID");
        UI_Text(20U, 132U, &Font16x24, UI_WHITE, UI_CARD, STUDENT_ID);
    }

    UI_DrawButtons();
}

void vLcdTask(void *pvParameters)
{
    uint8_t  page = PAGE_ENV;
    uint8_t  touched = 0U;
    TickType_t last_update;
    strType_XPT2046_Coordinate point;

    (void)pvParameters;

    ILI9341_Init();
    ILI9341_GramScan(3);                    /* 横屏：X=320, Y=240 */
    LCD_SetColors(UI_WHITE, UI_BG);
    LCD_SetFont(&Font16x24);

    XPT2046_Init();
    /* 触摸硬件修好后若要精确校准，可取消下一行注释 */
    /* Calibrate_or_GetTouchParaWithFlash(3, 0); */

    LCD_DrawPage(page);
    last_update = xTaskGetTickCount();

    for (;;)
    {
        if (page == PAGE_ENV &&
            (xTaskGetTickCount() - last_update) >= configTICK_RATE_HZ)
        {
            last_update += configTICK_RATE_HZ;
            LCD_UpdateEnv();
        }

        if (page == PAGE_STEP &&
            (g_step_count != s_last_steps || g_mpu_ok != s_last_mpu))
        {
            LCD_UpdateStep();
        }

        if (XPT2046_TouchDetect() == TOUCH_PRESSED)
        {
            if (!touched)
            {
                touched = 1U;

                if (XPT2046_Get_TouchedPoint(&point, strXPT2046_TouchPara))
                {
                    if (point.x >= 175 && point.y >= 178)
                    {
                        page = (uint8_t)((page + 1U) % PAGE_NUM);
                        LCD_DrawPage(page);
                    }
                    else if (point.x <= 145 && point.y >= 178)
                    {
                        page = (uint8_t)((page + PAGE_NUM - 1U) % PAGE_NUM);
                        LCD_DrawPage(page);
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
