// 按键接口：将机械触点电平转换为一次性按下事件，不直接决定消音策略。
// setup 初始化，Alarm 任务周期轮询；实现依赖 Arduino GPIO/时钟和 app_config.h。
#pragma once
// 无参数、无返回值；设置 KEY_PIN 内部上拉，按键应把输入接到地。
void buttonBegin();
// 返回一次消抖后的按下事件，不是持续的电平；仅 Alarm 任务调用。
// 无参数；true 只出现在稳定转为按下的那次调用，释放/长按/抖动均不重复报事件。
// 必须周期调用以推进消抖；函数本身不延时，也不等待用户按键。
bool buttonPressed();
