/**
  ******************************************************************************
  * @file    app_ui.c
  * @brief   界面层实现：5x7 文字 + 底部参数栏
  *
  * 依赖：lcd_st7789（LCD_SetWindow / LCD_Fill），SPI 由 hspi1 直接推块。
  ******************************************************************************
  */
#include "app_ui.h"
#include "font5x7.h"
#include "lcd_st7789.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

extern SPI_HandleTypeDef hspi1;

/* ---------------- 低层：把一块 16 位像素推到屏幕 ---------------- */
static void ui_push(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                    const uint16_t *pix, uint16_t n)
{
    LCD_SetWindow(x0, y0, x1, y1);
    HAL_SPI_Transmit(&hspi1, (uint8_t *)pix, (uint16_t)(n * 2), 1000);
}

/* ---------------- 字符 ---------------- */
void UI_DrawChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg)
{
    uint16_t buf[FONT5X7_W * FONT5X7_H];
    uint8_t  idx = (uint8_t)c;

    if (idx < 32 || idx > 126) idx = 32;
    const uint8_t *g = font5x7[idx - 32];

    for (uint16_t col = 0; col < FONT5X7_W; col++)
    {
        uint8_t bits = g[col];
        for (uint16_t row = 0; row < FONT5X7_H; row++)
        {
            buf[row * FONT5X7_W + col] = (bits & (1u << row)) ? fg : bg;
        }
    }
    ui_push(x, y, x + FONT5X7_W - 1, y + FONT5X7_H - 1, buf, FONT5X7_W * FONT5X7_H);
}

void UI_DrawString(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    while (*s)
    {
        UI_DrawChar(x, y, *s, fg, bg);
        x += FONT5X7_ADV;
        s++;
    }
}

/* ---------------- 参数栏 ---------------- */
void UI_Init(void)
{
    /* 参数栏底板 */
    LCD_SetWindow(0, UI_BAR_Y0, LCD_W - 1, UI_BAR_Y1);
    for (uint16_t i = 0; i < (uint16_t)LCD_W * (UI_BAR_Y1 - UI_BAR_Y0 + 1); i++)
    {
        uint16_t c = UI_BG;
        HAL_SPI_Transmit(&hspi1, (uint8_t *)&c, 2, 100);
    }
    /* 分隔线 */
    LCD_DrawHLine(0, LCD_W - 1, UI_BAR_Y0 - 1, UI_GRAY);
}

void UI_DrawFlags(uint8_t hold, uint8_t auto_range)
{
    /* 右上角状态：HOLD / AUTO */
    UI_DrawString(250, 210, hold ? "HOLD" : "    ", hold ? UI_YELLOW : UI_BG, UI_BG);
    UI_DrawString(250, 222, auto_range ? "AUTO" : "MAN ", auto_range ? UI_GREEN : UI_GRAY, UI_BG);
}

void UI_DrawBar(const UiParams *p)
{
    char     line[24];
    uint16_t y = UI_BAR_Y0 + 6;

    /* 第一行：频率 + 峰峰值 */
    snprintf(line, sizeof(line), "F %7.1f Hz", (double)p->freq_hz);
    UI_DrawString(6, y, line, UI_CYAN, UI_BG);

    snprintf(line, sizeof(line), "Vpp %6.0f mV", (double)p->vpp_mv);
    UI_DrawString(120, y, line, UI_GREEN, UI_BG);

    /* 第二行：档位 + 波形类型 */
    snprintf(line, sizeof(line), "CH1 %s  CH2 %s",
             p->ch1_range ? "5V" : "0.5V",
             p->ch2_range ? "5V" : "0.5V");
    UI_DrawString(6, y + 14, line, UI_FG, UI_BG);

    const char *wt = (p->wave_type == 0) ? "SIN" :
                     (p->wave_type == 1) ? "SQR" :
                     (p->wave_type == 2) ? "TRI" : "---";
    UI_DrawString(120, y + 14, wt, UI_FG, UI_BG);

    UI_DrawFlags(p->hold, p->auto_range);
}