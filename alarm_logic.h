#pragma once

// 纯业务逻辑：没有 Arduino / GPIO 依赖，电脑上也能测试。
// 任务层持有状态并调用这里，再把结果交给蜂鸣器驱动；本模块不碰队列和硬件。
// 两个阈值之间保留原状态，避免在阈值附近反复鸣叫（回差/迟滞）。
// 文件作用域 static 表示各编译单元内部链接，const 表示阈值不可修改。
static const float ALARM_ON_C = 29.0f;
static const float ALARM_OFF_C = 28.0f;
struct AlarmState {
  bool alarm = false;  // true：当前处于超温告警期间
  bool muted = false; // true：用户已确认本次告警，只消音、不解除告警
};

// 参数：s 为可修改引用，直接回写调用者的状态；temperature 是本次温度值；
// valid 表示本轮是否允许用温度更新状态；pressed 表示本轮发生有效按键事件。
// 任务层只在收到有效且未过期的新样本时传 valid=true，避免把旧读数反复当新样本。
// 返回 void：结果经 s 输出。inline 允许本头文件的函数定义被多个编译单元包含，
// 不保证编译器一定展开函数，也不等于 static 的内部链接含义。
inline void updateAlarm(AlarmState &s, float temperature, bool valid, bool pressed) {
  // 1. 有效温度才参与回差判断；无效读数保留已有告警与消音状态。
  if (valid) { // 读数失败不能当成温度降到 0 度，也不能清除原告警
    if (!s.alarm && temperature >= ALARM_ON_C) {
      s.alarm = true;
      s.muted = false;
    } else if (s.alarm && temperature <= ALARM_OFF_C) {
      s.alarm = false;
      s.muted = false; // 环境恢复，下一次超温允许重新响
    }
  }
  // 2. 温度处理后再确认按键，只消音仍存在的告警；不改变 alarm 本身。
  // 即使本轮温度无效，已有告警也能消音；同轮刚触发的告警也允许被确认。
  if (pressed && s.alarm) {
    s.muted = true;
  }
}
