# 旧桌面 Spine + LVGL 对照工程

这是原生 C/C++ 桌面验证工程，保留独立的 Spine 4.2 和 Spine 2.1 目标。主线 ESP32 SDK 位于 `projects/esp32/spine`。本工程用于桌面对照和光栅化回归，不能据此宣称 ESP32 或 RK3506 的板端性能。

依赖已精简复制到仓库 `.local/dependencies/desktop-spine-lvgl`：LVGL 9.2.2 核心、Spine 4.2 C++ runtime、Spine 2.1 C runtime、stb_image 与选定官方示例。游戏角色在 `.local/assets/desktop-spine-lvgl`。许可证随依赖保留。未复制 SDL 源码及所有其他运行时/大型样例/构建产物；SDL 窗口模式可使用系统 SDL2，或显式运行 `./fetch_deps.sh` 下载。

```sh
cmake -S . -B build-headless -DCMAKE_BUILD_TYPE=Release -DSL_USE_SDL=OFF
cmake --build build-headless -j 4
ctest --test-dir build-headless --output-on-failure
mkdir -p output
./build-headless/spine_lvgl_demo   ../../.local/dependencies/desktop-spine-lvgl/spine-runtimes-4.2/examples/spineboy/export/spineboy.atlas   ../../.local/dependencies/desktop-spine-lvgl/spine-runtimes-4.2/examples/spineboy/export/spineboy-pro.json   walk output/spineboy .55 240 430
```

自定义位置：CMake `SL_VENDOR_DIR`；演示 shell 脚本使用 `SL_VENDOR_DIR` 和 `SL_ASSETS_DIR` 环境变量。所有依赖下载固定到原项目使用的版本/提交，且只在显式执行 `fetch_deps.sh` 时发生。已补齐原脚本遗漏的 Spine 2.1 获取步骤；下载恢复流程本轮未联网重跑。

本轮无窗口构建和回归结果见 `VALIDATION.md` 开头。旧记录仍保留其历史含义。素材、许可证受限 runtime 不会被公开源码包纳入；特别是游戏 Q 版角色与官方示例图像需要各自授权，不能统一标 MIT。SkeletonBinary 的源头与限制见 `src/spine21/README.md`。

原始文件哈希见仓库 `provenance/desktop-spine-lvgl.json`。绝对来源仅保存在 `.local/imports/desktop-spine-lvgl.json`。

统一回归入口：完成上述主机构建后，执行 `python3 scripts/verify_host.py`。
