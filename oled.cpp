// 职责：封装 SSD1306 对象生命周期及 128×64 界面绘制，不负责告警决策。
// setup 调用 oledBegin；Sensor 从消息通道取出 DisplayMessage 后调用 drawScreen。
// 依赖 SSD1306Wire 库、app_config.h 配置；与 SHT31 共用已初始化的 I2C。
#include <Arduino.h>
#include <SSD1306Wire.h>
#include "app_config.h"
#include "oled.h"

static SSD1306Wire *oled = nullptr; // 私有对象，其他模块不能直接刷屏
// static 让指针名字仅在此文件可见；nullptr 是 C++ 的空指针，不是有效设备。
// address 按值传入；返回初始化是否成功。本接口按 setup 单次调用设计。
bool oledBegin(uint8_t address) {
  if (address == 0) return false;
  // I2C 已由总线模块初始化，这里不重复初始化或改频率。
  // new 构造库对象并返回指针；-1 参数用于沿用总线引脚/频率设置，
  // GEOMETRY_128_64 指屏幕尺寸，I2C_ONE 选择对应的 I2C 控制器。
  oled = new SSD1306Wire(address, -1, -1, GEOMETRY_128_64, I2C_ONE, -1);
  // -> 通过指针调用对象方法；|| 短路保证空指针时不执行 init()。
  // 初始化失败就 delete 释放对象并置空，后续绘制会安全跳过。
  if (!oled || !oled->init()) { delete oled; oled = nullptr; return false; }
  oled->clear();
  oled->setFont(ArialMT_Plain_10);
  oled->drawString(0, 0, "Starting / WAIT");
  oled->display();
  return true;
}
// m 与头文件中的 message 是同一参数的位置，声明/定义的参数名可以不同。
// const 引用只读借用消息；没有返回值，显示失败不在这里改变采样或告警状态。
void drawScreen(const DisplayMessage &m) {
  if (oled == nullptr) return; // 没有 OLED 时，采样、串口和声音仍继续
  // 每次清空帧缓冲并重画，避免较短的新文字留下旧字符；坐标单位是像素。
  oled->clear();
  oled->setFont(ArialMT_Plain_10);
  oled->drawString(0, 0, SIMULATE_SENSOR ? "ENV MONITOR  SIM" : "ENV MONITOR  SHT31");
  // 栈上的字符数组复用于两行；snprintf 的 sizeof 上限防止越界写入。
  char line[40];
  // valid 表示测量成功，stale 表示数据过期；两者都满足要求才显示数值。
  if (m.sample.valid && !m.stale) {
    // %.1f 显示一位小数；格式中的 %% 才会输出一个字面百分号。
    snprintf(line, sizeof(line), "T: %.1f C", m.sample.temperature);
    oled->drawString(0, 15, line);
    snprintf(line, sizeof(line), "RH: %.1f %%", m.sample.humidity);
    oled->drawString(0, 29, line);
  } else {
    oled->drawString(0, 15, m.stale ? "DATA STALE" : "SENSOR ERR");
  }
  // 嵌套三目表达式先区分告警，再区分消音；BEEP 是业务状态文案，
  // 并不证明蜂鸣器实际发声，也不检查 ENABLE_BUZZER 的硬件输出开关。
  oled->drawString(0, 44, m.alarm ? (m.muted ? "ALARM - MUTED" : "ALARM - BEEP") : "NORMAL");
  oled->display(); // 前面的 drawString 只改内存，这一步才发送到屏幕
}
