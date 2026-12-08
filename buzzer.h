// 蜂鸣器输出接口：把业务层的响/停请求映射成 GPIO 或方波命令。
// setup 初始化；Alarm 任务正常控制，启动失败停机路径也可请求关闭。
// 引脚、总使能及有源/无源模式依赖 app_config.h，实现依赖 Arduino 输出 API。
#pragma once
// 高电平驱动 NPN；有源/无源选择见 app_config.h。
// 无参数、无返回值；将输出初始化为低电平关闭状态。
void buzzerBegin();
// on 按值传入：true 请求响，false 请求停；最终还受 ENABLE_BUZZER 限制。
// 无返回值，不读取电气反馈；内部保留上次输出状态，不应由多个任务并发控制。
void setBuzzer(bool on);
