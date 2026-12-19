# RGB呼吸灯

使用 KEYsKing STM32F103C8T6 学习板，用一个按键控制板载 RGB 灯。

**主分支 · V1.5**　上电全灭。每次短按 KEY2，按红、绿、蓝、全灭的顺序切换。点亮的颜色每 500 ms 翻转一次，长按不连续换色。

**下一节 · [V1.6 PWM 呼吸灯](docs/pwm.md)**　将三路 GPIO 切换为 TIM3 PWM，在保留按键换色的同时，让灯光逐渐变亮、变暗。教程提供 CubeMX 参数和可复制的代码，主分支固件仍为闪烁版。

## 硬件

| 功能 | 引脚 | V1.5 配置 |
| --- | --- | --- |
| 红色 | PB0 | 推挽输出，高电平点亮 |
| 绿色 | PA7 | 推挽输出，高电平点亮 |
| 蓝色 | PA6 | 推挽输出，高电平点亮 |
| KEY2 | PB13 | 上拉输入，按下为低电平，双边沿中断 |

[主循环](Core/Src/main.c) 使用 `HAL_GetTick()` 分别计时。中断通知按键变化，待电平稳定 20 ms 后主循环确认一次按下。闪烁时无需等待 `HAL_Delay()`，按键仍能响应。

## 编译与上板

工程由 STM32CubeMX 生成，使用 STM32CubeF1 V1.8.7。可直接在 VS Code 中打开工程根目录。命令行构建需要 CMake 3.22 或更新版本、Ninja 和 Arm GNU Toolchain，并确保 `arm-none-eabi-gcc` 在 PATH 中。

```sh
cmake --preset Debug
cmake --build --preset Debug
```

使用 ST-Link 通过 SWD 下载 `build/Debug/LGB_lamp.elf`。在其他开发板上运行前，先核对 LED 极性和按键电路。需要更改外设时，打开 [LGB_lamp.ioc](LGB_lamp.ioc)，重新生成代码并保留用户代码区。

## 第三方组件

驱动和头文件的许可条款见 [STM32 HAL](Drivers/STM32F1xx_HAL_Driver/LICENSE.txt)、[CMSIS](Drivers/CMSIS/LICENSE.txt) 和 [STM32F1 设备支持](Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt)。
