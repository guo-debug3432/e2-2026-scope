/**
  ******************************************************************************
  * @file    lcd_st7789.h
  * @brief   ST7789 2.0" 240x320 SPI 屏驱动（横屏 320x240）
  *
  * 接线（与 CubeMX 配置一致）：
  *   VCC  -> 3V3
  *   GND  -> G
  *   CS   -> PB0
  *   DC   -> PB1
  *   RST  -> PB2
  *   SDA  -> PA7 (SPI1_MOSI)
  *   SCL  -> PA5 (SPI1_SCK)
  *   BLK  -> 3V3（常亮）
  ******************************************************************************
  */
#ifndef __LCD_ST7789_H
#define __LCD_ST7789_H

#include "main.h"

#define LCD_W 320
#define LCD_H 240

/* RGB565 常用颜色 */
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define GRAY    0x8410
#define DARKBG  0x0841   /* 深蓝黑，示波器背景 */

void LCD_Init(void);
void LCD_Fill(uint16_t color);
void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void LCD_DrawHLine(uint16_t x0, uint16_t x1, uint16_t y, uint16_t color);
void LCD_DrawVLine(uint16_t x, uint16_t y0, uint16_t y1, uint16_t color);
void LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

/* 画网格：把绘图区切成 cols x rows 格 */
void LCD_DrawGrid(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                  uint8_t cols, uint8_t rows, uint16_t color);

/* 把 n 个采样点画进 [x0..x1] x [y0..y1] 区域（min/max 包络，抗混叠） */
void LCD_ShowWave(const uint16_t *buf, uint16_t n,
                  uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                  uint16_t color);

/* 增量刷新：只擦掉上一帧的轨迹再画新的，不整屏重绘（不闪）
   bg 传背景色，用来擦旧线 */
void LCD_TraceUpdate(const uint16_t *buf, uint16_t n,
                     uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                     uint16_t color, uint16_t bg);

#endif /* __LCD_ST7789_H */