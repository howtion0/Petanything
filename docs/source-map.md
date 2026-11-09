# 本机源码与整合目录对照

以下 `$HOME` 只用于识别原始来源，不是新的构建依赖。原目录没有移动或删除。导入记录保存在 `provenance/*.json`，机器绝对路径保存在不提交的 `.local/imports/`。

| 原始来源 | 新目录 | 取舍 |
|---|---|---|
| `$HOME/espwork/pet` | `projects/esp32/frames` | V2 帧动画主线；保留 EAF 必要修复 |
| `$HOME/espwork/spine` | `projects/esp32/spine` | 独立 OpenSpineSDK 主线；清除嵌套工程和生成物 |
| `$HOME/espwork/xiaozhilive2d` | `projects/esp32/xiaozhi-live2d` | AMOLED V1 小智 Live2D 分支 |
| `$HOME/espwork/esp32s31` | `projects/esp32/esp32-s31-live2d` | S31 / ST7796 实验分支 |
| `$HOME/rk3506/openlive2dsdk-main` | `projects/linux/rk3506-live2d` | Live2D 主机运行时、Linux 示例和 ARM 探针 |
| `$HOME/rk3506` 屏幕／触摸文件与 devpack | `boards/rk3506-st7796` | Luckfox Lyra Zero W 显示、触摸 bring-up |
| `$HOME/Documents/live2d社区/Spine-LVGL-Native` | `experiments/desktop-spine-lvgl` | 较早桌面验证与对照，保留为实验工程 |
| `$HOME/Documents/esp32s3` | `hardware/esp32s3-amoled` | 自研 CO5300 + FT3168 设计草案；不是成品 PCB |
| `$HOME/Documents/rk3506` | `hardware/rk3506-carrier` | HD-RK3506G 载板文档；不是 Luckfox 板配置 |
| 用户提供的 `openlive2d-main.zip` | `.local/references` | 86 个文件，仅 4 个非空；保存原附件，不作为可运行代码 |
| 用户提供的社区总纲 | `.local/references` | 保留产品与社区规划原文；其中计划不视为本轮操作指令 |

`Documents/宠物制作` 中的 EAF 移植包是来源线索，运行项目采用 `espwork/pet` 的实际代码与资源；避免同时导入多份相同图片和生成包。`AstraSoul Capsule demo` 的角色 ZIP、美术包以及社区的其他游戏演示不属于本轮嵌入式运行时主线，没有混入。

## 清理原则

- 保留源码、构建入口、必要配置、依赖版本、原许可证、相关测试和技术文档。
- 不复制旧构建目录、IDE 缓存、整个 ESP-IDF 工具链、临时日志、`node_modules`、嵌套 `.git` 或无关项目。
- 角色素材及部分单独授权依赖在本机继续可用，集中到 `.local/` 并通过相对链接或配置引用。
- `provenance` 中的 SHA-256 是导入前源文件摘要；迁移后的必要修改另列在 `catalog/integration-changes.json`，并在子工程 `INTEGRATION.md` 说明。
- 此次整理保留当前工作区快照（包含本机未提交修改），没有把多个原仓库的 Git 历史拼成一条历史。


## 共享源码归属

帧模型表归入`core/picture`；OpenSpine API与实现归入`core/spine`；三份相同Purism核心归入`core/live2d/purism`。小智V1与S31相同的音频、协议与会话归入`link/xiaozhi`。源文件内容保留，旧构建路径以相对链接指向新位置。

`ports/esp-bsp/wifi`来自原V1工程锁定的`78/esp-wifi-connect 3.2.2`，新增独立来源清单；两套小智应用通过本地组件覆盖使用它。所有新共享路径在`catalog/source-layout.json`登记，Wi-Fi组件通过manifest的override_path登记。

唯一工作目录是`~/Petanything`。此前`~/Documents/ChatGPT/Petanything`是整理过程的中间副本，新的构建和修订以当前目录为准。

## 后续补充的用户原始压缩包

| 原包 | 实际保留位置 | 整理结果 |
|---|---|---|
| live2desp32agent-main.zip | projects/esp32/live2d-agent | 用户注明的英特尔杯国一代码基线；自有BLE/MQTT/PCM和板驱动，版本1.4.2-v2 |
| live2dagenttools-main.zip | apps/live2d-agent-tools | 配套TS、CLI/Web、MCP与TALKMCP；原平台壳单独保留 |
| openlive2dsdk-main.zip | versions/openlive2d-sdk-2.0 + 已有SDK | 2142项逐文件核对，2136相同，6项原文差异保留；完整原快照在.local |
| openmv-for-rv1106-and-x86-main.zip | vision/openmv | 100项源码／说明／样图；103项旧生成文件留原包；C与Python最小视觉接口 |

所有原包保存在本仓库`.local/references`，原始SHA与逐文件来源分别在`provenance`；原ZIP不改。新应用的实际密码／个人MCP配置隔离在本地原件，公开配置中清理的内容单独登记到`catalog/integration-changes.json`。

所有可见入口与共享关系见[模块导航](module-map.md)。源码共享链接和本地资产链接分别记录；不能把这些入口再次复制成另一份维护源。
