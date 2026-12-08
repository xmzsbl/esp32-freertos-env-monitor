// 职责：轮询低电平有效按键，保存消抖状态并生成按下事件。
// setup 调用 buttonBegin，Alarm 任务调用 buttonPressed；依赖配置中的引脚和消抖时间。
#include <Arduino.h>
#include "app_config.h"
#include "button.h"
// 内部上拉使松开时为 HIGH，按下接地时为 LOW；无参数、无返回值。
void buttonBegin() { pinMode(KEY_PIN, INPUT_PULLUP); }
// 软件消抖：轮询中未观察到电平变化且经过 DEBOUNCE_MS（当前 30ms）才承认变化。
// 长按只产生一次按下事件；轮询无法观察两次调用之间非常短的跳变。
// 无参数；返回 true 是事件而非当前电平，不在此处处理告警或消音。
bool buttonPressed() {
  // 函数内 static 只初始化一次，退出函数后仍保留值；普通局部变量则每次重建。
  // lastRaw 是上次观测的电平，stable 是已确认的电平，changedAt 是最近变化时刻。
  static bool lastRaw = HIGH;
  static bool stable = HIGH;
  static uint32_t changedAt = 0;
  // const 限制本次调用不再修改这两个快照；不是跨调用保持值的意思。
  const bool raw = digitalRead(KEY_PIN);
  const uint32_t now = millis();
  // 任一可见跳变都重新计时，而不是第一次看到 LOW 就立刻认作按下。
  if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
  // 无符号差值计算经过时间，在计时跨度适当时可跨越 millis 的计数回绕。
  // && 同时要求“不同于已确认状态”和“稳定时间足够”，没有阻塞式延时。
  if (raw != stable && uint32_t(now - changedAt) >= DEBOUNCE_MS) {
    stable = raw;
    // 释放也更新 stable，但返回 false；这样再次按下才可以产生新事件。
    return stable == LOW;
  }
  return false;
}
