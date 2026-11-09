# 架构总览

OpenLive2D SDK 按层拆分。每一层只负责自己的职责，并通过清晰接口和相邻层交互。

## Core 层

`common/core/` 提供 Cubism Core 兼容 API/ABI。

职责：

- 加载并初始化 `.moc3` 模型数据。
- 根据参数计算 drawable 顶点、透明度、渲染顺序、mask、颜色等数据。
- 提供 Framework 需要调用的 Core 兼容函数。
- 不依赖 renderer、display、文件系统、OS 或具体硬件。

当前默认后端：

- `common/core/purism`：开源 PurismCore，已经包含兼容 Cubism Native Framework 5-r.5 的 dynamic drawable flags 修复。

预留后端：

- `common/core/official`：可选官方 Core 后端。
- `common/core/test`：测试用确定性后端。

## Framework 层

`common/framework/` 负责 Core 之上的 Live2D 运行时逻辑。

职责：

- 解析 `model3.json`。
- 管理 `.moc3`、纹理、motion、expression、physics、pose、user data。
- 每帧更新参数。
- 执行动作、表情、物理、眨眼、呼吸、口型、看向输入等逻辑。
- 向 renderer 提交 drawable 数据。

当前参考实现：

- `common/framework/cubism-native`

未来轻量实现预留：

- `common/framework/openlive2d-lite`

## Renderer 层

`common/renderers/` 把 Framework 输出的 drawable 数据转换为像素或硬件绘制命令。

职责：

- 按 render order 排序。
- 处理纹理采样、UV、三角形索引、透明度、blend、culling、mask、multiply/screen color。
- 输出到 framebuffer、纹理、硬件图层或 display surface。

当前实现：

- `common/renderers/opengl/cubism-native`

预留实现：

- `common/renderers/lvgl`
- `common/renderers/software`
- `common/renderers/null`

## Display 层

`common/display/` 负责最终显示输出。

职责：

- 提供 framebuffer 或 scanout target。
- 管理像素格式、buffer swap、flush callback、显示时序。
- 接入 Linux fbdev/DRM/SDL、LVGL display driver、MCU LCD 控制器或自定义硬件。

## Port 层

`ports/` 负责平台基础服务。

职责：

- 内存分配。
- 对齐分配。
- 时间/tick。
- 日志。
- 文件或资源访问。
- 可选线程和同步。
- 编译器/CPU 差异。

## Board 层

`boards/` 负责具体板级配置。

职责：

- 选择 CPU、架构、工具链。
- 选择启用哪些 SDK 组件。
- 设置内存预算和显示能力。
- 设置默认 renderer、display、driver、module。
