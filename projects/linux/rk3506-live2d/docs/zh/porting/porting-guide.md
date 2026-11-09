# 移植指南

移植是指把 OpenLive2D SDK 适配到新的 OS、RTOS、bare-metal 或硬件平台。

## Port 职责

一个 port 需要提供平台服务：

- allocation/free
- 对齐分配
- clock 和 frame delta time
- logging
- asset read access
- 可选 threading
- 可选 mutex
- compiler attributes 和 visibility
- crash/assert 处理

## 最小 Port

最小 port 只需要：

- 内存分配
- 读取 `.moc3` buffer
- 执行 model update
- 输出日志
- 使用 null renderer，不显示

这是小型 32 位设备的第一步目标。

## 显示 Port

带显示的 port 还需要：

- framebuffer 或绘制目标
- pixel format 转换规则
- flush 或 swap 行为
- 可选 double buffering
- 可选 cache flush
- 可选 DMA/GPU 加速 hook

## 推荐移植顺序

1. 只编译 Core。
2. 加载 `.moc3` 并更新参数。
3. 加入 framework model loading。
4. 加入 null renderer 测试。
5. 加入 software 或 LVGL renderer。
6. 加入硬件 display driver。
7. 优化内存和帧时间。

