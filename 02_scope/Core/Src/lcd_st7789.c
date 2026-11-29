/**
  ******************************************************************************
  * @file    lcd_st7789.c
  * @brief   ST7789 2.0" 240x320 驱动实现（横屏 320x240，RGB565）
  *
  * 命令/数据时序：CS 拉低选中 -> DC=0 表示命令 / DC=1 表示数据 -> SPI 发送
  ******************************************************************************
  */
#include "lcd_st7789.h"

extern SPI_HandleTypeDef hspi1;

/* ---------------- 片选 / 数据命令 / 复位 引脚 ---------------- */
#define CS_LOW()    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define CS_HIGH()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)
#define DC_CMD()    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define DC_DATA()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)
#define RST_LOW()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET)
#define RST_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET)

/* ---------------- 底层读写 ---------------- */
static void LCD_Cmd(uint8_t cmd)
{
    DC_CMD();
    CS_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    CS_HIGH();
}

static void LCD_Data(uint8_t *buf, uint16_t len)
{
    DC_DATA();
    CS_LOW();
    HAL_SPI_Transmit(&hspi1, buf, len, 1000);
    CS_HIGH();
}

static void LCD_Data8(uint8_t d)
{
    LCD_Data(&d, 1);
}

/* ---------------- 初始化 ---------------- */
void LCD_Init(void)
{
    /* 硬件复位：低 20ms -> 高 120ms */
    RST_HIGH();
    HAL_Delay(10);
    RST_LOW();
    HAL_Delay(20);
    RST_HIGH();
    HAL_Delay(120);

    LCD_Cmd(0x01);            /* SWRESET    软件复位 */
    HAL_Delay(150);
    LCD_Cmd(0x11);            /* SLPOUT     退出睡眠 */
    HAL_Delay(120);

    LCD_Cmd(0x3A); LCD_Data8(0x55);   /* COLMOD 16bit/pixel */
    LCD_Cmd(0x36); LCD_Data8(0x60);   /* MADCTL 横屏（MX|MV）*/

    /*  porch / 电源 / 伽马：ST7789 常见推荐值，能明显改善显示质量 */
    LCD_Cmd(0xB2); { uint8_t d[5] = {0x0C,0x0C,0x00,0x33,0x33}; LCD_Data(d,5); }
    LCD_Cmd(0xB7); LCD_Data8(0x35);
    LCD_Cmd(0xBB); LCD_Data8(0x19);
    LCD_Cmd(0xC0); LCD_Data8(0x2C);
    LCD_Cmd(0xC2); LCD_Data8(0x01);
    LCD_Cmd(0xC3); LCD_Data8(0x12);
    LCD_Cmd(0xC4); LCD_Data8(0x20);
    LCD_Cmd(0xC6); LCD_Data8(0x0F);
    LCD_Cmd(0xD0); { uint8_t d[2] = {0xA4,0xA1}; LCD_Data(d,2); }
    LCD_Cmd(0xE0); { uint8_t d[14] = {0xD0,0x04,0x0D,0x11,0x13,0x2B,0x3F,0x54,0x4C,0x18,0x0D,0x0B,0x1F,0x23}; LCD_Data(d,14); }
    LCD_Cmd(0xE1); { uint8_t d[14] = {0xD0,0x04,0x0C,0x11,0x13,0x2C,0x3F,0x44,0x51,0x2F,0x1F,0x1F,0x20,0x23}; LCD_Data(d,14); }

    LCD_Cmd(0x20);            /* INVOFF 关反显 */
    LCD_Cmd(0x13);            /* NORON      普通显示模式 */
    LCD_Cmd(0x29);            /* DISPON     开显示 */
    HAL_Delay(20);
}

/* ---------------- 开窗 ---------------- */
void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t b[4];
    LCD_Cmd(0x2A);                       /* 列地址 */
    b[0] = x0 >> 8; b[1] = x0 & 0xFF;
    b[2] = x1 >> 8; b[3] = x1 & 0xFF;
    LCD_Data(b, 4);

    LCD_Cmd(0x2B);                       /* 行地址 */
    b[0] = y0 >> 8; b[1] = y0 & 0xFF;
    b[2] = y1 >> 8; b[3] = y1 & 0xFF;
    LCD_Data(b, 4);

    LCD_Cmd(0x2C);                       /* 开始写显存 */
}

/* ---------------- 填充整屏 ---------------- */
void LCD_Fill(uint16_t color)
{
    static uint8_t line[LCD_W * 2];      /* 一行像素缓冲，320*2 = 640 字节 */
    for (uint16_t i = 0; i < LCD_W; i++)
    {
        line[i * 2]     = color >> 8;
        line[i * 2 + 1] = color & 0xFF;
    }

    LCD_SetWindow(0, 0, LCD_W - 1, LCD_H - 1);
    DC_DATA();
    CS_LOW();
    for (uint16_t y = 0; y < LCD_H; y++)
    {
        HAL_SPI_Transmit(&hspi1, line, sizeof(line), 1000);
    }
    CS_HIGH();
}

/* ---------------- 基本图元 ---------------- */
void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_W || y >= LCD_H) return;
    uint8_t b[2] = { color >> 8, color & 0xFF };
    LCD_SetWindow(x, y, x, y);
    LCD_Data(b, 2);
}

void LCD_DrawHLine(uint16_t x0, uint16_t x1, uint16_t y, uint16_t color)
{
    if (y >= LCD_H) return;
    if (x0 > x1) { uint16_t t = x0; x0 = x1; x1 = t; }
    if (x1 >= LCD_W) x1 = LCD_W - 1;

    uint16_t len = x1 - x0 + 1;
    static uint8_t line[LCD_W * 2];
    for (uint16_t i = 0; i < len; i++)
    {
        line[i * 2]     = color >> 8;
        line[i * 2 + 1] = color & 0xFF;
    }
    LCD_SetWindow(x0, y, x1, y);
    LCD_Data(line, len * 2);
}

void LCD_DrawVLine(uint16_t x, uint16_t y0, uint16_t y1, uint16_t color)
{
    if (x >= LCD_W) return;
    if (y0 > y1) { uint16_t t = y0; y0 = y1; y1 = t; }
    if (y1 >= LCD_H) y1 = LCD_H - 1;

    uint16_t len = y1 - y0 + 1;
    static uint8_t line[LCD_H * 2];
    for (uint16_t i = 0; i < len; i++)
    {
        line[i * 2]     = color >> 8;
        line[i * 2 + 1] = color & 0xFF;
    }
    LCD_SetWindow(x, y0, x, y1);
    LCD_Data(line, len * 2);
}

void LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    LCD_DrawHLine(x0, x1, y0, color);
    LCD_DrawHLine(x0, x1, y1, color);
    LCD_DrawVLine(x0, y0, y1, color);
    LCD_DrawVLine(x1, y0, y1, color);
}

/* ---------------- 网格 ---------------- */
void LCD_DrawGrid(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                  uint8_t cols, uint8_t rows, uint16_t color)
{
    for (uint8_t c = 0; c <= cols; c++)
    {
        uint16_t x = x0 + (uint32_t)(x1 - x0) * c / cols;
        LCD_DrawVLine(x, y0, y1, color);
    }
    for (uint8_t r = 0; r <= rows; r++)
    {
        uint16_t y = y0 + (uint32_t)(y1 - y0) * r / rows;
        LCD_DrawHLine(x0, x1, y, color);
    }
    /* 中线单独提亮，方便看零点 */
    LCD_DrawHLine(x0, x1, (y0 + y1) / 2, 0x39E7);
}

/* ---------------- 波形：min/max 包络 ---------------- */
void LCD_ShowWave(const uint16_t *buf, uint16_t n,
                  uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                  uint16_t color)
{
    if (n == 0 || x1 <= x0 || y1 <= y0) return;

    uint16_t w = x1 - x0 + 1;
    if (w > n) w = n;

    /* 固定量程：0..4095 映射到 y1..y0
       —— 这样幅度才"真实"：1 Vpp 就占 1/3.3 屏高，而不是被自动拉满 */
    const uint16_t vmin = 0;
    const uint16_t vmax = 4095;
    uint16_t h = y1 - y0;

    for (uint16_t x = 0; x < w; x++)
    {
        /* 这一列对应的采样区间 */
        uint32_t i0 = (uint32_t)x * n / w;
        uint32_t i1 = (uint32_t)(x + 1) * n / w;
        if (i1 > n) i1 = n;

        uint16_t cmin = 4095, cmax = 0;
        for (uint32_t i = i0; i < i1; i++)
        {
            uint16_t v = buf[i];
            if (v < cmin) cmin = v;
            if (v > cmax) cmax = v;
        }

        uint16_t yA = y1 - (uint32_t)(cmax - vmin) * h / (vmax - vmin);
        uint16_t yB = y1 - (uint32_t)(cmin - vmin) * h / (vmax - vmin);
        if (yA == yB) yB = yA + 1;          /* 至少 2 像素高，单点也能看见 */

        LCD_DrawVLine(x0 + x, yA, yB, color);
    }
}

/* ---------------- 增量刷新 ---------------- */
/* 记着上一帧每一列的上下端点，下一帧只擦掉这些旧线，再画新线 */
static uint16_t s_prevTop[LCD_W];
static uint16_t s_prevBot[LCD_W];
static uint8_t  s_prevValid = 0;

void LCD_TraceUpdate(const uint16_t *buf, uint16_t n,
                     uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                     uint16_t color, uint16_t bg)
{
    if (n == 0 || x1 <= x0 || y1 <= y0) return;

    uint16_t w = x1 - x0 + 1;
    if (w > n) w = n;
    if (w > LCD_W) w = LCD_W;

    static uint16_t top[LCD_W], bot[LCD_W];
    uint16_t h = y1 - y0;

    /* 第一遍：算好这一帧每一列要画的竖线端点 */
    for (uint16_t x = 0; x < w; x++)
    {
        uint32_t i0 = (uint32_t)x * n / w;
        uint32_t i1 = (uint32_t)(x + 1) * n / w;
        if (i1 > n) i1 = n;
        if (i1 <= i0) i1 = i0 + 1;

        uint16_t cmin = 4095, cmax = 0;
        for (uint32_t i = i0; i < i1; i++)
        {
            uint16_t v = buf[i];
            if (v < cmin) cmin = v;
            if (v > cmax) cmax = v;
        }

        uint16_t yA = y1 - (uint32_t)cmax * h / 4095;
        uint16_t yB = y1 - (uint32_t)cmin * h / 4095;
        if (yA == yB)
        {
            if (yB < y1) yB++;
            else         yA--;
        }
        top[x] = yA;
        bot[x] = yB;
    }

    /* 第二遍：擦掉旧轨迹（只在有旧数据时） */
    if (s_prevValid)
    {
        for (uint16_t x = 0; x < w; x++)
            LCD_DrawVLine(x0 + x, s_prevTop[x], s_prevBot[x], bg);
    }

    /* 第三遍：画新轨迹，并记下来 */
    for (uint16_t x = 0; x < w; x++)
    {
        LCD_DrawVLine(x0 + x, top[x], bot[x], color);
        s_prevTop[x] = top[x];
        s_prevBot[x] = bot[x];
    }
    s_prevValid = 1;
}
