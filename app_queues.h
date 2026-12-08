#pragma once
#include <stdint.h>
#include "app_types.h"
// 原始句柄仅存在于 cpp 内部；接口只依赖消息定义，调用者不接触底层队列 API。
// 两条通路：Sensor --Sample--> Alarm；Alarm --DisplayMessage--> Sensor/OLED。
// 无参数：两条队列就绪返回 true，分配失败会清理并返回 false。
bool appQueuesBegin();
void appQueuesEnd(); // 无参数、无返回值；仅在使用队列的任务全部停止后清理
// const Sample & 是只读引用，避免传参时复制；入队时仍会复制完整消息。
bool sampleSend(const Sample &sample); // 非阻塞：成功 true；满时拒收或未初始化则 false
// Sample & 是输出引用，成功时回写调用者对象并返回 true。
// waitMs 是空队列的最长等待毫秒数；超时或未初始化返回 false，不能把输出当成新样本。
bool sampleReceive(Sample &sample, uint32_t waitMs);
// 只读输入引用；单槽覆盖未消费旧画面，成功 true，未初始化 false，不积压历史画面。
bool displayPublish(const DisplayMessage &message);
// 输出引用；非阻塞取走画面，成功 true，队列空或未初始化 false。
bool displayReceive(DisplayMessage &message);
