#include <Arduino.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "app_tasks.h"
#include "app_config.h"
#include "app_queues.h"
#include "alarm_logic.h"
#include "sht31.h"
#include "oled.h"
#include "button.h"
#include "buzzer.h"

// 编排层依赖配置、消息接口、纯业务逻辑和驱动；不直接操作底层队列 API。
// 所有权：Sensor 独占运行期 I2C（读 SHT31、写 OLED）；Alarm 持有告警状态、轮询按键
// 并驱动蜂鸣器。两者靠复制消息通信，不共享可变 Sample 或 AlarmState 对象。
// 文件作用域 static 限制任务函数在本编译单元可见，不表示只执行一次。
// 两个入口均遵循 RTOS 的 void(void *) 签名：parameter 是创建时传入的上下文指针，
// 本例传 nullptr，故显式标记未使用；无返回值，正常运行时永久循环，不返回调用者。
// ==================== 采样任务：I2C 只有这一个运行期使用者 ====================
static void sensorTask(void *parameter) {
  (void)parameter;
  // 初始化周期基准和序号；普通局部变量属于本任务栈，因函数不退出而持续保留。
  // 它们不是 static 局部变量；如果有多个任务实例，每个实例各自持有一份。
  TickType_t lastWake = xTaskGetTickCount();
  uint32_t seq = 0;
  for (;;) {
    // 1. 组装新样本：值初始化字段，再设置序号、采样起始时间和无效数值占位。
    Sample sample{}; // 大括号值初始化各成员，避免使用未初始化字段
    sample.seq = ++seq;
    sample.timeMs = millis();
    sample.temperature = NAN;
    sample.humidity = NAN;
    if (SIMULATE_SENSOR) {
      // 模拟序列供观察告警触发/回差恢复；不访问传感器，明确标为有效。
      const float sequence[] = {27, 29, 30, 30, 28.5f, 28};
      sample.temperature = sequence[(seq - 1) % 6];
      sample.humidity = 50;
      sample.valid = true;
    } else {
      // 温湿度字段按引用作为输出；返回 bool 决定本次读数是否有效。
      sample.valid = readSht31(sample.temperature, sample.humidity);
    }
    // 2. 非阻塞发送：传的是只读引用，封装层取地址并复制完整 Sample 到队列。
    // 本轮结束后局部对象销毁也不会让已入队消息悬空；满时拒收本轮新样本。
    if (!sampleSend(sample)) {
      // 序号缺口与日志用于定位丢样；“尝试发送”不能计作“成功入队”。
      Serial.printf("[DROP] seq=%lu sample queue full\n", (unsigned long)sample.seq);
    }
    // 3. 非阻塞领取最近一张画面；Alarm 只发布状态，真正的 OLED/I2C 写入仍在这里。
    // 没有画面就不刷新；两任务异步，收到的画面不保证对应刚刚发送的样本。
    DisplayMessage message{};
    if (displayReceive(message)) drawScreen(message);
    // 4. 按上次计划唤醒点推进周期，而非每轮处理完再固定睡 SAMPLE_MS。
    // &lastWake 是取地址，RTOS 会更新这个周期基准；若本轮已超期可能不再阻塞。
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SAMPLE_MS));
  }
}

// ==================== 告警任务：按键、状态和蜂鸣器 ====================
static void alarmTask(void *parameter) {
  (void)parameter;
  // 状态仅由本任务修改；latest 缓存最近一次收到的样本，不等于“最近有效样本”。
  // haveSample 区分启动时的零初始化对象与真正收到的样本。
  AlarmState state{};
  Sample latest{};
  bool haveSample = false;
  bool previousStale = true;
  for (;;) {
    Sample incoming{};
    // 1. 空队列最多等待换算后的 10ms tick；有消息立即取出，无消息时让出 CPU。
    // 这是队列等待上限而非严格按键轮询周期，实际间隔还受调度及本轮处理耗时影响。
    const bool received = sampleReceive(incoming, 10);
    if (received) { latest = incoming; haveSample = true; }
    // 2. 无论是否收到样本都检查按键和新鲜度，避免无数据时失去消音响应。
    // 无符号时间差用于处理 millis 回绕下的短时间间隔；valid 和 stale 是不同维度。
    const bool pressed = buttonPressed();
    const bool stale = !haveSample || uint32_t(millis() - latest.timeMs) > 3500;
    // 3. 仅用新收到、有效且未过期的温度更新回差状态；失败/过期不伪装成恢复。
    // state 是可修改引用，updateAlarm 无返回值；按键仍可确认已有告警。
    updateAlarm(state, latest.temperature, received && latest.valid && !stale, pressed);
    setBuzzer(state.alarm && !state.muted);
    // 4. 有新样本、按键或新鲜度变化才发布快照并打印；不在高速空转中重复刷屏。
    if (received || pressed || stale != previousStale) {
      DisplayMessage message{latest, state.alarm, state.muted, stale};
      // 单槽覆盖保留最新画面，中间画面允许跳过；区别于样本满队列时拒收新样本。
      // 发布接口返回成功标志；此处依赖启动阶段已建好队列，未另行检查返回值。
      displayPublish(message);
      Serial.printf("[STATE] seq=%lu t_ms=%lu T=%.2f H=%.2f valid=%d stale=%d alarm=%d mute=%d key=%d\n",
        (unsigned long)latest.seq, (unsigned long)latest.timeMs,
        latest.temperature, latest.humidity, latest.valid, stale, state.alarm, state.muted, pressed);
    }
    previousStale = stale;
  }
}

// 无参数启动接口，true 表示两个任务都创建成功，不表示它们已经完成过一轮处理。
bool appTasksBegin() {
  TaskHandle_t alarmHandle = nullptr;
  // 同优先级、不绑核；ESP32 栈参数单位是字节。创建顺序不是执行顺序，
  // Alarm 一经创建就可能开始运行；调度器决定何时执行，不能靠先后创建来同步。
  // 参数依次为入口、名称、栈大小、上下文、优先级、输出句柄地址。
  // &alarmHandle 让 API 回写句柄，以便第二个任务创建失败时回收第一个任务。
  if (xTaskCreate(alarmTask, "Alarm", 4096, nullptr, 1, &alarmHandle) != pdPASS)
    return false;
  // 最后传 nullptr 表示不保存 Sensor 句柄，不代表未创建任务或传入了任务参数。
  if (xTaskCreate(sensorTask, "Sensor", 6144, nullptr, 1, nullptr) != pdPASS) {
    vTaskDelete(alarmHandle);
    return false;
  }
  return true;
}
