# Linux 适配框架

状态：**已有源码接入实际构建**。`x11/main.c` 是原有真实 X11 示例，旧 SDK 通过兼容链接继续使用；新增独立 CMake 入口复用 SDK 的 headless/X11、Core 和 probe。仍没有完整三后端 Linux 宿主。规则见 [ports 总览](../README.md)。

## 可复用的现有入口

| 内容 | 来源与状态 |
|---|---|
| Live2D SDK 与 ARM 交叉构建 | [RK3506 SDK 集成说明](../../projects/linux/rk3506-live2d/INTEGRATION.md)；交叉库与 probe 不等于完整屏幕应用 |
| X11 显示示例 | [linux_lvgl_x11](../../projects/linux/rk3506-live2d/examples/linux_lvgl_x11)；有模型加载、时间和显示代码 |
| 无窗口显示层验证 | [linux_lvgl_headless](../../projects/linux/rk3506-live2d/examples/linux_lvgl_headless)；无窗口 flush 不证明模型画面显示 |
| 桌面构建导航 | [desktop](../../projects/desktop/README.md)；与 RK 共用 SDK 和构建目录，不同时写同一输出目录 |
| RK 屏幕/触摸基线 | [rk3506-st7796](../../boards/rk3506-st7796/INTEGRATION.md)；仍需接持续渲染与逻辑输入 |
| 公共渲染和交互算法 | [core](../../core/README.md)；逐目标编译，不能复用 Xtensa 二进制库 |

## 待接入职责

| 职责 | 当前缺口 | 审计关联 |
|---|---|---|
| 运行环境 | 给混合依赖模块接正式时间、分配、同步与退出机制；测试 stub 不算实现 | G01 |
| 存储 | 文件/SD/eMMC 的资源读取、缓冲所有权、配置保存及失败恢复；现有 Flash mmap 不能只改路径 | G03、G10 |
| 显示与输入 | 将现有示例/板基线接到一致的帧提交与触摸/按键流程，保留像素格式与坐标转换 | G02、G04 |
| 网络 | 为选定的小智或独立 Agent 通道接 Linux 网络与配置，保持两套协议独立 | G06、G09 |
| 音频 | 录放音、编码、缓冲及安全退出；不能把电脑音频发送工具算作设备端小智实现 | G05 |
| 电源与更新 | 按设备能力实现电源控制；应用/内容更新独立于系统引导 | G07、G08、G10 |

各项源码证据见 [平台依赖审计](../../docs/design/portable-platform/platform-dependency-audit.md)。本次没有新增音频/网络库或占位函数；已接入的构建与源码关系见 [INTEGRATION.md](INTEGRATION.md)。

## 后续接入顺序

先从已有 SDK 选一个宿主显示路径，接资源读取、单调时间和输入；明确正常退出与失败释放后，再扩展三后端及可选语音/联网。SD 或 eMMC 可通过挂载后的文件系统提供资源，但通用安装事务仍待实现。

## 实际构建入口

在 Linux 环境从仓库根执行：

```sh
python3 tools/petctl.py build port-linux
python3 tools/petctl.py test port-linux
```

输出为 `build/ports-linux/`，默认无模型 headless 与帧契约测试，模型 probe 已编译。可选 X11 使用独立目录：

```sh
cmake -S ports/linux -B build/ports-linux-x11 -DPA_DESKTOP_DISPLAY=x11
cmake --build build/ports-linux-x11 --parallel 4
```

可见程序为 `build/ports-linux-x11/sdk/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11`。它沿用相对模型路径，运行时工作目录应为 `projects/linux/rk3506-live2d`，需有 X11 显示及对应素材；根 test 不自动打开窗口。可选模型测试通过 `-DPA_TEST_MODEL=/absolute/path/model.moc3` 添加。

旧 `rk3506-live2d`/`desktop-live2d` 入口保留。Linux 新入口在非 Linux 目标上明确报错；本次不把 macOS 验证算作 Linux 实测。
