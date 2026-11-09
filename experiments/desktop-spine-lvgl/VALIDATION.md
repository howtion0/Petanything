# 2026-10-23 迁移验证

- 精简且外置依赖的 Release 无窗口构建通过；Spine 4.2 与 2.1 两个目标均完成编译。
- `ctest` 的现有 raster 回归 1/1 通过。
- Spine 4.2 spineboy 和 Spine 2.1 yurine 各实际渲染 120 帧，采样四张 PPM；每张有超过 50 种颜色，动画采样存在变化。
- 原文件 SHA256 未变化；shell 脚本语法检查通过。

复跑：完成 `build-headless` 构建后执行 `python3 scripts/verify_host.py`。结果在忽略目录 `output/integration`。本轮没有验证 SDL 窗口，没有联网重跑恢复脚本，没有测试嵌入式硬件。

以下是保留的历史记录：

# 验证记录

环境：macOS，本机 Apple Clang；Spine 4.2，LVGL 9.2.2。

已完成：

- CMake Release 无窗口版本和 SDL2 桌面窗口版本均编译成功；窗口模式已启动并输出运行帧。
- C 光栅化器测试通过：共享三角形边不重复混合、反向绕序、PMA、normal/additive/multiply/screen 与越界保护。该测试同时通过 AddressSanitizer 和 UndefinedBehaviorSanitizer。
- Spine 官方 spineboy-pro.json + spineboy.atlas 实际经过 LVGL 渲染 120 帧。
- spineboy-pro.skel + spineboy-pma.atlas 实际经过 LVGL 渲染 120 帧。
- 第 0、30、60、119 帧均为非空图像，第 0 与第 30 帧像素不同；循环动画允许跨周期出现相同画面。
- 同时刻普通/PMA 贴图的全图 RGB 平均绝对差各通道小于 0.15/255（最终 0.55 缩放验证）；符合贴图预乘量化差异的预期。
- 缺失 atlas、缺失 skeleton、不存在的 animation 均返回退出码 1 和可读错误。
- 已目视检查 LVGL 输出的四帧图像，调整默认缩放到 0.55，为角色头部留出余量。

未验证：具体嵌入式芯片、实际 LCD 驱动、目标板帧率/峰值内存，以及所有 Spine 导出特性的组合。该示例不宣称完整的 Spine 一致性认证。

## Celestial Circus 桌面验证

- 使用本地官方 4.2 示例中的 `celestial-circus-pro.json`、`celestial-circus.atlas` 和 `celestial-circus.png`，运行 `swing` 动画。
- 完整资源为 Spine 4.2.22，60 根骨骼；使用骨骼运行时进行实时动画计算，不是播放预渲染序列帧。
- 480×480 LVGL 输出连续 120 帧成功；采样的第 0、30、60、119 帧均非空且画面有变化，角色和秋千在采样帧内没有触边裁切。已目视检查预览图。
- 当前缩放 0.18，骨架屏幕原点 (250, 340)。1024×1024 RGBA 贴图解码后占 4 MiB；尚未移植或测试 ESP32-S3。
- 启动：`./run_celestial_demo.sh`；关闭窗口退出。
