# ESP32-S3 温湿度监测与声音告警器

基于 **Arduino + FreeRTOS** 的面包板学习项目：SHT31 采集温湿度，SSD1306 OLED 显示状态，NPN 驱动蜂鸣器进行超温提示，独立按键用于本次告警消音。

项目重点是 **任务协作、队列通信、告警状态机和模块化驱动**，不是简单地在 `loop()` 中轮询全部外设。源码提供中文注释，适合从 C 语言过渡到 Arduino C++ 与 FreeRTOS。

## 功能与状态

- 每秒采集一次温湿度，校验 SHT31 数据 CRC。
- 温度 **≥29℃** 触发告警，**≤28℃** 恢复，中间区间保留原状态，避免阈值附近反复开关。
- 按键消音当前一次告警；持续高温保持消音，恢复后下一次超温重新鸣叫。
- OLED 显示温湿度，以及 `NORMAL`、`ALARM - BEEP`、`ALARM - MUTED` 等状态。
- 区分采样失败 `SENSOR ERR` 与数据过期 `DATA STALE`；超过 3.5 秒没有更新时判定过期。
- 串口输出样本序号、时间、数据有效性、告警状态及蜂鸣器命令，便于定位问题。

当前版本不包含 Wi-Fi、云平台、数据持久化或板载 RGB 控制。

## 硬件与接线

| 部件/接口 | 默认配置 |
|---|---|
| 主控 | ESP32-S3 开发板 |
| 温湿度传感器 | SHT31，探测地址 `0x44` / `0x45` |
| 屏幕 | SSD1306、128×64，探测地址 `0x3C` / `0x3D` |
| 共用 I²C SDA / SCL | GPIO4 / GPIO5 |
| 独立机械按键 | GPIO6 与 GND，内部上拉，30ms 软件消抖 |
| 蜂鸣器控制 | GPIO7 → 基极限流电阻 → NPN；高电平导通 |
| 传感器与屏幕供电 | 支持 3.3V 的模块接 3V3；所有 GND 共地 |

- 蜂鸣器默认按**有源蜂鸣器**驱动；无源型号需在 `app_config.h` 设置 `PASSIVE_BUZZER=true`，使用 2kHz 方波。
- NPN 的基极、集电极、发射极及蜂鸣器额定供电须按实物资料确认。GPIO 只接驱动输入，不能直接带大电流负载；适当的基极下拉用于约束复位期间状态。
- 接线或调整面包板前先断电。普通四脚按键要确认内部导通关系，不能只按外观判断。
- SH1106 不等同于 SSD1306，不能只凭 I²C 地址认定兼容。
- Flash、PSRAM 和 USB 选项按实际模组和开发板配置，不直接套用其他板子的参数。

## 编译与运行

### 依赖环境

| 依赖 | 已验证版本/配置 |
|---|---|
| Espressif Arduino-ESP32 | `2.0.16` |
| 目标板 FQBN | `esp32:esp32:esp32s3` |
| ThingPulse OLED 库 | `ESP8266 and ESP32 OLED driver for SSD1306 displays`，`4.4.0` |
| Arduino Wire、FreeRTOS | ESP32 板包自带 |
| SHT31 驱动 | 工程内实现，无需额外 SHT31 库 |

通过 Arduino IDE 的开发板管理器和库管理器安装对应依赖。板包参考 [Arduino-ESP32 文档](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)，OLED 库参考 [ThingPulse 仓库](https://github.com/ThingPulse/esp8266-oled-ssd1306)。其他版本未在本项目中验证。

### Arduino IDE

1. 下载或克隆工程后，确保 sketch 文件夹名为 **`desktop-temp-humidity-monitor`**，且内部包含 `desktop-temp-humidity-monitor.ino` 和全部根目录 `.h/.cpp` 文件。若仓库下载后名称带 `-main` 等后缀，将包含主程序的文件夹改名为 `desktop-temp-humidity-monitor`。
2. 打开 `desktop-temp-humidity-monitor.ino`，选择对应的 ESP32-S3 板型和实际串口；Flash/PSRAM、USB CDC 设置与模组和所用 USB 接口匹配。
3. 核对 `app_config.h` 中引脚、蜂鸣器类型和开关，点击“验证”，再手动上传。
4. 打开 **115200** 波特率串口监视器，检查 `[BOOT]`、`[I2C]` 和 `[STATE]`。
5. 先观察正常采样与显示，再测试超温 → 消音 → 降温恢复 → 再次超温鸣叫。

必须保留整个工程，不能只复制 `.ino`。修改源码或配置后需要重新编译、上传，单纯保存文件不会改变板上固件。

### Arduino CLI（可选）

依赖已安装且 `arduino-cli` 可用时，在 `desktop-temp-humidity-monitor` 目录中执行：

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3 .
```

该命令只编译、不上传。最近一次目标编译结果：Flash **297149 bytes**，静态 RAM **19160 bytes**；这是上述通用编译配置的结果，不是模组实际存储容量。

## 模块划分与代码联系

`.h` 声明可调用的接口，`.cpp` 实现内部逻辑；本工程采用函数接口，不额外引入类继承。

| 文件 | 职责与依赖 |
|---|---|
| `desktop-temp-humidity-monitor.ino` | 启动入口：初始化硬件、队列、任务；处理启动失败 |
| `app_config.h` | 引脚、蜂鸣器类型、模拟采样开关、采样周期和消抖时间 |
| `app_types.h` | 各模块共用的 `Sample`、`DisplayMessage` 消息结构 |
| `i2c_bus.h/.cpp` | 基于 `Wire` 初始化总线、扫描和探测设备 |
| `sht31.h/.cpp` | 通过总线探测和 `Wire` 发出测量命令，检查 CRC 并换算读数 |
| `oled.h/.cpp` | 使用 ThingPulse 库；根据显示消息绘制画面，不自行判断告警 |
| `button.h/.cpp` | GPIO 轮询与消抖；生成一次按下事件，不直接修改告警 |
| `buzzer.h/.cpp` | 执行声音开关命令；保存上次输出状态，避免重复设置 PWM |
| `app_queues.h/.cpp` | 封装队列创建、释放、发送、接收和覆盖；原始句柄仅在实现文件可见 |
| `app_tasks.h/.cpp` | 编排采样和告警流程，连接硬件模块、队列与业务逻辑 |
| `alarm_logic.h` | 无 Arduino 依赖的回差与消音判断；可在电脑上独立测试 |
| `tests/` | 电脑端逻辑、驱动接口和结构回归测试 |

### 1. 启动调用链

```text
setup() [desktop-temp-humidity-monitor.ino]
├─ buzzerBegin() / buttonBegin()       → 初始化输出和按键
├─ i2cBusBegin() / i2cBusScan()         → 初始化共用总线，取得设备地址
├─ sht31Begin(sensorAddress)           → 保存传感器地址
├─ oledBegin(displayAddress)           → 初始化屏幕，显示 WAIT
├─ appQueuesBegin()                    → 创建样本队列与显示队列
└─ appTasksBegin()                     → 创建 Alarm 和 Sensor 任务

loop() 只进行延时，不重复操作硬件。
```

队列分配失败时进入错误处理。Sensor 任务创建失败时删除已创建的 Alarm 任务，随后释放队列并关闭声音。**任务创建顺序不等于执行顺序**，运行时调度由 FreeRTOS 决定。

### 2. 运行数据流

```mermaid
flowchart LR
    SHT[SHT31] -->|readSht31| S[Sensor 任务]
    S -->|sampleSend| SQ[样本队列：4 项]
    SQ -->|sampleReceive| A[Alarm 任务]
    K[按键模块] -->|buttonPressed| A
    A -->|updateAlarm| L[告警状态逻辑]
    A -->|setBuzzer| B[蜂鸣器模块]
    A -->|displayPublish| DQ[显示队列：1 项]
    DQ -->|displayReceive| S
    S -->|drawScreen| O[OLED]
```

- **Sensor 任务**：读数 → 组装样本 → 入队 → 获取最新显示消息 → 刷屏 → `vTaskDelayUntil()` 等待下一采样周期。
- **Alarm 任务**：接收样本 → 检查按键和数据新鲜度 → 更新告警状态 → 控制声音 → 发布画面并打印日志。
- 运行期 **Sensor 独占 I²C**，SHT31 与 OLED 串行访问同一总线。独立封装硬件不等于每个硬件必须创建独立任务。
- **Alarm 独占告警状态**。两个任务通过队列复制消息，不直接跨任务读写同一份业务状态。
- `readSht31()` 通过引用写回温湿度；`updateAlarm()` 通过引用修改 Alarm 任务持有的 `AlarmState`，不返回一份新状态。

### 3. 消息与队列接口

`Sample` 包含序号、采样起始时间、温度、湿度、有效标志。`DisplayMessage` 包含一份样本和 `alarm`、`muted`、`stale` 状态。

| 通路 | 接口 | 行为 |
|---|---|---|
| Sensor → Alarm | `sampleSend()` | 非阻塞发送；满时拒收新样本，任务打印 `[DROP]` |
| Sensor → Alarm | `sampleReceive(..., 10)` | 有消息立即取出；空队列等待上限按 10ms 换算为 tick，实际恢复运行还受调度影响 |
| Alarm → Sensor | `displayPublish()` | 单槽覆盖，保留最新画面，不积压历史画面 |
| Alarm → Sensor | `displayReceive()` | 非阻塞接收；有消息才刷新 OLED |

队列复制整个结构体，不保存指向局部变量的指针。发送失败与画面覆盖是两种不同语义，不能混为采样丢包。Sensor 发送样本后立即尝试取画面，两任务异步运行，因此屏幕可能比声音或串口晚约一轮。

### 4. 一次告警如何贯穿模块

有效温度达到 29℃ → Sensor 发送 `Sample` → Alarm 收到新鲜样本 → `updateAlarm()` 置 `alarm=true` → `setBuzzer(alarm && !muted)` 发出声音命令 → 发布显示消息 → Sensor 调用 OLED 显示 `ALARM - BEEP`。

按键事件将本次告警置为消音，告警本身仍然保留；有效温度降至 28℃及以下才清除告警和消音状态，使下一次超温可以重新鸣叫。

## 配置与阅读导航

| 修改目标 | 位置 |
|---|---|
| 引脚、声音开关、蜂鸣器类型、模拟采样、周期 | `app_config.h` |
| 告警阈值、恢复阈值、消音规则 | `alarm_logic.h` |
| 任务流程、优先级、栈大小、数据过期时长 | `app_tasks.cpp` |
| 队列容量、等待和覆盖方式 | `app_queues.cpp`；覆盖式显示队列容量须保持 1 |
| 屏幕文字与布局 | `oled.cpp` 的 `drawScreen()` |
| 按键消抖算法 | `button.cpp` |
| 蜂鸣器输出和诊断日志 | `buzzer.cpp` |

推荐阅读顺序：`desktop-temp-humidity-monitor.ino` → `app_types.h` → `app_tasks.cpp` → `app_queues.cpp` → `alarm_logic.h` → 各硬件模块。

`SIMULATE_SENSOR=true` 可循环输出 27、29、30、30、28.5、28℃，屏幕标记 SIM。模拟用于观察逻辑，不能当作真实传感器验证；实物采样应设置为 false。

## 日志与排查

| 标记/字段 | 含义 |
|---|---|
| `[BOOT]` / `[I2C]` | 固件启动标记 / 有应答的 I²C 地址 |
| `seq` / `t_ms` | 样本序号 / 开始采样的时间，不是串口接收时间 |
| `T` / `H` | 摄氏温度 / 相对湿度 |
| `valid` / `stale` | 采样是否有效 / 是否过期，两者不等价 |
| `alarm` / `mute` | 是否处于告警 / 当前告警是否消音 |
| `key` | 本轮是否收到消抖后的按下事件，不是持续电平 |
| `[DROP]` | 本次样本发送未成功入队 |
| `[BUZZER]` | 声音开关变化时执行的软件命令，不是实际电压反馈 |

启动尚无样本时可能出现 `seq=0`。按键触发状态更新时会沿用最近样本的序号，所以相同 `seq` 的多条日志不一定是重复采样。

蜂鸣器诊断格式示意（不是新增实测记录）：

```text
[BUZZER] request=1 enabled=1 mode=active pin=7 command=HIGH
```

其中 `request` 是声音请求，`enabled` 是配置开关，`mode` 是有源/无源模式，`command` 是 HIGH、LOW 或 TONE_2000HZ。该日志只在有效输出状态变化时打印。

若屏幕告警但无声音：先找开始告警时的声音命令，再核对驱动接线、共地、供电、NPN 脚序与蜂鸣器类型。HIGH 命令不证明引脚实际输出 3.3V；测量时使用直流电压档，不能用电流档跨接引脚与地。



**本项目为学习原型，不用于安全关键监测；采样失败或过期时保留已有告警状态。**



