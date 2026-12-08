/* 电脑端业务逻辑回归：直接调用生产代码 updateAlarm，不另写一套判断。
 * 按一次完整告警周期依次推进同一个状态 s；每条 assert 都是预期结果。
 * assert 条件不成立时终止程序，不能只看程序能否编译。
 * 本文件不操作 GPIO，也不创建 FreeRTOS 任务；不属于板上 sketch 入口。
 */
#include "../alarm_logic.h"
#include <cassert>
#include <cstdio>
int main() {
  AlarmState s{}; // 初始化为无告警、未消音；后续调用通过引用修改它。
  // 参数依次为：状态、温度、样本是否有效、是否收到按下事件。
  updateAlarm(s, 27, true, false); assert(!s.alarm); // 正常温度不报警。
  updateAlarm(s, 29, true, false); assert(s.alarm && !s.muted); // 等于上限也触发。
  updateAlarm(s, 28.5f, true, false); assert(s.alarm); // 回差区间保留先前告警。
  updateAlarm(s, 30, true, true); assert(s.alarm && s.muted); // 按键只消音。
  updateAlarm(s, 31, true, false); assert(s.muted); // 松开按键后仍然保持消音。
  updateAlarm(s, 0, false, false); assert(s.alarm && s.muted); // 无效的 0℃不能解除告警。
  updateAlarm(s, 28, true, false); assert(!s.alarm && !s.muted); // 等于恢复阈值，清除两状态。
  updateAlarm(s, 29, true, false); assert(s.alarm && !s.muted); // 下一次超温可以再响。
  puts("PASS: hysteresis / mute / invalid sample / re-arm");
}
