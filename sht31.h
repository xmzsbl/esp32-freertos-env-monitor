// SHT31 驱动接口：setup 保存地址，Sensor 任务取得一次温湿度测量。
// 依赖 stdint.h 的定宽整数；Wire 通信、CRC 和换算细节隐藏在 .cpp 中。
// pragma once 防止同一编译单元重复包含；这里只声明接口，不创建任务。
#pragma once
#include <stdint.h>
// 记录扫描地址；0 表示尚未找到，readSht31 会重试。
// address 是 7 位 I2C 地址（通常 0x44/0x45），不是左移后的读写地址。
// 本函数仅保存地址，不访问硬件，无返回值；总线应由总线模块预先初始化。
void sht31Begin(uint8_t address);
// 输出参数：返回 true 时温湿度有效。只由 Sensor 任务调用。
// temperature 单位为摄氏度，humidity 单位为 %RH。float & 是 C++ 引用：
// 修改形参就修改调用者变量，调用处不必像 C 指针参数那样写取地址符。
// false 表示探测/通信/校验/数值检查失败，不能把输出当成本次有效值。
bool readSht31(float &temperature, float &humidity);
