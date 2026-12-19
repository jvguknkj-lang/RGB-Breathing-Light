#ifndef RGB_ENCODER_H
#define RGB_ENCODER_H

#include <stdint.h>

void Encoder_Init(void);

// 返回累计得到的完整档数，反转为负，不足一档的计数由模块保存。
int32_t Encoder_ReadSteps(void);

#endif
