/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   面板按键驱动（4 键：HOLD / TIME / VOLT / RUN）
  *
  * 硬件：按键一端接 GPIO（内部上拉），另一端接 GND，按下读到低电平。
  *       引脚：HOLD=PA0  TIME=PB11  VOLT=PB14  RUN=PB15
  * 事件：短按（<800 ms 松开）、长按（≥800 ms）、按下沿、松开沿
  * 用法：主循环每 10 ms 调一次 Key_Scan()，再用 Key_GetEvent() 取事件。
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include <stdint.h>

/** 按键编号 */
typedef enum
{
    KEY_HOLD = 0,
    KEY_TIME,
    KEY_VOLT,
    KEY_RUN,
    KEY_NUM
} KeyId;

/** 事件位（Key_GetEvent 返回值可按位与） */
#define KEY_EV_SHORT   (1u << 0)
#define KEY_EV_LONG    (1u << 1)
#define KEY_EV_PRESS   (1u << 2)
#define KEY_EV_RELEASE (1u << 3)

#define KEY_LONG_MS    800u    /**< 长按判定时间（ms） */

/** 初始化 4 个按键引脚 */
void Key_Init(void);

/**
  * @brief  扫描一次（建议 10 ms 调用一次）
  * @retval 本次扫描新产生的事件掩码（所有键的并集）
  */
uint8_t Key_Scan(void);

/**
  * @brief  读取并清除某个键的事件
  */
uint8_t Key_GetEvent(KeyId k);

/**
  * @brief  某个键当前是否按下
  */
uint8_t Key_IsPressed(KeyId k);

#endif /* __BSP_KEY_H */