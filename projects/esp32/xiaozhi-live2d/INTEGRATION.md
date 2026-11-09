# ESP32-S3 小智 + Live2D 整合说明

2026-11-05 用户要求 BOOT 原切换动作改为 AirPods 模拟广播；三角色配置增加 NimBLE 广播角色和有限时按钮演示。最新状态见 BOX3_RESOURCES.md 顶部；无配套 App、无耳机音频连接实现。

2026-11-03 后续用户明确授权 BOX3 烧录，并最终选择 DS 鲸鱼娘 / ATRI / 六花、双固件槽。新增独立 `esp32-box3-trio` 配置，按角色轮换、可关闭内置 Spine、三模型专用资源槽及定向 OTA。原双槽资源入口保留。本次已不只是字节不变迁移；具体布局、测试及最新设备状态见 [BOX3_RESOURCES.md](BOX3_RESOURCES.md) 顶部。

2026-11-03 平台整理：BOX3 的包解析/选择头文件移到 `core/resources`、倾斜算法移到 `core/picture`，字节不变，旧 include 保留链接；`pet_assets` CMake 直接引用公共目录。未改板型、分区、模型、按键和 OTA 逻辑，未烧录。构建与主机回归见 [平台验证](../../../ports/validation-2026-11-03.md)。

2026-10-30 后续已获明确烧录授权：按钮版通过实板三类切换及用户画面确认；随后按用户选择将内置Spine换为花园百合铃，保留Flash中的Klee与比格及背景。当前镜像、容量、测试和最终实物反馈以 [BOX3_RESOURCES.md](BOX3_RESOURCES.md) 顶部为准。

2026-10-30 用户追加按钮轮换三类宠物。仅 `esp32-box3-pets` 双击 BOOT 排队切换，复用小 Rikka 内置资源和原双模型槽；单击对话、长按配网不变。具体存储限制、OTA 配合方式和本轮验证见 [BOX3_RESOURCES.md](BOX3_RESOURCES.md)。本轮未烧录，不沿用历史实板结果。

2026-10-27 新增独立 [正点原子 BOX3 移植入口](BOX3.md)。下文既有实板与构建记录针对微雪 V1；BOX3 的配置、实现和验证状态单独记录，不互相替代。

整合于 2026-10-23，源于原 `xiaozhilive2d` 工作区；未修改原目录。

## 当前实际代码

- XiaoZhi v2.4.2 基线，ESP-IDF **5.5.5**。
- 微雪 AMOLED 1.8 **V1**（SH8601 + FT3168），16 MB Flash / 8 MB PSRAM。
- 板型 `waveshare/esp32-s3-touch-amoled-1.8-live2d`。
- 当前 `atri_runtime` 虽保留历史名称，CMake 实际嵌入 **Klee 的 kelit.moc3** 与 512 纹理，动作来自原模型曲线。
  ATRI 原始素材仍保留在本地素材目录。旧 `README.live2d.md` 的 ATRI 描述不是当前角色选择的依据。
- 小智负责唯一硬件初始化/共享 I2C/LVGL 管线，运行时负责模型；音频回调只输出嘴型包络。
- 保留 BOOT 对话开关、对话期间音频嘴型与非对话触摸/IMU互动，以及原分区设置。

原 README 记录 2026-10-11 已烧录，显示/触摸/IMU/配网启动通过；真实联网对话、嘴音同步和退出恢复
在该历史记录中仍为待验项目，不升级为本次已验证。

## 迁移处理

- 保留应用、网络/音频协议、板级逻辑和独立 `live2d_components/`。
- 原 `build`、`managed_components`、生成的 sdkconfig、原 Git 历史、日志、flash 备份和私有状态均未导入。
- 角色模型/纹理/背景及生成的 `klee_motions.h` 放在仓库 `.local/esp32/xiaozhi-live2d/`，工程用相对链接访问，均被 Git 忽略。
- `idf.sh` 和 `build-live2d.sh` 统一使用显式 `IDF_PATH` / `IDF_TOOLS_PATH` 或已激活环境；不再引用原电脑的 `.tools` 位置。
- XiaoZhi 原 LICENSE、Purism Core LICENSE、源文件版权和 `live2d_components/THIRD_PARTY.md` 保留。第三方角色与未单独授权的 renderer/示例源码不因此获得 MIT 授权；发布范围仍需逐项确认。

## 检查与构建

```sh
cd projects/esp32/xiaozhi-live2d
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

导入前文件哈希见仓库 `provenance/esp32-xiaozhi-live2d.json`；机器绝对来源在
`.local/imports/esp32-xiaozhi-live2d.json`。较早 README 中的历史状态以本文件和当前源码为准。

### 固件构建结果

本次迁移副本使用 ESP-IDF 5.5.5 完整编译通过。当前 Klee 应用为 5140208 字节（0x4e6ef0），
0x4f0000 应用槽剩余 37,136 字节，约 1%；后续扩展资源或代码前需先处理容量。
此为当前实际版本，不能沿用旧 ATRI 记录中16%的应用余量。未烧录。

## 共享源码与配网拆分

两条分支相同的AudioService、音频引擎、协议、WifiBoard和Settings／OTA／MCP／对话令牌已集中到根目录`link/xiaozhi`，工程通过相对链接编译同一份源文件。Purism核心同样链接到`core/live2d/purism`，各自渲染器与板级行为保持分离。

原`78/esp-wifi-connect 3.2.2`提取到`ports/esp-bsp/wifi`，`main/idf_component.yml`通过override_path实际引用。已解析组件版本固定，原锁保存在`dependencies.source.lock`；带本机路径的生成锁不提交。V1是74项组件加IDF，S31是62项组件加IDF。没有修改原文件来源哈希；V1原锁的记录路径随归档文件改名，来源路径和摘要保持原样。

拆分未改变网络协议或配网行为；现有网络代码依然依赖小智应用，不宣称已经得到平台无关的Link SDK。具体流程与待解耦点见根目录`docs/xiaozhi-research.md`。

最终去重：application/display/led/boards/resources中的相同文件集中至小智专区；两分支相同的LVGL renderer源码集中到core/live2d/renderers/xiaozhi-lvgl。不同启动main.cc、CMake、Kconfig、分区和依赖声明保留。文件内容未改，旧路径均为仓库内相对链接，映射可通过根verify检查。

2026-10-28 用户追加三后端与模型/背景 OTA。新增独立 `esp32-box3-pets` 入口，当前实施及验证边界见 [BOX3_RESOURCES.md](BOX3_RESOURCES.md)。旧 V1/BOX3 Live2D 入口保留，不能用新增主机验证代替实板结果。

2026-10-28 用户追加帧序列长按跳跃2秒后二维拖拽。纯布局/合成与手势在 `core/picture`，资源适配调用，原帧动作表未变；详细边界见 [BOX3_RESOURCES.md](BOX3_RESOURCES.md) 和 [架构复盘](../../../docs/box3-port-lessons.md)。
