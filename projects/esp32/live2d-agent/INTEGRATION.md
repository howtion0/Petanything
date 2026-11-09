# Live2D ESP32 Agent：获奖代码基线整理

来源是用户提供的`live2desp32agent-main.zip`，版本`1.4.2-v2`。用户注明这是英特尔杯国一代码；该说明作为用户提供的来源背景保留。原ZIP逐字节保存在根目录`.local/references`，SHA与文件清单见`provenance/esp32-live2d-agent.json`。

这是独立于小智的完整ESP-IDF应用。保留remote_protocol、remote_wireless、remote_dispatch、remote_gateway、gateway_wifi、audio_tone、板驱动和原Live2D核心；没有因为也有Wi-Fi/MQTT就换成小智实现。配套控制端位于`apps/live2d-agent-tools`。

硬件按此包自身配置：ESP32-S3 AMOLED V2、CO5300、逻辑448×368、内部渲染224×184、ATRI512纹理。该包触摸文档称CST816；不要用其他V2工程的CST820命名替换原驱动。历史V1驱动保留。

原始构建记录是ESP-IDF5.5.4。当前机器可用5.5.5，在该环境做兼容构建；结果见根目录`docs/validation.md`，不冒充原版本验证。原sdkconfig及模型、纹理、背景、四段PCM在`.local/imported-assets/esp32-live2d-agent`，工程使用相对链接访问。公开默认配置和文档中的实际Wi-Fi密码改为`SET_LOCALLY`；未修改原ZIP。

根命令只编译，不执行原README中的flash/monitor。原历史无线音频、按键、休眠、低电量记录不算本轮板端测试。本轮没有为缺失功能补新实现。

共享整理补充：原PurismCore中逐字节相同的34个src文件及3个头文件入口已链接到根core；model.c仅末尾空行差异，仍保留原文。原依赖锁保存为dependencies.source.lock；本机生成锁只将IDF 5.5.4变为5.5.5，其他组件版本和摘要未变。生成锁被忽略。Kconfig中另一处实际密码默认值清空，原ZIP不改。

2026-11-09 发布检查：联网文档中残留的 Wi-Fi 密码示例统一替换为 `SET_LOCALLY`；配置自己的凭据后再连接，原 ZIP 与 provenance 摘要保持不变。
