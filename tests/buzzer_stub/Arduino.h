// Arduino 接口的电脑测试替身：只记录函数调用，不模拟真实电路。
// 此文件位于 tests 下，不是开发板使用的 Arduino 库，不应复制到工程根目录。
#pragma once // 一个编译单元内只包含一次，避免重复定义。
#include <string>
#include <cstdio>
// 测试用符号常量：只需让测试与驱动理解一致，不宣称等于芯片寄存器值。
#define LOW 0
#define HIGH 1
#define OUTPUT 3
// extern 仅声明变量存在；实际存储由 test_buzzer.cpp 定义。
extern int testPin, testLevel, testMode, testWrites;
extern std::string testLog;
// inline 允许这些短函数放在头文件被多个编译单元使用。
// pin 是引脚号，level 是目标电平；递增次数供“重复调用不重复输出”断言使用。
inline void digitalWrite(int pin, int level) { testPin=pin; testLevel=level; ++testWrites; }
// 记录方向配置，不操作真实 GPIO。
inline void pinMode(int pin, int mode) { testPin=pin; testMode=mode; }
// 为无源分支提供链接所需的空接口；本测试不验证 PWM 频率或音调。
inline void tone(int, unsigned int) {}
inline void noTone(int) {}
// 替代全局 Serial 对象：把格式化日志保存在字符串中供断言检查。
struct TestSerial {
  // 可变参数模板接收不同类型/数量的参数；args... 将参数展开给 snprintf。
  template<typename... Args> void printf(const char *fmt, Args... args) {
    char buf[256]; std::snprintf(buf, sizeof(buf), fmt, args...); testLog += buf;
  }
};
extern TestSerial Serial;
