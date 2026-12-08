// 职责：执行蜂鸣器开关命令并打印命令变化，不负责判定温度是否超标。
// setup 初始化，Alarm 任务控制；依赖 Arduino GPIO/tone/串口及 app_config.h。
// 日志是软件命令记录，不能代替引脚测量、接线检查或实物发声确认。
#include <Arduino.h>
#include "app_config.h"
#include "buzzer.h"
// 无参数、无返回值；先写关闭电平再设置输出方向，表达默认关闭的初始化意图。
void buzzerBegin() {
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
}
// on 是按值形参，函数内重新赋值不会修改调用者变量；无返回值。
void setBuzzer(bool on) {
  // 保存原请求用于日志；总开关关闭时，即使请求 true，实际输出命令仍为关闭。
  const bool requested = on;
  on = on && ENABLE_BUZZER;
  // static 跨调用记忆上一次有效命令；它不是从 GPIO 读回来的实际电平。
  static bool previous = false;
  if (on == previous) return; // 状态没变就不重复初始化 PWM
  previous = on;
  // 无源蜂鸣器需要交变驱动，tone 产生 2000Hz 方波，不是在此忙等振荡。
  if (PASSIVE_BUZZER) {
    if (on) tone(BUZZER_PIN, 2000);
    // 停止方波后明确拉低，避免把停止振荡误认为已经保持低电平。
    else { noTone(BUZZER_PIN); digitalWrite(BUZZER_PIN, LOW); }
  } else {
    // 有源蜂鸣器自带振荡电路；三目表达式按开关请求选择固定高/低电平。
    digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
  }
  // 诊断标记：仅记录软件已执行的输出命令，不能证明引脚电压或实物发声。
  // 只在开关变化时打印，不在每轮任务循环刷屏。
  // 此处“变化”指经过 ENABLE_BUZZER 限制后的 on；被屏蔽的请求不一定有日志。
  // %d 输出整数/布尔值，%s 输出字符串；command 说明命令，不说明实测结果。
  Serial.printf("[BUZZER] request=%d enabled=%d mode=%s pin=%d command=%s\n",
    requested, ENABLE_BUZZER, PASSIVE_BUZZER ? "passive" : "active", BUZZER_PIN,
    on ? (PASSIVE_BUZZER ? "TONE_2000HZ" : "HIGH") : "LOW");
}
