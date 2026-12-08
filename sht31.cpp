// 职责：直接按 SHT31 协议发送单次测量命令、核对 CRC、换算物理量。
// setup 调用 sht31Begin；运行期 readSht31 只由 Sensor 调用，与 OLED 串行用总线。
// 依赖 Arduino/FreeRTOS 延时、Wire 的 I2C、math.h 数值检查及总线探测接口。
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "sht31.h"
#include "i2c_bus.h"

static uint8_t shtAddress = 0; // 私有设备地址
// 文件作用域 static 限制名字只在本 .cpp 可见，不等同于线程锁。
// address 按值传入，保存后供后续采样使用；本函数没有硬件访问和返回值。
void sht31Begin(uint8_t address) { shtAddress = address; }
// SHT31 每两个数据字节后有一个 CRC；多项式 0x31，初值 0xFF。
// bytes 指向待校验的字节，const 表示不修改其内容；length 是字节数。
// 返回计算出的 8 位 CRC，由调用者与设备附带的 CRC 比较；不负责读总线。
static uint8_t shtCrc(const uint8_t *bytes, size_t length) {
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < length; ++i) {
    // ^= 是按位异或后赋值；先混入一个字节，再逐位推进 CRC 寄存器。
    crc ^= bytes[i];
    for (int bit = 0; bit < 8; ++bit) {
      // & 0x80 检查最高位；条件 ? A : B 二选一，移位后按需异或多项式。
      // uint8_t(...) 是 C++ 显式类型转换，只保留 8 位结果。
      crc = (crc & 0x80) ? uint8_t((crc << 1) ^ 0x31) : uint8_t(crc << 1);
    }
  }
  return crc;
}

// 两个引用是输出参数；true 才允许业务层使用摄氏度/%RH，不在驱动里判断告警。
bool readSht31(float &temperature, float &humidity) {
  // 如果设备此前不存在，每次采样尝试重新发现；不需要重启程序。
  if (shtAddress == 0) {
    if (devicePresent(0x44)) shtAddress = 0x44;
    else if (devicePresent(0x45)) shtAddress = 0x45;
    else return false;
  }
  // beginTransmission/write 先准备发送缓冲，endTransmission 才提交事务。
  Wire.beginTransmission(shtAddress);
  Wire.write(0x24); // 单次高重复性测量，无时钟拉伸
  Wire.write(0x00);
  // 返回 0 表示发送成功；发送失败清空缓存地址，让下一次采样重新探测。
  if (Wire.endTransmission() != 0) {
    shtAddress = 0;
    return false;
  }
  vTaskDelay(pdMS_TO_TICKS(20)); // 等待转换；阻塞当前任务，不占 CPU 忙等
  // 数据格式：[温度高字节, 低字节, CRC, 湿度高字节, 低字节, CRC]。
  // 读不满 6 字节立即失败；此路径与 CRC 失败路径不会清空已保存地址。
  if (Wire.requestFrom(shtAddress, uint8_t(6)) != 6) return false;
  uint8_t bytes[6];
  for (int i = 0; i < 6; ++i) bytes[i] = Wire.read();
  // 数组传参会转为首元素指针，bytes + 3 指向湿度段；|| 表示任一校验失败。
  if (shtCrc(bytes, 2) != bytes[2] || shtCrc(bytes + 3, 2) != bytes[5]) return false;
  // 先扩成 16 位再左移，把高低字节用按位或 | 拼成原始无符号读数。
  uint16_t rawT = (uint16_t(bytes[0]) << 8) | bytes[1];
  uint16_t rawH = (uint16_t(bytes[3]) << 8) | bytes[4];
  // 按芯片公式线性换算；数字后的 f 指定 float，避免写成整数除法。
  temperature = -45.0f + 175.0f * rawT / 65535.0f;
  humidity = 100.0f * rawH / 65535.0f;
  // isfinite 排除 NaN/无穷大；这不是业务阈值检查，也不是额外限幅。
  // 此处已写入输出变量；前面的提前 return 则不会更新它们。
  return isfinite(temperature) && isfinite(humidity);
}
