#ifndef RGB_LAMP_H
#define RGB_LAMP_H

#include <stdint.h>

// 枚举顺序就是 KEY2 的切换顺序，最后一项仅用于统计状态数。
typedef enum
{
    LAMP_OFF,
    LAMP_RED,
    LAMP_GREEN,
    LAMP_BLUE,
    LAMP_COLOR_COUNT
} LampColor;

void Lamp_Init(void);

// 重置呼吸进度，下一步从零亮度开始。
void Lamp_Restart(void);

// 输出当前颜色的 PWM 并前进一步，maxDuty 为最大占空比（百分数）。
void Lamp_Step(LampColor color, uint32_t maxDuty);

#endif
