// OLED 显示接口：setup 初始化，Sensor 任务根据显示消息刷新界面。
// 依赖 app_types.h 的 DisplayMessage；SSD1306 库对象仅存在于实现文件。
#pragma once
#include <stdint.h>
#include "app_types.h"
// 地址由扫描取得；初始化失败返回 false，其他功能可继续。
// address 为 7 位地址，0 表示未发现；应在总线已初始化后调用一次。
// true 表示库初始化成功且已发送启动画面，不是对屏幕实际亮起的检测。
bool oledBegin(uint8_t address);
// message 是只读引用：避免复制整个结构体，也禁止经此参数修改消息。
// 只消费现成的采样/告警状态，不计算阈值；无返回值，未初始化时直接跳过。
// 运行期仅 Sensor 调用，避免与 SHT31 并发访问同一条 I2C 总线。
void drawScreen(const DisplayMessage &message);
