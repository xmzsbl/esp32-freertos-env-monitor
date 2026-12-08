// I2C 总线接口：统一初始化、探测 ACK、扫描两个已知类别的外设地址。
// 依赖 stdint.h 定宽整数；实现依赖 Wire 与 app_config.h 的 SDA/SCL 引脚。
#pragma once
#include <stdint.h>
// setup 初始化一次；启动任务后只有 Sensor 任务访问本总线。
// 无参数、无返回值；必须先初始化再扫描/测量/刷新 OLED。
void i2cBusBegin();
// address 为 7 位地址；true 表示本次空写事务收到成功结果，不验证设备型号。
// setup 扫描与 Sensor 中 SHT31 地址重探测使用；不是线程安全的总线锁。
bool devicePresent(uint8_t address);
// setup 调用；两个 uint8_t & 是输出引用，写入会直接改变调用者变量，无返回值。
// 未找到时输出 0；只把已知地址归类为传感器/显示屏，不读取设备身份寄存器。
void i2cBusScan(uint8_t &sensorAddress, uint8_t &displayAddress);
