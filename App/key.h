#ifndef RGB_KEY_H
#define RGB_KEY_H

#include <stdbool.h>
#include <stdint.h>

void Key_Init(void);

// now 为 HAL_GetTick() 的毫秒数。每次确认按下时仅返回一次 true。
bool Key_Pressed(uint32_t now);

#endif
