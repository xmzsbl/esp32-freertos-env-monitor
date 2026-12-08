// 职责：管理共用 Wire 总线的启动参数和地址发现，不处理设备业务数据。
// setup 初始化/扫描；运行期 Sensor 独占总线（包括 SHT31 读取和 OLED 刷新）。
// 这种单一任务所有权避免并发事务交错；本文件没有互斥量，不能任意增加调用者。
// 依赖 Arduino 串口、Wire I2C API、app_config.h 的板级引脚配置。
#include <Arduino.h>
#include <Wire.h>
#include "app_config.h"
#include "i2c_bus.h"
// address 按值传入，使用 7 位地址；返回本次探测是否成功，不等于型号识别。
bool devicePresent(uint8_t address) {
  // 不写有效载荷，只发送地址并结束事务；对端 ACK 是扫描的依据。
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

// 无参数、无返回值；setup 中调用一次，避免运行期重新配置共用总线。
void i2cBusBegin() {
  // 参数依次是数据线、时钟线和时钟频率（Hz），100000 即标准模式 100kHz。
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  // 超时单位为毫秒，用于限制总线故障时单次通信等待；不是采样周期。
  Wire.setTimeOut(50);
}
// 两个引用传出扫描结果；函数无返回值。扫描会产生多个事务，只在启动时执行。
void i2cBusScan(uint8_t &sensorAddress, uint8_t &displayAddress) {
  // 先清空，避免把调用者此前保存的值误认为本轮发现的设备。
  sensorAddress = 0;
  displayAddress = 0;
  // 依次尝试 1..126；0 不探测并用作未找到标记。此循环不是设备型号枚举。
  for (uint8_t addr = 1; addr < 127; ++addr) {
    // continue 跳过本轮余下代码，直接试下一个地址；不是退出整个函数。
    if (!devicePresent(addr)) continue;
    // %02X 把地址打印为至少两位的大写十六进制，0x 是格式串中的普通文本。
    Serial.printf("[I2C] found 0x%02X\n", addr);
    // || 是逻辑或，命中任一常用地址就归类；其他响应设备仍会打印但不保存。
    // 若同类两个地址都响应，升序扫描中后遇到的较大地址覆盖先前结果。
    if (addr == 0x3C || addr == 0x3D) displayAddress = addr;
    if (addr == 0x44 || addr == 0x45) sensorAddress = addr;
  }
}
