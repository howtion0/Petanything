# OpenSpineSDK 0.1.0 状态

已验证：macOS 主机 C 核心、ASan/UBSan 八动作；ESP-IDF 5.5.5 + Waveshare S3 AMOLED 1.8 V2；RGB565+A8；LVGL 9 显示；BOOT/屏幕按钮顺序动作、结束待机。当前六花 84 骨、45 图集项、八表情、1.3 倍显示，原头发蒙皮保持。

其他 MCU/RTOS 的库构建入口和接入模板已提供；STM32、Zephyr、RT-Thread 未上板验证。不是 Spine 4.x 通用运行时；当前支持随项目提供的 Spine 2.1 格式子集。版本号表示可复现开发基线，不表示稳定 ABI 或任意资源安全加载。

当前板上约 10 FPS；胜利动作放大后在 20 Hz 主机采样中有三帧碰屏幕边缘。详见 VALIDATION.md。
