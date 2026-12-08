/* 电脑端蜂鸣器接口测试：链接真实 buzzer.cpp，而不是复制驱动实现。
 * 编译时 -I tests/buzzer_stub 让 Arduino.h 指向测试替身。
 * 覆盖当前默认配置：GPIO7、有源、声音开启；不能证明实物电平或发声。
 */
#include "Arduino.h"
#include "../buzzer.h"
#include <cassert>
// 替身函数把最近使用的引脚、电平、模式及写入次数记录在这些变量中。
int testPin=-1, testLevel=-1, testMode=-1, testWrites=0;
std::string testLog; // 收集 Serial.printf 的文本，不访问真实串口。
TestSerial Serial;  // 对应测试头文件中的 extern 声明：这里才创建对象。
int main() {
  // 1. 初始化后应处于输出模式且关闭声音。
  buzzerBegin();
  assert(testPin==7 && testLevel==LOW && testMode==OUTPUT);
  // 2. 第一次请求响：实际驱动必须调用 GPIO 高电平输出。
  setBuzzer(true);
  assert(testPin==7 && testLevel==HIGH);
  // 3. 连续请求相同状态：不会重复操作输出。
  int writes=testWrites;
  setBuzzer(true);
  assert(testWrites==writes);
  // 4. 关闭后再开启：验证 HIGH → LOW → HIGH 的命令序列。
  setBuzzer(false);
  assert(testLevel==LOW);
  setBuzzer(true);
  assert(testLevel==HIGH);
  puts("PASS: real buzzer.cpp issues GPIO7 HIGH / LOW / HIGH");
  fflush(stdout); // 立即输出，后面的断言失败也不会隐藏已通过的检查。
  // find 返回 npos 表示未找到；这里要求开、关两种诊断消息都确实产生。
  assert(testLog.find("[BUZZER] request=1 enabled=1 mode=active pin=7 command=HIGH")!=std::string::npos);
  assert(testLog.find("[BUZZER] request=0 enabled=1 mode=active pin=7 command=LOW")!=std::string::npos);
  puts("PASS: output command diagnostics (not physical feedback)");
}
