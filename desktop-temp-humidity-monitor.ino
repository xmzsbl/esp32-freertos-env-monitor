/* Arduino 入口：硬件初始化 → 队列初始化 → 启动任务。
 * 每个硬件的实现见对应 .cpp；引脚与周期见 app_config.h。
 * 依赖关系：入口调用驱动初始化、队列管理、任务启动；业务循环在 app_tasks.cpp。
 * 初始化期由 setup 使用 I2C；启动任务后交给 Sensor 独占，避免争用总线。
 */
#include <Arduino.h>
#include "i2c_bus.h"
#include "sht31.h"
#include "oled.h"
#include "button.h"
#include "buzzer.h"
#include "app_queues.h"
#include "app_tasks.h"

// reason 是只读字符串指针；关闭蜂鸣器、报告原因后持续休眠，不再返回。
// void 表示无返回值。文件作用域 static 让函数仅在本编译单元可见，
// 不是“只执行一次”，也不同于函数内 static 局部变量跨调用保值的含义。
static void stopWithError(const char *reason) {
  setBuzzer(false);
  Serial.println(reason);
  for (;;) delay(1000);
}

// Arduino 调用的启动入口，无参数、无返回值。
void setup() {
  // 1. 准备串口和 GPIO，短暂等待后报告启动。
  Serial.begin(115200);
  buzzerBegin();
  buttonBegin();
  delay(300);
  Serial.println("\n[BOOT] warning v1 modular - ESP32-S3 / FreeRTOS");
  // 2. 先启用总线再扫描地址，随后初始化传感器和显示。
  // 扫描函数通过引用回写地址变量；调用处直接传变量，不需要写 &。
  i2cBusBegin();
  uint8_t sensorAddress = 0;
  uint8_t displayAddress = 0;
  i2cBusScan(sensorAddress, displayAddress);
  sht31Begin(sensorAddress);
  if (!oledBegin(displayAddress))
    Serial.println("[WARN] OLED unavailable; serial mode continues");
  if (!sensorAddress)
    Serial.println("[WARN] SHT31 not found; retry each sample");
  // 3. 队列必须先于任务建立：任务创建成功后就可能运行，不必等 setup 返回。
  if (!appQueuesBegin()) stopWithError("[FATAL] queue allocation failed");
  if (!appTasksBegin()) {
    // 任务启动函数已回收本轮创建的任务，这时才能清理它们依赖的队列。
    appQueuesEnd();
    stopWithError("[FATAL] task allocation failed");
  }
}

// 框架反复调用的空闲入口，无参数、无返回值；休眠让出 CPU。
void loop() {
  delay(1000); // 工作交给任务，不在这里重复访问硬件。
}
