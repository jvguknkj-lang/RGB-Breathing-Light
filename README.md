# RGB 呼吸灯 V2.0

使用 KEYsKing STM32F103C8T6 学习板。V2.0 将 V1.8 的按键、编码器、呼吸灯和 OLED 逻辑拆分到 [App](App/) 目录，保留原来的引脚和操作方式。

- 上电全灭，最大占空比为 50%。每按一次 KEY2，依次切换到红、绿、蓝、全灭。长按只切换一次。
- 旋钮每转一档，最大占空比增加或减少 5 个百分点，范围为 10%～100%。熄灭时也可以调节。
- OLED 显示颜色、最大占空比和模式（`OFF` 或 `BREATH`）。只在内容变化时刷新，两次状态刷新至少间隔 100 ms。上电时未检测到屏幕，按键和旋钮仍可使用。

## 硬件

| 功能 | 引脚 | V2.0 配置 |
| --- | --- | --- |
| 红色 | PB0 | TIM3_CH3，PWM |
| 绿色 | PA7 | TIM3_CH2，PWM |
| 蓝色 | PA6 | TIM3_CH1，PWM |
| KEY2 | PB13 | 上拉输入，按下为低电平，双边沿中断 |
| 编码器 A、B 相 | PA8、PA9 | TIM1_CH1、TIM1_CH2，每 4 个计数为一档 |
| OLED | PB6、PB7 | I2C1 的 SCL、SDA，400 kHz |

## 从一次按键看程序流程

[main.c](Core/Src/main.c) 完成硬件初始化后调用一次 `App_Init()`，随后在主循环里反复调用 `App_Task()`。

1. 按下 KEY2 后，外部中断在 [key.c](App/key.c) 中设置标志。主循环收到通知后开始计时，若又有边沿则重新计时。电平稳定 20 ms 后，只有从高变低才算按下一次。
2. [app.c](App/app.c) 选择下一个颜色，调用 `Lamp_Restart()`，让新颜色从零亮度开始。
3. 每隔 10 ms，应用读取 [encoder.c](App/encoder.c) 返回的档数，调整亮度上限，再调用 [lamp.c](App/lamp.c) 输出 PWM。PWM 频率为 1 kHz，一轮呼吸共 200 步，约 2 秒。
4. [display.c](App/display.c) 将当前颜色和亮度上限与上次显示的值比较。呼吸过程中的明暗变化不会触发刷屏。

## 新功能改在哪里

| 想做的改动 | 修改位置 |
| --- | --- |
| 修改初始亮度、每档增量或上下限 | `App/app.c` 的 `DUTY_INITIAL`、`DUTY_STEP`、`DUTY_MIN`、`DUTY_MAX` |
| 增加长按或双击 | 在 `App/key.c` 识别按键动作，在 `App/app.c` 决定动作对应的功能 |
| 更换每档计数不同的编码器 | `App/encoder.c` 的 `COUNTS_PER_STEP` |
| 修改呼吸速度，保持旋钮采样间隔不变 | `App/lamp.c` 的 `RISE_STEPS`，增大时呼吸变慢 |
| 添加颜色 | 在 `App/lamp.h` 的 `LAMP_COLOR_COUNT` 前添加枚举，在 `App/lamp.c` 设置三路输出，在 `App/display.c` 添加名称 |
| 增加常亮模式 | 在 `App/app.c` 保存模式，传给灯光和显示模块，并将模式纳入显示变化判断 |
| 新增独立模块 | 在 `App/` 添加源文件和头文件，将源文件加入根目录 `CMakeLists.txt` 的 `target_sources`，在 `App/app.c` 中调用 |

关于 PWM 原理和 CubeMX 参数，可阅读 [V1.6 PWM 呼吸灯教程](docs/pwm.md)。当前工程已配置好 TIM3。

## 编译与上板

工程由 STM32CubeMX 生成，使用 STM32CubeF1 V1.8.7。可直接在 VS Code 中打开工程根目录。命令行构建需要 CMake 3.22 或更新版本、Ninja 和 Arm GNU Toolchain，并确保 `arm-none-eabi-gcc` 在 PATH 中。

```sh
cmake --preset Debug
cmake --build --preset Debug
```

使用 ST-Link 通过 SWD 下载 `build/Debug/LGB_lamp.elf`。在其他开发板上运行前，先核对 LED 极性和按键电路。需要更改外设时，打开 [LGB_lamp.ioc](LGB_lamp.ioc)，重新生成代码并保留用户代码区。

## 第三方组件

驱动和头文件的许可条款见 [STM32 HAL](Drivers/STM32F1xx_HAL_Driver/LICENSE.txt)、[CMSIS](Drivers/CMSIS/LICENSE.txt) 和 [STM32F1 设备支持](Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt)。
