/**
  ******************************************************************************
  * @file    app_ui.h
  * @brief   界面层：底部参数栏 + 5x7 文字
  *
  * 布局（屏幕 320x240）：
  *   y   0–8   顶部状态行（预留）
  *   y   9–199 波形区（网格 + 波形，由主程序画）
  *   y 200–239 参数栏（本模块）
  ******************************************************************************
  */
#ifndef __APP_UI_H
#define __APP_UI_H

#include <stdint.h>

/* ---- 布局常量（与外壳/主程序一致） ---- */
#define UI_WAVE_Y0   9
#define UI_WAVE_Y1   199
#define UI_BAR_Y0    200
#define UI_BAR_Y1    239

/* ---- 颜色（RGB565） ---- */
#define UI_BG        0x0841
#define UI_FG        0xFFFF
#define UI_GREEN     0x07E0
#define UI_CYAN      0x07FF
#define UI_YELLOW    0xFFE0
#define UI_GRAY      0x8410

/** 参数栏要显示的数据 */
typedef struct
{
    float    freq_hz;     /**< 频率（Hz）        */
    float    vpp_mv;      /**< 峰峰值（mV）      */
    uint8_t  ch1_range;   /**< 0=高档(×0.5) 1=低档(×5) */
    uint8_t  ch2_range;
    uint8_t  hold;        /**< 1=HOLD            */
    uint8_t  auto_range;  /**< 1=自动量程        */
    uint8_t  wave_type;   /**< 0 正弦 1 方波 2 三角 3 未知 */
} UiParams;

/** 初始化（画参数栏底板） */
void UI_Init(void);

/** 画一个字符 / 字符串（带底色，覆盖式） */
void UI_DrawChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg);
void UI_DrawString(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);

/** 刷新整个参数栏 */
void UI_DrawBar(const UiParams *p);

/** 只刷新 HOLD / AUTO 两个状态标记 */
void UI_DrawFlags(uint8_t hold, uint8_t auto_range);

#endif /* __APP_UI_H */