#include "app.h"
#include "key.h"
#include "encoder.h"
#include "lamp.h"
#include "display.h"
#include "main.h"

// 亮度均用占空比百分数表示，调节的是呼吸时能达到的最大值。
enum
{
    UPDATE_MS = 10,
    DUTY_INITIAL = 50,
    DUTY_STEP = 5,
    DUTY_MIN = 10,
    DUTY_MAX = 100
};

// OFF 表示熄灭，其余颜色都使用呼吸模式，模式随颜色一起切换。
static LampColor color;
static int32_t maxDuty;      // 使用有符号数，便于处理反转时的负档数
static uint32_t lastUpdate;  // 上次读取旋钮并更新 PWM 的时刻（毫秒）

void App_Init(void)
{
    color = LAMP_OFF;
    maxDuty = DUTY_INITIAL;
    lastUpdate = 0;

    Key_Init();
    Lamp_Init();
    Encoder_Init();
    Display_Init();
}

void App_Task(void)
{
    uint32_t now = HAL_GetTick();

    // 每次确认按下时，按枚举顺序切换颜色，新颜色从最暗处开始。
    if (Key_Pressed(now))
    {
        color = (LampColor)((color + 1U) % LAMP_COLOR_COUNT);
        Lamp_Restart();
    }

    // 用无符号时间差计时，毫秒计数器回绕后仍能判断间隔。
    if (now - lastUpdate >= UPDATE_MS)
    {
        lastUpdate = now;
        maxDuty += Encoder_ReadSteps() * DUTY_STEP;
        if (maxDuty > DUTY_MAX)
        {
            maxDuty = DUTY_MAX;
        }
        else if (maxDuty < DUTY_MIN)
        {
            maxDuty = DUTY_MIN;
        }

        Lamp_Step(color, (uint32_t)maxDuty);
    }

    // 交给显示模块判断是否需要刷新，屏幕显示上限而非瞬时亮度。
    Display_Update(now, color, (uint32_t)maxDuty);
}
