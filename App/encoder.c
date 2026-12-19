#include "encoder.h"
#include "tim.h"

enum { COUNTS_PER_STEP = 4 };

static uint16_t lastCount;  // 上一次读取的 TIM1 计数值
static int32_t pending;     // 不足一档的有符号计数，留到下次继续累加

void Encoder_Init(void)
{
    if (HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL) != HAL_OK)
    {
        Error_Handler();
    }

    lastCount = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
    pending = 0;
}

int32_t Encoder_ReadSteps(void)
{
    uint16_t count = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
    int32_t delta = (int32_t)count - lastCount;
    lastCount = count;

    // TIM1 在 0 和 65535 之间回绕。假设两次采样之间的变化小于 32768 个计数，
    // 就可以取较短方向的差值，例如 65535 到 0 是 +1，0 到 65535 是 -1。
    const int32_t range = (int32_t)UINT16_MAX + 1;
    if (delta > INT16_MAX)
    {
        delta -= range;
    }
    else if (delta < INT16_MIN)
    {
        delta += range;
    }

    // 正转返回正档数，反转返回负档数。中途反向时，零散计数会相互抵消。
    pending += delta;
    int32_t steps = pending / COUNTS_PER_STEP;
    pending %= COUNTS_PER_STEP;
    return steps;
}
