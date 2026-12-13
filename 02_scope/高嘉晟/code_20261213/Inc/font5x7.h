/**
  ******************************************************************************
  * @file    font5x7.h
  * @brief   5x7 点阵字库（ASCII 32–126）
  *
  * 每个字符 5 列，每列 1 字节，bit0 在最上面一行。
  * 用法：font5x7[c - 32][x] 取第 x 列的 7 位竖条。
  ******************************************************************************
  */
#ifndef __FONT5X7_H
#define __FONT5X7_H

#include <stdint.h>

#define FONT5X7_W   5
#define FONT5X7_H   7
#define FONT5X7_ADV 6      /* 字间距 1 像素 */

extern const uint8_t font5x7[95][5];

#endif /* __FONT5X7_H */