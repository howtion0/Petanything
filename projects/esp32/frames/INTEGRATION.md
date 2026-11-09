# 帧序列宠物整合说明

整合于 2026-10-23。本工程保留原 `pet` 的 ESP-IDF 应用、完整状态机和 EAF 工具链。
原目录未修改。本次不烧录设备。

## 当前基线

- 微雪 ESP32-S3-Touch-AMOLED-1.8 **V2**，CO5300 + CST820 + QMI8658。
- ESP-IDF 5.5.5；16 MB Flash、8 MB Octal PSRAM；逻辑屏幕 368 × 448。
- 73 帧 EAF，192 × 208，11 行语义，含 16 向视线。
- BOOT > 触摸 > IMU > 待机优先级，保留原动画时序、触摸抢占、倾斜与防烧屏行为。

## 目录和依赖

`main/` 是应用源码；`tools/` 是 EAF 生成及合同校验；`patches/` 保存第 73 帧修复。
`assets`、`qa`、`source-package` 和 `components/espressif2022__esp_emote_gfx` 为本机相对链接，
目标集中在仓库 `.local/esp32/frames/`。它们均被 Git 忽略。原包及组件内许可证原样保留。

EAF 解码器原来直接改在 Component Manager 缓存内。现在使用显式 `override_path` 指向
独立本地组件；`idf.sh` 在构建前检查修复，避免重新下载依赖后丢失最后一帧。
只有 esp_emote_gfx 3.0.5 的已知错误表达式可由补丁脚本修改，未知版本拒绝处理。

原依赖锁保留为 `dependencies.source.lock`，其 19 项版本已固定到 manifest，避免迁移时
意外升级 LCD、触控或 LVGL。生成的 `dependencies.lock` 含本机 override 绝对路径，故不提交。
所有脚本从项目位置或显式环境变量解析路径，不再依赖原来的兄弟工作目录。

## 构建与检查

先激活 ESP-IDF 5.5.5，或显式设置 `IDF_PATH` 与 `IDF_TOOLS_PATH`：

```sh
cd projects/esp32/frames
python3 tools/apply_eaf_patch.py --check
python3 tools/validate_project.py
./idf.sh build
```

重建 EAF 需要 Pillow：`python3 tools/build_eaf.py`。该命令更新本地素材、元数据和 QA 图。

在新电脑上，需要按许可证准备相同源素材与 esp_emote_gfx 3.0.5，并恢复上述相对链接。
准备新的组件副本后运行 `python3 tools/apply_eaf_patch.py --component /path/to/component`，
再运行合同检查。当前公共源码树不携带这些本地资源；不能视为无素材依赖的固件发行包。

## 验证事实

- 本次迁移后的 EAF 补丁检查、73 帧/949 RLE 块、哈希、分区余量、输入优先级合同检查通过。
- 原 `AI_HANDOFF.md` 记录 2026-08-02 实板烧录、显示修复和触摸/IMU交互；属于历史证据。
- 原记录明确 30 分钟无人干预稳定性验收尚未完成。本次未替代该验收，也未重新烧录。
- 本次固件构建状态见本文件末尾的验证结果。

`provenance/esp32-frames.json` 记录导入前哈希；`.local/imports/esp32-frames.json`
记录机器来源。历史接力文档中较早的工具链路径与缓存修改方式已由本文件替代。

### 固件构建结果

本次在迁移副本上使用 ESP-IDF 5.5.5 完整编译通过，应用 428,688 字节（0x68a90），
与原记录的应用大小一致，应用分区余量约 92%。所有 19 项组件版本与原锁一致。未烧录。
