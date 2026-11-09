# 小智从 ESP32 移植到 Linux：FreeRTOS 的处理边界

日期：2026-10-28。源码检查与设计建议，未实现 Linux 小智宿主、未改现有固件、未运行新增测试。

## 结论

对 PetAnything 的正式 Linux 应用，建议保留小智的会话、协议和音频流水线语义，用 Linux 原生线程/同步/IO 实现平台适配。ESP32 继续使用 FreeRTOS。这里是把应用移植到 Linux，不是让 ESP32 芯片启动 Linux。

可以建立小范围 OS 适配层，但不承诺完整模拟所有 FreeRTOS API，也不将 FreeRTOS 的任务优先级、绑核和中断语义直接映射成 Linux 配置。RT-Thread 不需要成为 Linux 版的中间内核。

## 三条路线

| 路线 | 保留什么 | 适合用途 | 边界 |
|---|---|---|---|
| FreeRTOS POSIX/Linux 模拟器 | FreeRTOS API 与模拟调度 | 单元/集成测试、复现状态机 | 芯片驱动仍需 mock/替代；调度与真实 MCU 有差异 |
| 有限兼容层 | 当前实际使用的一小组任务/事件接口 | 逐步迁移的过渡 | 必须定义并验证语义，不是函数重命名 |
| 共享业务层 + 原生 OS adapter | 会话和协议语义，适用的通用源码 | 长期 Linux 产品与多平台宿主 | 需要替换直接依赖 IDF 的音频、网络、存储等实现 |

Espressif 的 [5.5.2 主机运行文档](https://docs.espressif.com/projects/esp-idf/en/v5.5.2/esp32s3/api-guides/host-apps.html)将 Linux target 标为实验功能，列出 POSIX 信号、外部线程调用 FreeRTOS 原语和原生阻塞调用等限制。不同 IDF 版本实现会变化，本文不把这份文档当成本机 5.5.5 已实测结果，也不把最新分支的调度说明倒写到旧版本。

## 本仓库实际调用点

- `projects/esp32/xiaozhi-live2d/main/application.cc`：`Application::Run()` 使用 `xEventGroupWaitBits(..., pdTRUE, pdFALSE, portMAX_DELAY)` 等待并处理事件；另有任务优先级设置与异步任务。
- `link/xiaozhi/audio/audio_service.cc`：启动输入、输出、Opus 编解码任务；音频队列已经用 `std::deque`、`std::mutex`、`std::condition_variable`，不能笼统称为全部使用 FreeRTOS 队列。
- `link/xiaozhi/protocols/websocket_protocol.cc`：发 hello 后等待事件组中的响应位，超时为 10 秒；接收回调解析响应后置位。
- `link/xiaozhi/protocols/mqtt_protocol.cc`：事件组握手、`esp_timer` 重连、MQTT 控制与 UDP 音频。
- `link/xiaozhi/power/`：多个 ESP 定时器和板级电源动作，不能原样替代 Linux 系统电源管理。

## 语义映射建议

| 原机制 | Linux 侧建议 | 不能遗漏 |
|---|---|---|
| xTaskCreate | pthread/std::thread，明确所有者 | 生命周期、失败处理、停止、join |
| xTaskCreatePinnedToCore | 通常先用普通线程 | 不照搬核编号；需要时测量后配置亲和性 |
| vTaskDelete(NULL) | 线程函数正常返回 | 资源回收与宿主等待退出 |
| 外部删除任务 | 请求停止，取消阻塞，等待退出 | 不用强制取消替代持锁线程的清理 |
| vTaskDelay | 可取消的定时等待 | 超时用单调时钟；退出时及时唤醒 |
| EventGroup | 位集合 + mutex + condition_variable | any/all、清位、超时、广播及多等待者语义 |
| FreeRTOS 队列（其他模块若使用） | 有界队列 + 同步 | 元素复制/所有权、满队列、超时、关闭 |
| esp_timer | 定时器服务或事件循环 | 它属于 ESP-IDF，不是 FreeRTOS API；回调线程和取消规则需定义 |
| 临界区/ISR API | 按具体共享状态和驱动回调重新设计 | Linux 用户态锁不等于关中断 |
| 优先级 | 默认调度先验证，需要时配置 | MCU 优先级数值与 Linux 调度策略不等价 |

## 两个容易移错的例子

WebSocket 的 hello 完成条件要成为一个受锁保护的持久状态，而不是只有一次 notify。响应先到、等待后开始时仍需成功；失败、超时、取消和重连代次也要参与判定。不能在同一个接收事件循环线程里同步等待由它自己处理的响应。

Application 的事件位是合并通知，不是计数消息。连续三次 SEND_AUDIO 可能只留下一个 bit；实际队列保存待发音频。适配时需保留现有消费规则，不能误以为每个 bit 对应一帧，也不能让 clear 和 set 竞争导致漏唤醒。通用多等待者 EventGroup 的兼容性比单等待主循环复杂，有限适配层应明确范围。

音频 Stop/卸载应依次阻止新回调、设置停止状态、唤醒等待、终止阻塞设备 IO、等待工作线程结束，再释放对象。迁移时保留播放代次/会话 token 和设备尾部播放判断，避免打断后旧音频和旧嘴型重新出现。现有 Stop 逻辑不自动证明模块可安全卸载。

## 不属于 FreeRTOS、但同样必须适配

I²S/codec/ESP 音频处理替换为 Linux 声卡与适用编解码/处理库；NVS 替换配置存储；网络接口替换 Linux socket/TLS；分区 OTA 与整机休眠使用目标系统对应流程。完成线程映射只解决一部分可移植性。

建议先验证录音/播放，再接 Opus 和一条会话协议，随后验证取消重连与嘴型，最后接 MCP 和安装生命周期。验收包括提前到达事件、连续重连、队列满、播放中退出、反复启动停止、音频设备断开和存档恢复；本轮均未执行。
