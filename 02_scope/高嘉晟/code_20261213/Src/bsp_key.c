/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   面板按键驱动实现（20 ms 消抖 + 短按/长按）
  ******************************************************************************
  */
#include "bsp_key.h"
#include "main.h"

/* ---------------- 引脚表 ---------------- */
typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
} KeyPin;

static const KeyPin s_pin[KEY_NUM] =
{
    { GPIOA, GPIO_PIN_0  },   /* HOLD */
    { GPIOB, GPIO_PIN_11 },   /* TIME */
    { GPIOB, GPIO_PIN_14 },   /* VOLT */
    { GPIOB, GPIO_PIN_15 },   /* RUN  */
};

/* ---------------- 状态 ---------------- */
#define DEBOUNCE_MS 20u

typedef struct
{
    uint8_t  stable;          /* 消抖后的电平：1=按下 */
    uint8_t  last_raw;
    uint8_t  cnt;
    uint32_t down_tick;
    uint8_t  ev;              /* 待读事件 */
} KeyState;

static KeyState s_key[KEY_NUM];

/* ---------------- 实现 ---------------- */
void Key_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio.Mode  = GPIO_MODE_INPUT;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    gpio.Pin = GPIO_PIN_0;
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOB, &gpio);

    for (uint8_t i = 0; i < KEY_NUM; i++)
    {
        s_key[i].stable = 0;
        s_key[i].last_raw = 1;
        s_key[i].cnt = 0;
        s_key[i].ev = 0;
    }
}

uint8_t Key_Scan(void)
{
    uint8_t all = 0;
    uint32_t now = HAL_GetTick();

    for (uint8_t i = 0; i < KEY_NUM; i++)
    {
        uint8_t raw = HAL_GPIO_ReadPin(s_pin[i].port, s_pin[i].pin) ? 0u : 1u;  /* 低=按下 */

        /* 消抖计数 */
        if (raw != s_key[i].stable)
        {
            if (raw != s_key[i].last_raw) s_key[i].cnt = 0;
            s_key[i].cnt++;
            s_key[i].last_raw = raw;

            if (s_key[i].cnt >= (DEBOUNCE_MS / 10u))
            {
                s_key[i].stable = raw;
                s_key[i].cnt = 0;

                if (raw)
                {
                    s_key[i].down_tick = now;
                    s_key[i].ev |= KEY_EV_PRESS;
                }
                else
                {
                    if ((now - s_key[i].down_tick) >= KEY_LONG_MS)
                        s_key[i].ev |= KEY_EV_LONG;
                    else
                        s_key[i].ev |= KEY_EV_SHORT;
                    s_key[i].ev |= KEY_EV_RELEASE;
                }
            }
        }
        else
        {
            s_key[i].cnt = 0;
            s_key[i].last_raw = raw;
        }

        /* 长按：按住超过阈值时补一个 LONG（只报一次，靠 RELEASE 后复位） */
        if (s_key[i].stable && !(s_key[i].ev & KEY_EV_LONG) &&
            (now - s_key[i].down_tick) >= KEY_LONG_MS)
        {
            s_key[i].ev |= KEY_EV_LONG;
        }

        all |= s_key[i].ev;
    }
    return all;
}

uint8_t Key_GetEvent(KeyId k)
{
    if (k >= KEY_NUM) return 0;
    uint8_t e = s_key[k].ev;
    s_key[k].ev = 0;
    return e;
}

uint8_t Key_IsPressed(KeyId k)
{
    return (k >= KEY_NUM) ? 0 : s_key[k].stable;
}