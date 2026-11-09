# 整理版边界

本工程选用 OpenSpineSDK 0.1.0（原 SDK 固化于 2026-09-06），保留纯 C99 核心、ESP-IDF 组件、V2 板驱动、主机检查和离线制作工具。旧 LVGL 桌面原型另放 `experiments/desktop-spine-lvgl`。两套工程的 SkeletonBinary 实现相同；SDK 的 Spine 2.1 runtime 中 Atlas.c、SkeletonJson.c 含后续修正，因此不直接替换成原型运行时。

## 可配置的本地资源

| 内容 | 默认位置（相对仓库） | 配置方式 |
| --- | --- | --- |
| Spine 2.1 运行时 | `.local/dependencies/esp32-spine/spine21` | CMake `OPENSPINE_RUNTIME_DIR` |
| 三个角色及制作源图 | `.local/assets/esp32-spine` | CMake `OPENSPINE_ASSETS_DIR`；主机和 Python 工具用同名环境变量 |
| 编译、检查输出 | 工程 `build-*`、`logs` | 本工程忽略规则 |

`python3 scripts/restore_local.py --source /path/to/existing/spine` 从已有 SDK 复制本地资源，已存在目录不会覆盖。可单独 `--assets-only`。还原需要包含后续修正的原 SDK；该脚本不把任意官方旧版本冒充本机已验证版本。

主机检查从本工程目录运行，会生成 `logs/*.ppm` 并更新 **本仓库本地副本** 的 `fit.h`。Python 制作工具也只写配置的素材目录。`tools/pack_yurine.py /path/to/yurine` 的输入目录已去掉个人绝对路径。

## 构建

```sh
cmake -S . -B build-host -DOPENSPINE_DESKTOP=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-host -j 4
mkdir -p logs
./build-host/openspine_check rikka_yurine 1024 512
./build-host/openspine_check rikka 512 512
./build-host/openspine_check yurine 1024 128
```

纯库使用 `OPENSPINE_LIBRARY_ONLY=ON`；仍需要单独许可的 Spine runtime。ESP32 固件先激活 ESP-IDF 5.5.x，再执行 `./idf.sh -DOPENSPINE_CHARACTER=rikka_yurine build`。CMake 默认资产根与 Python 环境变量分开配置；自定义路径时两者应指向同一目录。保留 16MB Flash 和 octal PSRAM 配置，硬件固定 V2 的 CO5300 / CST820。

## 本轮验证（2026-10-23）

验证结果见本目录 `VALIDATION.md`。不运行烧录、串口连接或原工程写操作。历史板端 FPS、动作和触摸记录保存在 `docs/history`；这些记录不能等同于本轮再次实机验证。

## 保留与排除

保留公共 API、核心、板级代码、工具和完整三角色制作链。未迁入旧构建目录、工具链、managed_components、原日志、reference/openlive2dsdk 重复副本、早期 `rikka_face_mesh_experiment`，以及完全不被本工程引用的 `third_party/esp_emote_gen_player`。

运行时许可证原文在本地依赖源文件内，说明保存在 `THIRD_PARTY_NOTICES.md`。游戏角色、同人素材与原骨架不等于获得公开再分发授权；`.local` 不纳入源码打包。旧二进制 reader 来自 semgilo/spine-runtime-binary-c，其独立再分发许可仍需核清，不能用仓库总许可证覆盖。当前只加载预先验证的内置资源，不面向未知网络 .skel 文件。

`python3 scripts/package_sdk.py` 只打包整理源码、文档和恢复脚本；不含本地依赖与资产，因此导出的包并非独立的即用 SDK。迁移前文件哈希和新文件路径见仓库 `provenance/esp32-spine.json`，机器相关绝对来源只保存在 `.local/imports/esp32-spine.json`。

统一回归入口：完成上述主机构建后，执行 `python3 scripts/verify_host.py`。
