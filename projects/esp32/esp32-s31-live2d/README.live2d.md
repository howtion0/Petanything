> 此为历史开发记录。当前角色、板型、工具链和本次验证以 [INTEGRATION.md](INTEGRATION.md) 为准。

# 小智 × ATRI Live2D（AMOLED 1.8 V1）

基于小智 `v2.4.2`（`e8d8a4010788afd60f0c8aa3b2e3d0a7bb8f02e5`），复用原 OpenLive2D SDK 的 V1 ATRI 模型与软件渲染代码。

## 硬件和环境

- 微雪 ESP32-S3-Touch-AMOLED-1.8 **V1**：SH8601、FT3168、QMI8658、ES8311。
- ESP-IDF **5.5.5**、16 MB Flash、8 MB Octal PSRAM，CPU 240 MHz。
- 专用分区 `partitions/live2d-16m.csv`：双应用槽各约 4.94 MiB、资源区 6 MiB，保留原固件的 24 KiB NVS 区域。
- 物理屏幕 368×448；保留原 Live2D 448×368 横屏、224×184 内部渲染和 512 纹理。
- 这是独立板型 `esp32-s3-touch-amoled-1.8-live2d`，不能选择 V2 板型。

## 使用

- 非对话：保留原来的触摸跟随、点击动作、IMU 视角与摇动互动。
- 联网并激活后短按 **BOOT**：进入自动轮流对话；角色保持稳定姿态，嘴型跟随实际播放音频。
- 对话中再次短按 **BOOT**：取消连接/录音/回答，返回原互动模式。
- **PWR**：保留板载电源管理功能。
- 配网沿用小智：没有 Wi-Fi 配置时进入热点配网；手机连接屏幕显示的热点，在配网页面选择 2.4 GHz Wi-Fi。激活码和系统提示仍在屏幕显示。
- 首版关闭常驻唤醒词和 AEC，以按键启动、轮流对话为基线。触摸和 IMU 在对话期间不控制角色。

## 构建和烧录

默认复用上一级 `espwork/.tools` 中的 ESP-IDF 与工具链，也可设置 `IDF_PATH`、`IDF_TOOLS_PATH`。

```sh
./build-live2d.sh
./idf.sh -p /dev/cu.usbmodem1101 flash monitor
```

`build-live2d.sh` 选择本板、中文和关闭唤醒词，走小智原有构建脚本；后续增量编译可用 `./idf.sh build`。退出 monitor 使用 `Ctrl+]`。烧录前确认当前串口属于目标板。

保留小智联网激活/协议配置流程，但此变体禁用自动替换为官方固件，防止 Live2D 功能被覆盖。使用自定义固件升级前，应验证镜像与本板、资源和分区兼容。

## 代码边界

- `live2d_components/atri_runtime`：原模型、动作、输入映射和角色姿态；唯一模型写入者。
- `live2d_components/openlive2d_core`、`openlive2d_renderer`：自包含模型核心和 RGB565 光栅化代码；没有 LVGL 或板级初始化。
- `main/boards/waveshare/esp32-s3-touch-amoled-1.8-live2d`：唯一硬件初始化、共享 I2C 输入采样、LVGL 界面和旋转刷屏。
- `main/application.*`：BOOT 会话开关、取消代数和模式同步。
- `main/audio/audio_service.*`：从实际播放 PCM 提取嘴型包络；音频任务不渲染模型。

角色在 PSRAM 后台缓冲中绘制，仅交换图像时短暂持有 UI 锁。音频优先，UI 和模型渲染均为低优先级。显示失败时保留语音和系统提示能力。

## 验证

```sh
python3 live2d_components/atri_runtime/tests/run_smoke.py
python3 -m unittest discover -s scripts/tests -v
```

主机测试涵盖真实模型渲染、模式隔离、触摸边沿、嘴型包络、会话取消及分配失败清理。编译通过与主机测试不代替实板测试；实板还需检查屏幕方向/颜色、触摸、倾斜、配网、激活、听说音质、嘴音同步和连续切换。

### 2026-10-11 验证记录

- 64 项主机测试通过；真实 ATRI 模型的 ASan/UBSan 渲染检查通过。
- Live2D V1 与普通小智 V1 两个配置均编译通过，包含 MQTT/UDP 和 WebSocket 实现。
- Live2D 应用大小 `0x421b50`，应用槽剩余约 16%；普通 V1 对照构建未烧录。
- 已烧录实板，8 MB PSRAM、ATRI、QMI8658、ES8311 初始化及小智配网热点启动正常。
- 角色计算位于 core 1，低优先级 LVGL 刷屏位于 core 0。实测渲染及提交平均约 189–194 ms，帧间隔约 200 ms；用户确认交互流畅度已接近原固件。
- 配网状态下内部空闲内存约 100 KB、PSRAM 约 6.5 MiB，连续运行期间未见持续下降。
- 小智后台激活、真实语音对话、嘴音同步和对话退出恢复仍需完成联网后的实板验证。
