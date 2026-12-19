#include "display.h"
#include "i2c.h"
#include "oled.h"
#include <stdbool.h>
#include <stdio.h>

enum
{
    OLED_ADDR = 0x7A,  // 与 oled.c 的 OLED_ADDRESS 一致，已按 HAL 要求左移一位
    POWER_ON_MS = 20,
    PROBE_TRIALS = 3,
    PROBE_TIMEOUT_MS = 10,
    SCREEN_MS = 100,
    LINE_SPACING = 22
};

static bool ready;
static LampColor shownColor;  // 上次已显示的颜色和亮度上限
static uint32_t shownMax;
static uint32_t screenTime;   // 上一次开始刷新的时刻（毫秒）

void Display_Init(void)
{
    // 只在启动时等待屏幕上电。探测失败时跳过显示，灯和旋钮照常工作。
    HAL_Delay(POWER_ON_MS);
    ready = HAL_I2C_IsDeviceReady(&hi2c1, OLED_ADDR, PROBE_TRIALS, PROBE_TIMEOUT_MS) == HAL_OK;
    if (ready)
    {
        OLED_Init();
    }

    // 用无效颜色标记尚未显示过，并允许主循环立即绘制首帧。
    shownColor = LAMP_COLOR_COUNT;
    screenTime = HAL_GetTick() - SCREEN_MS;
}

void Display_Update(uint32_t now, LampColor color, uint32_t maxDuty)
{
    // 在刷新间隔内多次调节旋钮时，只显示最后一次的结果。
    if (!ready || now - screenTime < SCREEN_MS)
    {
        return;
    }
    if (color == shownColor && maxDuty == shownMax)
    {
        return;
    }

    static const char *const names[] = {
        [LAMP_OFF] = "OFF",
        [LAMP_RED] = "RED",
        [LAMP_GREEN] = "GREEN",
        [LAMP_BLUE] = "BLUE"
    };
    char line[24];
    screenTime = now;
    OLED_NewFrame();

    snprintf(line, sizeof(line), "COLOR  %s", names[color]);
    OLED_PrintASCIIString(0, 0, line, &afont16x8, OLED_COLOR_NORMAL);
    snprintf(line, sizeof(line), "MAX    %lu%%", (unsigned long)maxDuty);
    OLED_PrintASCIIString(0, LINE_SPACING, line, &afont16x8, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 2 * LINE_SPACING, color == LAMP_OFF ? "MODE   OFF" : "MODE   BREATH",
                          &afont16x8, OLED_COLOR_NORMAL);
    OLED_ShowFrame();

    shownColor = color;
    shownMax = maxDuty;
}
