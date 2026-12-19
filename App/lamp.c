#include "lamp.h"
#include "tim.h"

enum
{
    RISE_STEPS = 100,
    CYCLE_STEPS = 2 * RISE_STEPS
};

static uint32_t phase;  // 一轮呼吸中的当前位置，取值 0 到 199

void Lamp_Init(void)
{
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK ||
        HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK)
    {
        Error_Handler();
    }
    Lamp_Restart();
}

void Lamp_Restart(void)
{
    phase = 0;
}

void Lamp_Step(LampColor color, uint32_t maxDuty)
{
    // 先逐步变亮，再逐步变暗。每步 10 ms，200 步约为 2 秒。
    uint32_t wave = (phase <= RISE_STEPS) ? phase : CYCLE_STEPS - phase;
    uint32_t duty = wave * maxDuty / RISE_STEPS;

    // TIM3 的 ARR 为 99，比较值 100 对应满占空比。未选中的通道始终为 0。
    // PB0 接红灯（CH3），PA7 接绿灯（CH2），PA6 接蓝灯（CH1）。
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, color == LAMP_RED ? duty : 0);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, color == LAMP_GREEN ? duty : 0);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, color == LAMP_BLUE ? duty : 0);
    phase = (phase + 1U) % CYCLE_STEPS;
}
