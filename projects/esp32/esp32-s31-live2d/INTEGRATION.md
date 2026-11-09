# ESP32-S31 Live2D 整合说明

整合于 2026-10-23，源于原 `esp32s31` 工作区；未修改原目录。

## 当前实际代码

- 从 XiaoZhi v2.4.2 + Live2D 分支派生；板型 `espressif/esp32-s31-cb-v1-1-live2d`。
- 当前构建入口使用 **ESP-IDF 6.1 preview**（本地原工具链），不是父项目的 5.5.5。
  本机该 SDK 的源码树显示为未跟踪，Git HEAD不能证明整个SDK可重建；本轮使用现有本地预览SDK验证。
  保留原预览工具链需要的 `IDF_PYTHON_CHECK_CONSTRAINTS=0` 默认设置；如已安装完整6.1约束环境，可显式设为1。
- 当前 `config.h` / 驱动使用 **ST7796U 480 × 320 SPI** 显示，已不是旧文档中的 800 × 480 RGB 面板。
- `SCREEN_BRINGUP_ONLY=1`，音频返回 `NoAudioCodec`；构造函数暂缓触摸初始化。真实音频/触摸尚未恢复。
- 同时嵌入 ATRI 与 Klee；保留 12 MiB factory 应用分区和原 320 MHz / PSRAM 参数。
- 原文件夹中的引脚接线图一并保留。硬件参数、驱动与启动行为没有在此次整理中修改。

将原先写在通用 `sdkconfig.defaults.esp32s31` 的本板分区/板型选择移动至本板 `config.json`。
有效值相同，此调整消除了原始快照中 `test_chip_defaults_only_contain_target_overrides` 的失败，
避免选择其他 S31 板时继承本板分区。

这是显示启动验证中的实验分支；不能将 V1 的实板验证记录移用为 S31 的完整验证。
旧板 README 已加上当前配置提示，原 RGB 接线记录作为历史信息保留。

## 迁移处理

- 保留应用、网络/音频协议、板级逻辑和独立 `live2d_components/`。
- 原构建缓存、生成的 sdkconfig、Git 历史、日志、flash 备份和私有状态未导入。原 managed_components 中唯一被修改的 `78/uart-uhci 0.3.3` 已单独提取到 `.local/esp32/esp32-s31-live2d/uart-uhci`，通过 `components/78__uart-uhci` 相对链接及显式 override 使用；其余缓存不导入。
- 该 UART 组件的 GDMA 接口已按原工作区的修复适配 IDF 6.1。修复保存为 `patches/uart-uhci-0.3.3-idf-6.1-gdma.patch`；`tools/apply_uart_uhci_patch.py` 可检查/幂等应用。初次 fresh build 正是因此发现原组件缓存修改缺失，现已固化，未修改逻辑行为。
- 原62个组件版本已固定，原锁保存为 `dependencies.source.lock`；含本地路径的生成 `dependencies.lock` 被忽略。
- 角色模型/纹理/背景及生成的 `klee_motions.h` 放在仓库 `.local/esp32/esp32-s31-live2d/`，工程用相对链接访问，均被 Git 忽略。
- `idf.sh` 和 `build-live2d.sh` 统一使用显式 `IDF_PATH` / `IDF_TOOLS_PATH` 或已激活环境；不再引用原电脑的 `.tools` 位置。
- XiaoZhi 原 LICENSE、Purism Core LICENSE、源文件版权和 `live2d_components/THIRD_PARTY.md` 保留。第三方角色与未单独授权的 renderer/示例源码不因此获得 MIT 授权；发布范围仍需逐项确认。

## 检查与构建

```sh
cd projects/esp32/esp32-s31-live2d
python3 -m unittest discover -s scripts/tests -v
python3 live2d_components/atri_runtime/tests/run_smoke.py
./build-live2d.sh
```

前两条为主机检查（需 Python 3、Clang）；smoke 使用真实模型和 ASan/UBSan。
固件构建需先激活上述版本的 ESP-IDF，或显式设置环境变量。后续增量构建可用 `./idf.sh build`。
新电脑必须先按适用许可准备对应模型资源、背景和动作头文件，并恢复本地相对链接。
本工程的公共源码副本不包含这些私有资源。

## 本次验证

2026-10-23：64 项主机测试通过；真实模型 ASan/UBSan 检查通过，包括动作/嘴型/IMU变化、
对话输入隔离、延续触摸边沿、逐帧无分配，以及五个内存分配失败清理路径。
本次未重新烧录硬件。主机验证不能证明屏幕方向、触摸、音频、联网激活或长时间运行。

导入前文件哈希见仓库 `provenance/esp32-esp32-s31-live2d.json`；机器绝对来源在
`.local/imports/esp32-esp32-s31-live2d.json`。较早 README 中的历史状态以本文件和当前源码为准。

### 固件构建结果

提取原 UART GDMA 修复后，本次迁移副本使用本机 ESP-IDF 6.1 preview 完整编译通过。
应用 6418272 字节（0x61ef60），12 MiB factory分区。62项组件版本与原锁一致。
这是当前 `SCREEN_BRINGUP_ONLY=1` 的显示启动版本，不表示真实音频或触摸已恢复。未烧录。

## 共享源码与配网拆分

两条分支相同的AudioService、音频引擎、协议、WifiBoard和Settings／OTA／MCP／对话令牌已集中到根目录`link/xiaozhi`，工程通过相对链接编译同一份源文件。Purism核心同样链接到`core/live2d/purism`，各自渲染器与板级行为保持分离。

原`78/esp-wifi-connect 3.2.2`提取到`ports/esp-bsp/wifi`，`main/idf_component.yml`通过override_path实际引用。已解析组件版本固定，原锁保存在`dependencies.source.lock`；带本机路径的生成锁不提交。V1是74项组件加IDF，S31是62项组件加IDF。没有修改原文件来源哈希；V1原锁的记录路径随归档文件改名，来源路径和摘要保持原样。

拆分未改变网络协议或配网行为；现有网络代码依然依赖小智应用，不宣称已经得到平台无关的Link SDK。具体流程与待解耦点见根目录`docs/xiaozhi-research.md`。

最终去重：application/display/led/boards/resources中的相同文件集中至小智专区；两分支相同的LVGL renderer源码集中到core/live2d/renderers/xiaozhi-lvgl。不同启动main.cc、CMake、Kconfig、分区和依赖声明保留。文件内容未改，旧路径均为仓库内相对链接，映射可通过根verify检查。
