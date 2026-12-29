# 学习终端开发笔记

> 目标硬件：Waveshare ESP32-S3-Touch-AMOLED-2.16  
> 记录日期：2026-12-29  
> 状态：独立产品工程已接入并烧录官方番茄钟、小智和设置，完成首次功能启动验证

## 1. 当前结论

- 产品形态：以离线闪卡为核心，整合番茄钟、待办、天气和按需使用的小智 AI 的多应用学习终端。
- 软件底座：Fork Waveshare 总仓库，以厂商已在这块板上验证过的工厂工程和 Brookesia 代码为基线，新建精简产品工程。
- 框架策略：使用 Brookesia 的应用壳、生命周期、共享服务和 `XiaozhiApp` 接入方式；应用本身采用原生 C/C++ + LVGL，不启用动态运行时、应用商店或第三方应用安装。
- 版本策略：锁定 Waveshare 基线，不混用 Espressif 上游 Brookesia 最新 `master`；后续升级单独评估。
- 功耗策略：所有应用只在前台工作；离开应用必须释放麦克风、AFE、音频、Wi-Fi、TF 卡和定时器。小智第一版采用按键说话，不做默认常驻唤醒。
- 内容策略：卡片、图片、读音放 TF 卡；复习状态、待办、计时服务等关键小数据放内部 Flash，并做掉电安全。

## 2. 已连接设备的实测信息

以下内容通过 `esptool` 只读命令、当前固件启动日志和 USB 描述读取。过程中只进行了正常复位，没有擦除、写入或重刷固件。

### 2.1 SoC、存储与接口

| 项目 | 实测结果 |
| --- | --- |
| 串口 | `/dev/cu.usbmodem1101`（设备重新枚举后可能变化） |
| USB | Espressif 原生 USB-Serial/JTAG，VID `0x303a` |
| SoC | ESP32-S3，QFN56，revision v0.2 |
| CPU | 双核 LX7 + LP Core，最高 240MHz |
| 无线 | 2.4GHz Wi-Fi、Bluetooth 5 LE |
| 晶振 | 40MHz |
| MAC | `cc:68:c7:8f:f4:b0`（当前这块设备的硬件标识） |
| PSRAM | 片内合封 8MB，Octal，AP 厂商，80MHz；启动内存测试通过 |
| Flash | 外接 16MB NOR Flash，JEDEC ID `0x20 0x4018`，QIO，3.3V |
| Bootlog 初始内存 | 内部 RAM 约 210KiB + 21KiB，RTCRAM 约 7KiB；PSRAM 池 8192KiB |
| 安全状态 | Secure Boot 关闭，Flash Encryption 关闭，密钥槽为空 |

### 2.2 初始读取时的工厂固件与分区

首次连接设备时运行的是 Waveshare 工厂固件：

- Project：`amoled_216_factory`
- Version：`v1.0.1-39-g6b724c1`
- Build：2026-12-18 17:06:46
- ESP-IDF：`v6.1.1`
- Brookesia 日志版本：`0.6.0`
- ELF SHA-256：`d8a63bdf1b0bc3ecd707ed5504f717ed1411e6accf97ea4e948958e0c4d5509a`

当前分区表（从设备 Flash `0x8000` 读出）：

| 名称 | 类型 | 偏移 | 大小 |
| --- | --- | ---: | ---: |
| `nvsfactory` | NVS | `0x9000` | 200KiB |
| `nvs` | NVS | `0x3b000` | 840KiB |
| `otadata` | OTA data | `0x10d000` | 8KiB |
| `phy_init` | PHY | `0x10f000` | 4KiB |
| `model` | SPIFFS data | `0x110000` | 960KiB |
| `factory` | factory app | `0x200000` | 8MiB |
| `storage` | SPIFFS data | `0xa00000` | 6MiB |

注意：初始工厂分区只有一个 `factory` 应用槽，没有可用的双 OTA 应用槽。这是工厂演示布局，不能直接沿用为量产 OTA 布局。

### 2.3 启动日志确认的板载器件

- 显示屏：CO5300，QSPI；480×480 AMOLED。
- 触摸：实物由 `esp_lcd_touch_cst9217` 驱动成功识别，读回 `Resolution 480×480`、`Chip Type 0x9220`、`ProjectID 0x542F`，确认规格中的 CST9220 与该驱动兼容。
- 电源管理：AXP2101 在线，负责电池、充电和多路电源。
- 音频：ES8311 DAC 播放设备、ES7210 ADC 输入设备均可创建。
- IMU：QMI8658 初始化成功。
- RTC：板载 PCF85063A，当前固件是否使用其 IRQ 唤醒尚未验证。
- TF 卡：官方板级资料为 1-bit SDMMC；本次尚未插入卡做挂载、读写和热插拔测试。

初始工厂固件启动时会加载 Music、Gallery、Video、Reader、Motion、Spectrum、Draw、Pomodoro、Calculator、Buttons、AIChats、Settings 等演示应用，并主动启动 Wi-Fi 和音频输入/输出链路。因此它**不是低功耗产品基线**，只能作为硬件 bring-up 和集成参考。

### 2.4 首次产品骨架构建记录

2026-12-29 在 Fork 的独立产品工程 `products/study_device` 中完成首次完整构建：

- Project：`esp32_cube_study`
- ESP-IDF：`v6.1.1`
- Brookesia core：`0.6.0`
- LVGL：`9.4.0`
- 应用镜像：`0x21bb20` 字节，约 2.11MiB
- 当前 OTA 应用槽：5MiB，剩余约 58%
- 已生成 `dependencies.lock` 并纳入版本管理

本次只构建并验证了产品壳、CO5300 显示、触摸、深色 480×480 主题和一个自有 `Study` 占位应用。随后已把该骨架烧录到设备并完成首次启动验证：

- 新 bootloader、分区表、`ota_data` 和应用镜像均写入并校验成功；
- 设备从 `ota_0`（偏移 `0x20000`）启动；
- CO5300 显示初始化成功，LVGL 任务启动成功；
- CST9217 驱动成功识别实物 CST9220；
- Brookesia 0.6.0 启动并安装默认图标的 `Study` 应用；
- 约 2232ms 输出 `Study device shell is ready`，`app_main` 正常返回，采集窗口内无崩溃或看门狗复位。

该阶段设备运行的是产品骨架，不再运行工厂固件。启动日志提示 LVGL 手势识别当前关闭，只提供单点指针事件；以后实现图片双指缩放时需要单独开启或处理多点触控。

### 2.5 官方应用整合与实机验证

随后在不修改官方组件源码的前提下，产品工程通过 `EXTRA_COMPONENT_DIRS` 复用并注册了三个官方应用：

- `Pomodoro`
- `AIChats`（官方 `XiaozhiApp`）
- `Settings`

当前构建与实机结果：

- 应用镜像：`0x483dc0`，约 4.52MiB；5MiB OTA 槽剩余约 0.49MiB（9.7%）
- 表情数据：约 206KiB，写入名为 `factory` 的数据分区
- WakeNet9 “Hi ESP” 模型：约 284KiB，写入 `model` 分区
- 内置 SPIFFS：中文字体 20/30 与激活提示音共约 3.6MiB，写入 `storage` 分区
- 当前分区：双 5MiB OTA、256KiB `factory`、1MiB `model`、4.625MiB `storage`
- 应用启动约 4.3s 后输出 `Study device is ready`
- 启动日志确认 `Pomodoro (id=3)`、`AIChats (id=4)`、`Settings (id=5)` 安装成功
- AXP2101 在线，状态监控启动；当前 NVS 中 Wi-Fi 开关为关闭状态
- 12 秒采集窗口内无崩溃、panic 或看门狗复位

当前功能验证期的已知取舍：

- `esp_board_manager_init()` 与官方 `session_codec_init()` 会在启动时同时初始化 ES8311 和 ES7210，尚未完成“小智按需启用”的低功耗改造；
- RTC 若未设置有效时间，会以 `ESP_ERR_INVALID_STATE` 跳过系统时间同步，属于当前非阻塞告警；
- CO5300 驱动日志报告 `swap_xy is not supported`，显示设置尚未翻转，当前触摸与显示均为 480×480，不影响启动；
- 应用镜像已接近 5MiB OTA 上界，加入闪卡前需要重新规划分区或继续裁剪。

板级生成器提示两类非阻塞问题：

- Waveshare 基础板配置使用了若干旧音频字段，`esp_board_manager` 会兼容解析但建议后续迁移；
- ES7210 TDM 输入与 ES8311 输出共享 I2S 时钟/数据引脚，生成器给出 IO 共享提示，后续接入小智时需按实际复用方式验证。

## 3. 基线与工程策略

### 3.1 Waveshare 基线与上游 Brookesia 的区别

- Waveshare 仓库：<https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16>
- 工厂工程：`examples/factory`
- 仓库内嵌 Brookesia 核心：`examples/esp-idf/03_esp-brookesia/components/brookesia_core`
- Espressif 上游：<https://github.com/espressif/esp-brookesia>

Waveshare 工厂工程依赖仓库内嵌的 `brookesia_core`，应用按 `systems::phone::App` 等接口编写，并带有这块板的显示 QSPI 调参、触摸、音频、AXP2101、小智和分区适配。

Espressif 上游 Brookesia 已进入更快的组件化迭代，版本、目录结构和 API 与厂商基线不一定一致。两边不能视为同一份代码的自动升级关系。

### 3.2 产品工程做法

1. Fork Waveshare 总仓库，选择一个明确 commit/release 并锁定。
2. 保留官方 `examples/factory` 作为只读参考，不直接把全部工厂应用作为产品。
3. 新建产品工程，例如 `products/study_device/`，只依赖产品需要的板级、Brookesia、音频和小智组件。
4. 自己的应用与业务服务放在独立 `components/` 中，尽量不修改 `brookesia_core`。
5. 固定 ESP-IDF、`waveshare_boards`、Brookesia 基线、`esp_xiaozhi`、`esp-sr`、LVGL 等版本。
6. 后续同步 Waveshare 修复时人工挑选，不直接合并整个 `main`。

当前工厂工程使用的部分版本：

- ESP-IDF `v6.1.1`
- `waveshare/waveshare_boards` `0.3.9`
- `espressif/esp_xiaozhi` `0.1.1`
- `espressif/esp-sr` `2.4.7`
- `espressif/esp_audio_codec` `2.4.1`
- `espressif/esp_audio_effects` `1.3.0~1`

Waveshare 仓库整体声明 Apache-2.0；依赖组件和第三方文件仍保留各自许可证，分发时需保留声明。

## 4. 产品范围

### 4.1 首批应用

1. 闪卡
2. 番茄钟
3. 待办清单（概念延续此前“今日作业”，不复用电子墨水屏渲染方案）
4. 天气
5. 小智 AI
6. 设置与文件/卡包传输

工厂中的音乐、影视、相册、阅读器、画板、计算器、运动、频谱、小游戏等不进入产品。

### 4.2 应用壳和服务

- 一个 Launcher 网格和统一返回主页操作。
- 同一时间只挂载一个前台应用的 LVGL 页面。
- 应用通过 Brookesia 生命周期和共享服务访问能力，不直接操作 AXP2101、Wi-Fi、SD、codec 或功放。
- 共享服务包括：`PowerManager`、`AudioManager/AudioSession`、存储、RTC/时钟、网络/同步、主题/字体。
- 番茄钟等后台业务由独立 service 保存状态，不能靠隐藏的 UI 页面或常驻高频定时器维持。

业务核心保持为普通 C/C++ 模块，尽量不依赖 Brookesia 基类：

- `review_scheduler`：FSRS 风格调度
- `flashcard_store`：卡包、卡片、复习日志
- `focus_logic`：番茄钟状态机和截止时间
- `todo_store`：待办与同步事件
- `pack_installer`：TF、USB、Wi-Fi/云端共用的卡包安装器
- `sync_protocol`：幂等复习/待办事件协议

## 5. 闪卡产品与数据设计

### 5.1 用户界面与内容

- 主页面尽量还原 Anki：单词、例句、图片、底部四个评分按钮。
- 点击揭晓答案；四个按钮为 Again / Hard / Good / Easy，并提供预计间隔。
- 长答案允许纵向滚动，评分栏保持固定。
- 支持本次会话内撤销误触、暂停和结束。
- AMOLED 使用深色高对比界面；不为了像素级复刻而使用大面积白色背景。
- 设备上不做卡片编辑器、牌组市场、账号登录、复杂统计。

### 5.2 离线卡包

- 设备必须离线完成复习。
- 完整卡包由云端、电脑或手机传入 TF 卡；三个入口最终调用同一个安装器。
- 卡包在设备外预处理：简化结构、压缩、字体子集、音频转码、图片缩放和校验。
- 读音和例句音频是必需功能；闪卡不录音，不启用麦克风输入。
- 图片为重要可选能力：先支持缩略图和 480×480 点击全屏；双指缩放后续再评估。
- 中文字体在打包时做子集或预栅格化，避免完整 CJK 字体占用内部 Flash。

安装器流程：

1. 新卡包写入 TF 卡的新目录或压缩文件。
2. 校验版本、文件清单、哈希和媒体/字体完整性。
3. 原子切换内部 Flash 中的激活清单。
4. 下次启动清理旧代际。

建议内容与状态分离：

- TF 卡：不可变卡包、图片、读音、例句音频。
- 内部 Flash：当前激活清单、复习日志、调度快照、待办及关键小数据。
- 存储形式：LittleFS/追加日志 + CRC 快照 + 双槽或原子替换；掉电只允许“这次评分完整存在或完全不存在”。

### 5.3 调度与同步

- 使用 FSRS 风格调度；算法版本必须固定并有确定性测试样例。
- 内容使用稳定 `note_guid` / `card_guid`，修改文字或重新导入不能重置学习进度。
- 复习记录采用只追加事件：`event_id`、`card_id`、`rating`、`reviewed_at`、`duration`、`algorithm_version` 等。
- 设备离线时本地计算下一次到期时间并追加日志；联网后批量上传。
- 服务端按 `event_id` 去重、重放事件、生成统计，并可离线优化参数。
- 显式处理学习日边界、时区和夏令时；不能只相信 RTC 当前日期。

## 6. 小智 AI 集成

### 6.1 采用方式

- 作为 Brookesia 前台应用 `XiaozhiApp` 接入，复用 Waveshare 工厂已验证的 `esp_xiaozhi` / `esp-sr` 集成思路。
- 不把上游 `xiaozhi-esp32` 的整套 `main/application.cc` 直接当作产品主程序。
- 上游小智自己的板级、显示、LVGL、全局网络和 OTA 初始化必须剥离或适配，不能与 Brookesia 产品壳并行争抢资源。
- 只保留一份 LVGL、一套 Wi-Fi/网络生命周期和一套音频仲裁。

### 6.2 默认交互

- 第一版默认按住说话或点击开始/结束录音，不启用常驻唤醒词。
- 只有在 `XiaozhiApp` 前台并开始对话时才获取麦克风、AFE、Opus、网络和输入音频会话。
- 退出小智必须结束协议连接、停止 AFE/ADC/Opus、释放音频与网络、关闭功放。
- 如果后续启用“你好小智”，默认只允许前台使用或充电时使用；后台立即关闭。
- 闪卡读音、番茄钟提示音和小智共用唯一 `AudioManager`，避免同时占用 ES8311/功放。

### 6.3 资源量级（用于预算，不是本项目最终构建结果）

- 上游小智 `v2.6.1` 针对这块板的独立固件：应用镜像约 2.73MiB，实际资源约 2.85MiB；上游标准布局预留双 OTA 各约 3.94MiB 和 8MiB `assets`。
- Waveshare 工厂工程把所有 12 个应用和小智编在一起：应用镜像约 5.44MiB，所以使用单 8MiB factory 分区，另有 960KiB model 和 6MiB storage。
- 精简 Brookesia + 小智 + 本项目 5 个业务应用的首个编译目标：**单个应用 OTA 镜像尽量控制在 5MiB 以内**，最终以实际构建为准。
- 8MB PSRAM 预计足够，但应把 LVGL 内存池、网络缓冲、Opus/AFE 缓冲优先放 PSRAM；内部 SRAM 是大模型、DMA 和协议栈的稀缺资源，必须记录高水位。

### 6.4 小智功耗判断

- 小智是设备最高功耗场景之一：Wi-Fi、麦克风/ADC、AFE、Opus、DAC/功放、CPU 高频和屏幕可能同时工作。
- 常驻唤醒词意味着麦克风和 AFE 在后台持续运行，可能使待机达到几十毫安量级并阻止深度休眠；在 1000mAh 电池上不可接受为默认状态。
- 实际连续对话续航、唤醒待机功耗和退出后的恢复情况必须用功率仪/电流表测量。

## 7. 功耗设计基线

### 7.1 状态原则

| 状态 | 保持工作 | 关闭或低功耗 |
| --- | --- | --- |
| 深度休眠 | RTC、必要唤醒源 | CPU、PSRAM 内容、屏幕面板、触摸、TF 卡、Wi-Fi、蓝牙、ES8311/ES7210、功放 |
| 闪卡/待办/天气静态页面 | CPU、PSRAM、显示、触摸 | Wi-Fi、蓝牙、ES7210、ES8311、功放、TF 卡 |
| 播放卡片读音 | CPU、解码、ES8311、功放 | Wi-Fi、蓝牙、ES7210、非必要动画；播完立即静音并关闭 |
| 小智对话 | CPU、Wi-Fi、麦克风/ES7210、AFE、Opus、ES8311/功放 | 后台同步、其他应用、非必要动画 |
| 同步/安装卡包 | CPU、Wi-Fi、TF 卡 | 小智、音频、非必要动画；优先用户触发或插电时进行 |

### 7.2 必须落实的规则

- `PowerManager` 统一管理外设租约，业务应用不能自行打开硬件。
- 使用动态调频、FreeRTOS tickless idle，以及经过验证的 light/deep sleep。
- 复习时 Wi-Fi 和蓝牙不初始化、不保持连接。
- 闪卡只使用 ES8311 播放路径；ES7210、麦克风、TDM 输入只有小智对话时开启。
- 播放结束先静音功放，再关闭 codec/I2S，避免爆音与漏电。
- TF 卡按需挂载；音频可先读入 PSRAM 再播放，图片只解码当前页；是否可安全切断卡槽电源需查原理图和实测。
- 不要直接切断共享电源轨而不处理 GPIO 高阻/防倒灌；是否可断电以 AXP2101 实际电源树为准。
- AMOLED 使用深色背景和克制亮度；无操作先降亮度，再息屏/休眠。
- 不做全屏 60fps 过渡或重度透明/模糊。工厂 QSPI 调参使用小尺寸内部 SRAM draw buffer、单事务约 4KiB、单 in-flight，界面应利用局部刷新。
- 天气和待办不持续轮询；用户打开页面或主动同步时联网。
- 番茄钟页面隐藏后由 `FocusTimerService` 保存截止时间，不保留每秒刷新 UI 的隐藏任务。
- 评估“AMOLED 保持静态卡片画面、ESP32-S3 light sleep、触摸中断唤醒”的可行性；需实测 CO5300、CST9220、PSRAM 保持和唤醒行为。

### 7.3 需要记录的功耗指标

- 深度休眠电流。
- 主页/闪卡在不同亮度、不同亮像素比例、静态与翻页时的电流。
- 播放一段读音、解码一张 480×480 图片、读取 1MB 音频的能耗。
- 每复习 100 张卡消耗的 mAh。
- 小智连接、聆听、播报和空闲时电流。
- 小智退出后与进入前的内部 SRAM、PSRAM、任务数和电流差值。
- 同步/卡包安装每传输 1MB 的能耗。

电池标称容量以实物版本为准；产品页电池版本为 3.7V 1000mAh。软件尚未读取实际电池容量、健康或充电状态。

## 8. 当前已知风险

### 8.1 Flash 与 OTA

- 当前工厂分区没有双 OTA 应用槽，必须重新设计。
- 精简后应用体积未知；在完成首次产品构建前不要写死最终分区。
- 初步预算方向：双 OTA 应用槽、约 3～4MiB 的模型/公共资源、NVS/数据；仅当应用镜像稳定小于约 5MiB 时空间才比较从容。
- 如果无法压进预算，优先减应用、减资源、关闭常驻唤醒词，而不是放弃可靠 OTA。

### 8.2 内部 SRAM

- 8MB PSRAM 不是主要瓶颈；内部 SRAM、DMA 连续内存和碎片才是。
- 需要记录每个关键场景的 `heap_caps_get_free_size`、最小空闲值和最大连续块。
- 必须验证小智进入前、峰值、退出后内存是否恢复，以及反复进出 20 次是否泄漏。

### 8.3 音频

- 工厂启动日志在 16kHz 输出时出现 MCLK jitter ratio 13% 的警告；需要实听底噪、失真和爆音，并评估 24kHz 或不同时钟配置。
- 需确认功放使能脚、关断顺序及开机/关机 POP。
- 读音、例句和小智共用输出通道；任何时刻只能有一个持有者。

### 8.4 版本与维护

- Waveshare 内嵌 Brookesia 与 Espressif 上游组件化版本不同步。
- 不混用上游最新文档/组件到厂商基线。
- 不修改或尽量少修改 Brookesia 核心，业务模块和适配层保持独立。

### 8.5 生产安全

- 当前芯片 Secure Boot 和 Flash Encryption 均关闭。
- 量产前必须启用并验证 Secure Boot、Flash Encryption、NVS 加密/设备凭据保护、安全 OTA、TLS 校验和卡包签名/哈希。
- Wi-Fi 密码、设备 token、账号信息不得出现在日志中。

## 9. 待验证清单

- [x] 实机确认 CST9217 驱动识别到 CST9220（Chip Type `0x9220`）。
- [ ] 插卡测试 TF 卡的挂载、吞吐、热插拔、掉电和供电控制。
- [ ] 读取并记录实际电池有无、电压、电量、充电状态和充电电流。
- [ ] 查原理图确认 PCF85063A IRQ 是否连接可唤醒 GPIO，以及 AXP2101 各路电源控制的器件。
- [ ] 验证 BOOT/PWR 键、触摸中断、RTC 分别能唤醒哪些睡眠模式。
- [ ] 验证 CO5300 panel sleep、亮度和静态画面保持时的真实电流。
- [ ] 实听 ES8311 + 功放在 16k/24k 下的质量与 POP。
- [x] 建立精简 Brookesia 构建，记录实际镜像大小和分区需求。
- [ ] 记录小智/闪卡/音频/Wi-Fi 场景的内部 SRAM、PSRAM 和功耗峰值。
- [ ] 决定 FSRS 的具体版本、默认参数及本地/服务端一致性测试方案。
- [ ] 设计并冻结设备卡包格式、媒体格式、字体子集和同步事件协议。

## 10. 推荐里程碑

### M0：硬件与基线确认（已完成）

- 已完成芯片、PSRAM、Flash、MAC、安全状态、当前固件和分区读取。
- 已确定 Waveshare 工厂工程 + 精简 Brookesia 产品工程方向。

### M1：产品工程与功耗骨架（进行中）

- 已从真正的 GitHub Fork 建立独立产品分支和 `products/study_device`。
- 已完成自带 `Study` 占位应用的产品壳首次构建，镜像约 2.11MiB。
- 已生成并纳入产品 `dependencies.lock`。
- 已将骨架烧录到实机，验证新分区、CO5300、触摸、Brookesia 和 `Study` 应用启动成功。
- [x] 接入官方 `Pomodoro`、`XiaozhiApp` 和 `Settings`，构建、烧录并验证安装成功。
- [ ] 验证三个应用的完整交互链路：番茄钟计时、设置各页、小智联网激活与对话。
- [ ] 将 `XiaozhiApp` 改为按需/按键说话，关闭后台常驻唤醒。
- [ ] 建立 `PowerManager`、音频会话和退出释放规则。
- [x] 编译并记录完整产品镜像与分区占用（约 4.52MiB）。
- [ ] 实测空闲电流、小智进出恢复、SRAM/PSRAM 峰值与泄漏。
- Go/No-Go：应用镜像是否在 OTA 预算内；退出小智是否能完全释放资源；闪卡待机是否能关闭 Wi-Fi/麦克风/SD。

### M2：共享服务与卡包基础设施

- 完成存储命名空间、RTC/学习日、卡包安装器、字体子集、音频播放。
- 完成 TF/USB/Wi-Fi 传入的统一校验与原子激活。

### M3：闪卡纵切片

- 完成一张卡的正面、揭晓、四按钮、长答案滚动、读音播放。
- 完成 FSRS 调度、只追加复习日志、离线队列、掉电恢复测试。
- 完成 100 张与 5000 张纯文本卡压测。

### M4：其他本地应用

- 番茄钟：前台 UI 与后台截止时间分离。
- 待办：离线 CRUD、顺序、完成/恢复、幂等同步。
- 天气：打开页面按需联网，缓存上次结果，不常驻轮询。

### M5：图片、增强小智与发布准备

- 480×480 图片点击全屏、按需解码、缓存策略。
- 再评估双指缩放和可选唤醒词。
- 设计双 OTA 分区、签名升级、安全启动/Flash 加密。
- 完整功耗回归、掉电回归、内存泄漏和长时间稳定性测试。

## 11. 只读探测命令记录

设备重新枚举后，先确认串口路径，不要盲目固定端口。本次探测使用 ESP-IDF 6.1 的 Python 环境：

```bash
PY=/Users/it/.espressif/python_env/idf6.1_py3.14_env/bin/python

$PY -m esptool -p /dev/cu.usbmodem1101 -b 115200 read-mac
$PY -m esptool -p /dev/cu.usbmodem1101 -b 115200 flash-id
$PY -m esptool -p /dev/cu.usbmodem1101 -b 115200 get-security-info
$PY -m esptool -p /dev/cu.usbmodem1101 -b 115200 read-flash 0x8000 0x1000 /tmp/partition-table.bin
```

启动日志通过同一串口以 115200 波特率读取；当前 USB-Serial/JTAG 日志中已验证 CO5300、ES8311、ES7210、AXP2101、QMI8658 和 8MB PSRAM。

## 12. 参考入口

- Waveshare 仓库：<https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16>
- Waveshare 工厂工程：<https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16/tree/main/examples/factory>
- Brookesia 示例：<https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16/tree/main/examples/esp-idf/03_esp-brookesia>
- Espressif Brookesia：<https://github.com/espressif/esp-brookesia>
- 小智 ESP32：<https://github.com/78/xiaozhi-esp32>
- 产品页：<https://www.waveshare.net/shop/ESP32-S3-Touch-AMOLED-2.16.htm>
