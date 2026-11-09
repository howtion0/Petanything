# 平台接入 · 搬源码，也接构建

用户要求按 ESP、Linux、macOS、Windows、RT-Thread、FreeRTOS 组织现有代码时读取。单纯整理不创建缺失驱动或新的通用 OSAL。

## 先确定可共用的边界

纯包头解析/选择位于 `core/resources`，图片布局、手势和倾斜算法位于 `core/picture`。Flash、NVS、HTTP、板级传感器采样仍在 `ports/esp-bsp`。提取几个头文件不代表资源生命周期已经完全解耦。

保留小智完整应用入口和独立 Live2D Agent；不要因为都有 Wi-Fi/MQTT 就合成同一协议栈。FreeRTOS 的任务、同步和驱动依赖不能靠把文件复制进 Linux 工程来解决；仅连接公共库也不是内核移植。

## 复用必须有实际消费者

| 已有接入形式 | 检查方法 | 保留的边界 |
|---|---|---|
| ESP 组件直接包含 core | 看组件 CMake 和真实固件构建 | 根目录叫 `esp-bsp`，底层仍是 ESP-IDF |
| Linux/macOS 引用既有 SDK | 用独立输出目录构建实际 headless/X11/probe | macOS headless 成功不等于 Linux 窗口或桌宠成功 |
| Windows 接公共 core | 检查实际 CMake 目标与本机编译 | 缺 Windows 编译证据时不能声明已支持 |
| RTOS `core.cmake` 接已有库 | 消费工程编译公共头和库，关闭主机测试目标 | 主机接线检查不是 RTOS 交叉编译/BSP/驱动 |

迁移文件先记摘要，旧入口用仓库内相对链接并登记 `catalog/source-layout.json`；保留各自资源与生成上下文。只有内容一致的文件去重，功能相似而实现不同的入口单独保留。以后按需求修改共享文件时，记录受影响消费者，不再把内容称为字节不变。

## 路径更名容易遗漏的地方

核对组件路径、兼容链接、测试 include、目录索引、文档、生成依赖锁。根 `ports/esp-idf` 更名 `ports/esp-bsp` 不要求重命名上游 SDK 内部目录、依赖包或官方网站中的 ESP-IDF。

生成的本地锁可能仍指向旧 Wi-Fi 路径；确认原因后只修复该路径，保留版本和依赖内容摘要、原来源锁。不要为让配置通过关闭依赖检查。

来源摘要保持不变；路径迁移遵循仓库已有登记方式，源码有意修改记录在 `catalog/integration-changes.json`。最后运行真实 `petctl` 入口、doctor/verify 与受影响测试；未实现能力列入各平台说明和机器导航，不能用成功的错误主机拒绝测试冒充目标平台构建。
