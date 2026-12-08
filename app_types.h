#pragma once
#include <stdint.h>
// 任务通信的数据契约：队列层和任务层共用，不依赖 GPIO 或 RTOS API。
// 消息只含值，没有指向局部变量的指针。队列按 sizeof 复制完整结构体，
// 接收方获得独立副本，发送方可复用局部变量；若以后加入指针，只会复制地址，
// 不会复制指向的数据，必须重新考虑被指向对象的生命周期。
struct Sample {
  uint32_t seq;       // 样本序号：根据它追踪一条数据的去向
  uint32_t timeMs;    // 本次开始采样的时间，不是串口接收到的时间
  float temperature; // 摄氏度；是否可用于判断还要检查 valid 和新鲜度
  float humidity;    // 相对湿度，单位 %RH，与温度属于同次采样
  bool valid;        // 真实模式表示采集检查通过；模拟模式由任务明确设为 true
};
// Alarm 产生完整画面快照，Sensor 接收后驱动 OLED；显示层不重新推导告警。
struct DisplayMessage {
  Sample sample;     // 嵌入样本值，而不是借用另一个任务的样本地址
  bool alarm;        // 告警状态，不等于蜂鸣器一定正在响
  bool muted;        // 当前告警已确认消音，不表示温度恢复正常
  bool stale;        // 很久没有新样本时，不能继续冒充最新读数
};
