# 文档

这里是 OpenLive2D SDK 的中文文档入口。

英文文档保留在 `docs/architecture`、`docs/build`、`docs/renderers` 等原目录中。中文文档放在 `docs/zh/` 下，并尽量保持同样的主题结构。

## 当前版本

当前版本是 `1.2` ESP32-S3 Touch LCD 2 真机版本。

已跑通：

- Linux OpenGL 参考路径。
- Linux LVGL X11 可视化 MVP。
- LVGL X11 默认开启 `bilinear` 纹理滤波和 `edge-smooth` 轻量外轮廓平滑。
- LVGL X11 默认模型更新周期为 `33ms`，退出时输出 `live2d_model_updates`、`live2d_render_avg_ms`、`live2d_render_max_ms`。
- 新增 `ATRI_lvgl_512` 和 `lian_lvgl_512` 轻量蒸馏资源包。
- 新增 `ATRI_lvgl_256` 极限低内存测试资源包。
- 512 资源包包含 `RGB565 + A8` 运行时贴图，renderer 优先加载 raw 贴图，找不到时回退 PNG/RGBA8888。
- 新增独立目录 `examples/linux_lvgl_x11_esp32_sim`，用于模拟 1.28 寸 240x240 圆屏和 ESP32-C3 4MB PSRAM 方向的极限配置。
- `common/renderers/lvgl` 已开始承载共享 RGB565 软件 textured mesh draw 路径，桌面 LVGL X11 和 ESP32 圆屏模拟示例都调用同一个 renderer 入口。
- 新增 `boards/esp32c3-round-240`、`boards/esp32p4`、`ports/esp-idf`、`drivers/display/esp_lcd` 脚手架。
- 新增 Waveshare `ESP32-S3-Touch-LCD-2` 真机 ATRI 示例：`examples/esp32s3_touch_lcd_2_atri`，使用 SDK-local ESP-IDF 5.5.4、ST7789T3、CST816S/CST816D、QMI8658、LVGL、`ATRI_lvgl_512`，已烧录、显示、触摸、IMU 晃动并抓取性能日志。
- ESP32-S3 真机版本使用 240x320 全分辨率 RGB565 canvas、512 RGB565+A8 贴图、bilinear 滤波、静态房间背景、上半身构图、CPU 240 MHz 和 1.2 放大版 IMU 身体晃动。

当前 LVGL X11 软件渲染路径已经做过一轮性能优化：

```text
lian_lvgl_1024 0.1 基线，100ms 更新: user CPU 4.456s / 8s
lian_lvgl_1024 优化后，100ms 更新:  user CPU 1.503s / 8s
lian_lvgl_1024 优化后，33ms 更新:   209 次模型更新 / 8s
ATRI_lvgl_512 优化后，33ms 更新:    143 次模型更新 / 6s
lian_lvgl_512 优化后，33ms 更新:    147 次模型更新 / 6s
ATRI_lvgl_512 RGB565+A8 运行时贴图: 786432 bytes
lian_lvgl_512 RGB565+A8 运行时贴图: 786432 bytes
ATRI_lvgl_256 RGB565+A8 运行时贴图: 196608 bytes
ATRI_lvgl_512 RGB565+A8 运行时贴图: 786432 bytes
ATRI_lvgl_256 Linux X11 RSS 采样:   约 12.5MB
esp32c3-round-240: 240x240, nearest, no-aa, 200ms 更新，Linux X11 RSS 约 5.6MB
esp32s3-touch-lcd-2 真机 1.2:        total_avg 约 212.7ms，submit_avg 约 3.28ms
```

同等更新周期下约 `2.96x`，默认模式比 0.1 基线更流畅，同时 user CPU 更低。

本轮 0.5 本地运行验证：

```text
linux_lvgl_x11 ATRI_lvgl_512，5s: 125 次更新，平均渲染 15.233ms
linux_lvgl_x11_esp32_sim esp32c3-round-240，5s: 25 次更新，平均渲染 9.008ms
```

本轮 1.2 真机验证：

```text
Waveshare ESP32-S3-Touch-LCD-2
ESP-IDF v5.5.4
CPU 240000000 Hz
PSRAM 8MB / 80MHz
ATRI_lvgl_512: moc=492928, rgb565=524288, a8=262144, bg=153600
固件大小: 0x1d9250
factory app 分区剩余: 0x226db0
触摸: CST816S IC id 182，press/release 坐标已验证
IMU: QMI8658 ready，20ms 缓存采样，1.2 放大版身体晃动已验证
性能: total_avg 约 212.7ms，submit_avg 约 3.28ms
```

当前 LVGL 蒸馏模型资源用资源名记录贴图蒸馏分辨率：

```text
ATRI_lvgl_256 -> textures_256
ATRI_lvgl_512 -> textures_512
ATRI_lvgl_1024 -> textures_1024
ATRI_lvgl_2048 -> textures_2048
lian_lvgl_512 -> textures_512
lian_lvgl_1024 -> textures_1024
lian_lvgl_2048 -> textures_2048
```

后续 Python 模型蒸馏工具建议沿用：

```text
<model>_lvgl_<texture_size>
```

其中 `texture_size` 是蒸馏后贴图最大边长，当前已测试 `256`、`512`、`1024` 和 `2048`。当前 LVGL X11 示例模型画布是 `840x520` RGB565。

Core 不需要知道贴图是 PNG、RGBA8888 还是 RGB565+A8；贴图格式属于资源蒸馏工具和 renderer 的边界。

ESP32-C3 圆屏模拟命令：

```bash
cmake --preset linux-x86_64-lvgl_x11_esp32_sim
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240
```

## 快速入口

- [架构总览](architecture/overview.md)
- [源码布局](architecture/source-layout.md)
- [组件边界](architecture/component-boundaries.md)
- [迁移计划](architecture/migration-plan.md)
- [构建矩阵](build/build-matrix.md)
- [Board 模型](boards/board-model.md)
- [Waveshare ESP32-S3-Touch-LCD-2 接力开发记录](boards/esp32s3-touch-lcd-2.md)
- [ESP32-S3 新板移植参考](../porting/esp32s3-board-porting-reference.zh.md)
- [OpenLive2D SDK 1.2 接力记录](../development/openlive2d_sdk_handoff_1.2.md)
- [开发范式](../development/development_paradigm.md)
- [移植指南](porting/porting-guide.md)
- [Renderer 指南](renderers/renderer-guide.md)
- [资源策略](assets/asset-policy.md)
