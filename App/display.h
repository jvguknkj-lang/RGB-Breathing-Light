#ifndef RGB_DISPLAY_H
#define RGB_DISPLAY_H

#include "lamp.h"

void Display_Init(void);

// now 为当前毫秒数，color 和 maxDuty 分别为颜色和最大占空比（百分数）。
void Display_Update(uint32_t now, LampColor color, uint32_t maxDuty);

#endif
