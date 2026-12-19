#ifndef RGB_APP_H
#define RGB_APP_H

// 在 CubeMX 生成的外设初始化全部完成后调用一次。
void App_Init(void);

// 主循环反复调用，按各任务的时间间隔处理输入、灯光和显示。
void App_Task(void);

#endif
