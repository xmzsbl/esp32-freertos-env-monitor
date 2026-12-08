#pragma once
#include <stdint.h>
// 全项目统一的引脚/周期配置入口，只依赖标准整数类型，不依赖具体驱动。
// #pragma once 防止同一编译单元重复包含；文件作用域 static 表示内部链接，
// 各包含者有自己的常量定义，并非共享可变对象。const 禁止修改值。
// 此处 static 不是任务同步，也不是“函数只执行一次”；引脚数值是 GPIO 编号。
static const int SDA_PIN = 4;
static const int SCL_PIN = 5;
static const int KEY_PIN = 6;
static const int BUZZER_PIN = 7; // 接 NPN 的限流基极电阻，不是直接带大电流蜂鸣器
static const bool PASSIVE_BUZZER = false; // 无源蜂鸣器改 true，使用 tone() 产生方波
static const bool ENABLE_BUZZER = true;   // 不想响时改 false
static const bool SIMULATE_SENSOR = false; // true：模拟温度，屏幕显示 SIM
static const uint32_t SAMPLE_MS = 1000; // 采样周期，毫秒；任务中转换为 RTOS tick
static const uint32_t DEBOUNCE_MS = 30; // 按键去抖时间，区别于告警任务的队列等待时间
