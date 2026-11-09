# PetAnything 集成说明：RK3506 Live2D

2026-11-03：headless 与 X11 示例的 `src/main.c` 分别逐字节迁入根 `ports/common/headless` 和 `ports/linux/x11`，原路径保留兼容链接，原 CMake 与素材相对目录不变。新增根 `port-linux`/`port-macos` 使用独立输出目录复用本 SDK，旧入口继续保留。源码关系、运行边界与验证见 [平台集成记录](../../../ports/INTEGRATION.md)。

此目录是已开发的 OpenLive2D SDK 快照，保留独立构建；原项目目录未修改。来源逐文件 SHA-256 见仓库 `provenance/rk3506-live2d.json`；绝对来源只保存在本机 `.local/imports/rk3506-live2d.json`。快照根没有统一 LICENSE，因此不能把整套代码重新声明为某个开源许可证。

## 已有实现与真实边界

- PurismCore、RGB565 + A8 软件渲染器、多纹理加载、Linux LVGL X11 模型预览、ARMv7 hard-float Core probe 交叉构建。
- 上游快照还包含 ESP32-S3 的 LCD/AMOLED 示例、动作编辑器和资产转换工具；暂时保留以保证引用闭合。
- `scripts/build_rk3506_zig.sh` 只生成 Core probe 和两个静态库，并没有生成可直接在 RK3506 屏幕运行的宠物应用。
- `boards/rk3506-st7796` 是仓库另一目录的独立屏幕/触摸验证代码。Live2D 到 ST7796 的持续显示、触摸映射、帧队列尚未整合。`examples/linux_fbdev` 只是说明占位。
- `RK3506_LINUX_HANDOFF.md` 是 2026-10-17 的历史交接，不代表本次板端实测。原目录存在 ARM ELF probe、Mach-O arm64 X11 可执行文件，证明保留过构建产物，但本轮未连接或烧录硬件。
- clipping mask、multiply/screen blend、完整 motion3/physics3 支持仍有缺口。

## 构建

在此子目录执行无模型显示层验证（实际为当前宿主架构，preset 历史名称仍含 x86_64）：

```sh
cmake --preset linux-x86_64-lvgl_headless
cmake --build --preset linux-x86_64-lvgl_headless -j4
./build/linux-x86_64/lvgl_headless/examples/linux_lvgl_headless/OpenLive2DLinuxLVGLHeadless
```

它只验证 LVGL RGB565 缓冲与 flush，不是 Live2D 画面验证。主机模型探针：

```sh
./build/linux-x86_64/lvgl_headless/tools/core_probe/openlive2d_core_probe assets/resources/Yachiyo_2048/yachiyo.moc3
```

Linux X11 模型预览需 X11 开发依赖和模型：

```sh
cmake --preset linux-x86_64-lvgl_x11
cmake --build --preset linux-x86_64-lvgl_x11 -j4
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model Yachiyo_2048 --seconds 5
```

交叉构建依赖 Zig 0.14.1，工具链不复制进仓库：

```sh
ZIG_BIN=/path/to/zig ./scripts/build_rk3506_zig.sh
```

输出为 `build/rk3506-zig/openlive2d_core_probe`、`libPurismCore.a` 和 `libOpenLive2DRendererLVGL.a`。这不是完整 RK3506 应用；部署命令只在历史文档中供人工参考。

## 素材与依赖

LVGL、GLFW、GLEW、stb、Cubism Native Framework、PurismCore 源码及其原有许可文件保留，未重新授权。PurismCore 的 MIT 许可不能覆盖 Cubism Framework 或模型。

所有 `assets/resources`、ESP32 示例嵌入素材和 Purism 测试模型存于仓库 `.local/assets/rk3506-live2d/`，由同名相对软链接供本机使用；对应链接被 gitignore。公开克隆不会带这些模型。需要用本人有权使用的模型重建目录，或恢复本机 `.local` 包。Yachiyo、ATRI、lian 等模型没有因此次整理而获得分发许可。测试模型的原始声明在 `common/core/purism/LICENSE_TESTDATA`。

本次只修正 ESP-IDF 备用环境路径为 `$HOME`，未重写 Core 或渲染器。来源 SHA-256 始终表示导入前文件；本说明、忽略规则及路径修复为集成修改。构建缓存不从原项目导入，新的本机验证日志放 `.local/validation/rk3506/`。

## 共享核心与基线说明

用户确认该RK3506项目已跑通，相关屏幕资料包已按截图SHA核对。本文的“尚未整合”仅指当前导入源码缺少统一的持续Live2D显示应用入口，不否定既有实板结果。本轮在新目录重新完成无窗口主机构建、Yachiyo模型探针和ARMv7交叉构建；没有新的板端测试。

Purism核心现位于根目录`core/live2d/purism`，此处`common/core/purism`为相对兼容链接；逐文件相同的ESP32核心也引用它。渲染器仍保留本工程实现。新的完整验证索引在根目录`docs/validation.md`。
