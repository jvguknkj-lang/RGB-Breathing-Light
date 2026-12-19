# V1.6 · 用 TIM3 做 RGB 呼吸灯

保留 KEY2 的换色顺序和消抖逻辑，把每 500 ms 翻转一次电平改成每 10 ms 调一次亮度。按一次 KEY2 后，红灯会用约 1 秒渐亮、1 秒渐暗，循环往复。再按依次切换到绿、蓝、全灭。

## 在 CubeMX 配置三路 PWM

打开 `LGB_lamp.ioc`，保留现有 8 MHz HSI 和 PB13 的上拉、双边沿 EXTI 配置。先把 PA6、PA7、PB0 原来的 GPIO 输出改为 Reset_State，释放引脚。在 **Timers → TIM3** 中选择以下设置。

| 配置项 | 值 |
| --- | --- |
| Clock Source | Internal Clock |
| Channel 1 / 2 / 3 | 各选 PWM Generation CH1 / CH2 / CH3 |
| Prescaler (PSC) | 79 |
| Counter Mode | Up |
| Counter Period (ARR) | 99 |
| 三个通道的 PWM Mode / Pulse / Polarity | PWM mode 1 / 0 / High |

在 Pinout 中确认 **PA6 → CH1 蓝、PA7 → CH2 绿、PB0 → CH3 红**。使用 TIM3 默认映射。保持 KEY2 标签不变，无需开启 TIM3 中断。

在 Clock Configuration 中检查 APB1 Timer clocks 为 8 MHz。计数器先把 8 MHz 除以 80，每数 100 次产生一个 PWM 周期，频率为 1 kHz。每个周期 1 ms，比较值为 25 时，高电平持续 0.25 ms。比较值从 0 到 100 对应 0% 到 100% 占空比。

## 生成代码并替换主循环

生成代码，确认 `main.c` 中已有 `#include "tim.h"` 和 `MX_TIM3_Init();`，且初始化位于 `USER CODE BEGIN 2` 前面。保留原来的 `keyChanged` 变量和文件底部的 `HAL_GPIO_EXTI_Callback`。如果强制分配引脚导致 KEY2 名称变化，先恢复标签并重新生成。

将 `main.c` 中从 `/* USER CODE BEGIN 2 */` 到 `/* USER CODE END 3 */` 的内容连同标记替换为下方代码。保留其后结束 `main()` 的右花括号。

```c
/* USER CODE BEGIN 2 */
uint8_t color = 0;
uint8_t debouncing = 0;
uint32_t keyTime = 0;
uint32_t stepTime = 0;
uint32_t phase = 0;
GPIO_PinState lastKey = HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);

if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK ||
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK ||
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK)
{
    Error_Handler();
}
/* USER CODE END 2 */

/* USER CODE BEGIN WHILE */
while (1)
{
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
    uint32_t now = HAL_GetTick();

    if (keyChanged)
    {
        keyChanged = 0;
        keyTime = now;
        debouncing = 1;
    }

    if (debouncing && now - keyTime >= 20U)
    {
        GPIO_PinState key = HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);
        if (!keyChanged)
        {
            debouncing = 0;
            if (lastKey == GPIO_PIN_SET && key == GPIO_PIN_RESET)
            {
                color = (color + 1U) % 4U;
                phase = 0;
            }
            lastKey = key;
        }
    }

    // 每 10 ms 更新一次亮度，200 步完成一次呼吸
    if (now - stepTime >= 10U)
    {
        stepTime = now;
        uint32_t duty = (phase <= 100U) ? phase : 200U - phase;
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, color == 1 ? duty : 0);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, color == 2 ? duty : 0);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, color == 3 ? duty : 0);
        phase = (phase + 1U) % 200U;
    }
}
/* USER CODE END 3 */
```

## 上板检查

1. 上电应当全灭。短按 KEY2，红灯逐渐变亮再变暗。按住 3 秒，颜色应保持不变。
2. 在渐亮过程中再按一次，绿色通道从暗处开始呼吸，红色通道熄灭。继续按两次，依次变蓝、全灭。
3. 想让呼吸慢一倍，把 `now - stepTime >= 10U` 中的 `10U` 改成 `20U`，PWM 频率保持 1 kHz。

若颜色顺序不对，先核对通道映射。若灯一直不亮，在调试器中观察 `color` 和 `htim3.Instance->CCR3`。红色模式下，前者应为 1，后者会在 0 到 100 之间变化。
