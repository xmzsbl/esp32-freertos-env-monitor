#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "app_queues.h"

// 依赖 FreeRTOS 实现和公共消息定义；文件作用域 static 隐藏原始句柄，外部只能调用封装。
// 这些变量在程序运行期持续存在，不是每次调用时创建的栈上局部变量。
static QueueHandle_t sampleQueue = nullptr;
static QueueHandle_t displayQueue = nullptr;

// 启动期无参数接口：两条队列都就绪返回 true；失败回收半成品并返回 false。
bool appQueuesBegin() {
  if (sampleQueue && displayQueue) return true;
  // 创建参数分别是容量和每条消息字节数；样本缓存历史，画面只保留一个槽。
  sampleQueue = xQueueCreate(4, sizeof(Sample));
  displayQueue = xQueueCreate(1, sizeof(DisplayMessage));
  if (!sampleQueue || !displayQueue) { appQueuesEnd(); return false; }
  return true;
}
// 无返回值；必须先停止所有访问/等待队列的任务。句柄置空本身不是线程同步机制。
void appQueuesEnd() {
  if (sampleQueue) vQueueDelete(sampleQueue);
  if (displayQueue) vQueueDelete(displayQueue);
  sampleQueue = nullptr;
  displayQueue = nullptr;
}
// 声明中的 & 是引用，即原对象的别名；表达式 &sample 是取原对象地址。
// API 从该地址复制 sizeof(Sample) 字节，不是保存指向任务局部变量的指针。
// 等待 tick 数为 0：满时立即拒收新消息、保留旧消息；pdPASS 才表示成功。
// && 短路保证空句柄时不调用底层 API，统一返回 false。
bool sampleSend(const Sample &sample) {
  return sampleQueue && xQueueSend(sampleQueue, &sample, 0) == pdPASS;
}
// 非 const 引用作为输出，&sample 为复制目标地址；成功接收同时移除队首消息。
// waitMs 转为 tick，受 tick 粒度影响；有消息立即返回，否则最多阻塞到超时。
// 阻塞只挂起当前调用任务，不是整个系统停住；实际恢复运行还受调度延迟影响。
// true=收到，false=未初始化或超时；等待不是每次都固定睡满指定时间。
bool sampleReceive(Sample &sample, uint32_t waitMs) {
  return sampleQueue && xQueueReceive(sampleQueue, &sample, pdMS_TO_TICKS(waitMs)) == pdPASS;
}
// 单槽覆盖与样本拒收不同：已有旧画面也直接替换，不等待消费者腾位置。
// 只读引用作为输入，底层复制完整快照；成功返回 true，未初始化返回 false。
bool displayPublish(const DisplayMessage &message) {
  return displayQueue && xQueueOverwrite(displayQueue, &message) == pdPASS;
}
// 输出引用：有画面就复制并取走，返回 true；没有则立即返回 false，不阻塞采样任务。
bool displayReceive(DisplayMessage &message) {
  return displayQueue && xQueueReceive(displayQueue, &message, 0) == pdPASS;
}
