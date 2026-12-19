#include "key.h"
#include "main.h"

enum { DEBOUNCE_MS = 20 };

static volatile bool changed;    // 中断置位，主循环读取并清除
static bool waiting;             // 是否正在等待电平稳定
static uint32_t edgeTime;        // 主循环收到最近一次边沿通知的时刻
static GPIO_PinState stableKey;  // 上一次确认的稳定电平

void Key_Init(void)
{
    waiting = false;
    stableKey = HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);
}

// PB13 配置了双边沿中断。中断只通知主循环，不在这里延时或切换颜色。
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == KEY2_Pin)
    {
        changed = true;
    }
}

bool Key_Pressed(uint32_t now)
{
    // 抖动会产生多个边沿，每收到一次通知就重新计时。
    if (changed)
    {
        changed = false;
        edgeTime = now;
        waiting = true;
    }
    if (!waiting || now - edgeTime < DEBOUNCE_MS)
    {
        return false;
    }

    GPIO_PinState key = HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);
    if (changed)
    {
        return false;  // 读取期间又有边沿，下次重新计时
    }

    // KEY2 上拉，稳定的高到低才算按下。松开只更新电平，长按不会连发。
    waiting = false;
    bool pressed = (stableKey == GPIO_PIN_SET && key == GPIO_PIN_RESET);
    stableKey = key;
    return pressed;
}
