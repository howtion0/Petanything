# macOS 适配框架

状态：**已接入独立 CMake 构建**，复用现有 SDK headless、Core、渲染器、模型 probe 与帧契约测试。macOS 与 Linux 输出目录分开；仍没有统一的 macOS 三后端宠物应用。共同职责见 [ports 总览](../README.md)。

## 可复用入口

- [共享核心](../../core/README.md)：帧表、Live2D 核心，以及按依赖选用的 Spine；按目标架构重新编译。
- [桌面 SDK](../../projects/desktop/README.md)、[桌面验证说明](../../docs/desktop-live2d.md)：历史 macOS headless/模型探针验证可参考，但 headless 不等于可见桌宠。
- [Agent Tools](../../apps/live2d-agent-tools/INTEGRATION.md)：TS 协议、CLI/Web、MCP 与独立 Electron 壳；它们是控制端入口，不能当作完整宠物宿主。

## 待适配职责

| 职责 | 待完成内容 |
|---|---|
| 运行环境 | 核对 Apple Silicon/x86_64 目标、时间、分配、线程退出及所选运行时兼容性 |
| 存储与资源 | 接文件读取、配置/存档目录、资源所有权和更新恢复；不沿用 ESP Flash 槽地址 |
| 网络 | 按小智或独立 Agent 分别接传输和配置；现有 Linux BlueZ transport 不视作 macOS BLE 实现 |
| 显示与输入 | 选择实际窗口后端，接画面提交、缩放、鼠标/键盘及拖拽；Linux X11 示例不等于原生 macOS 窗口 |
| 音频 | 接录放音设备、权限、PCM/编码、缓冲和安全退出；现有发送脚本不替代设备端音频服务 |
| 电源与更新 | 处理应用挂起/恢复和资源更新；不把 ESP 深睡、PMIC 操作映射成电脑关机 |

## 构建与验收边界

已有入口从仓库根使用：

```sh
python3 tools/petctl.py build core
python3 tools/petctl.py test core
python3 tools/petctl.py build port-macos
python3 tools/petctl.py test port-macos
```

新入口 `port-macos` 输出 `build/ports-macos/`，直接组装已有 SDK 目标，不再和旧桌面/RK 入口争用同一缓存。旧入口仍保留，旧 preset 名称带 `linux-x86_64`；实际架构以产物为准。可选模型 probe 验证在配置时传 `-DPA_TEST_MODEL=/absolute/path/model.moc3`。默认 headless 仅验证 LVGL 缓冲刷新，不证明可见宠物窗口。

后续先接一条可见渲染与输入路径，再扩展可选语音、设备连接与安装。macOS 原生应用打包、签名和分发未在本框架实现。本次编译/测试结果见 [验证记录](../validation-2026-11-03.md)，未打包原生应用。
