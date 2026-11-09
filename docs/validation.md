# 本轮整理的验证记录

日期：2026-10-23。工作目录：`/Users/howtion/Petanything`。本轮只做源码整理、主机检查与本地编译，未烧录、未部署启动脚本、未连接板端、未发布仓库。用户确认 RK3506 已跑通的基线继续保留；历史设备结论与本轮证据分开。

## 结果与证据

日志均在根目录 `.local/validation/`，属于本机证据，不随公开源码分发。

| 对象 | 实际验证范围 | 结果 | 主要日志 |
|---|---|---|---|
| Core 默认构建 | 无模型的帧模型与PurismCore；frames_contract | 通过，1/1 | `final-core.log` |
| Core 可选Spine | `PA_BUILD_SPINE=ON`编译；frames_contract | 通过；此CTests只有帧契约，不代表Spine行为测试 | `core-spine.log` |
| ESP32帧宠物 | 固件编译；EAF补丁与资源／交互契约检查 | 通过，73×192×208帧，949个RLE块 | `relocated-frames-firmware.log`、`final-frames-test.log` |
| 小智Live2D V1 | ESP-IDF5.5.5固件；共享源码和renderer提取后再次编译 | 通过 | `dedup-v1-build.log`、`final-shared-v1.log` |
| 小智Live2D V1主机 | 64项测试，真实模型ASan/UBSan | 通过；动作、嘴型、IMU、对话隔离、持触摸转换、无逐帧分配与5个分配失败路径 | `final-shared-v1-test.log` |
| 小智Live2D S31 | 本机ESP-IDF6.1 preview，原UART补丁；最终共享代码编译 | 通过，仍为SCREEN_BRINGUP_ONLY=1 | `dedup-s31-build.log`、`final-shared-s31.log` |
| 小智Live2D S31主机 | 64项测试，真实模型ASan/UBSan | 通过，覆盖边界同V1；不代表板端音频／触摸恢复 | `final-shared-s31-test.log` |
| 独立Live2D Agent | 原5.5.4工程在5.5.5兼容构建，含共享核心 | 通过；未运行无线音频或设备测试 | `dedup-agent-build.log` |
| Agent Tools | 原锁安装、TS构建／类型检查、JS语法 | 通过；不含Android／Electron构建或蓝牙发送 | `agenttools-install.log`、`agenttools-build.log`、`agenttools-test.log` |
| 两个MCP服务 | 本地initialize、tools/list，未调用工具 | 主MCP列出21项，TALKMCP列出3项，正常退出 | `agent-mcp-tool-list.json` |
| OpenSpineSDK | 主机SDK构建、三个皮套动作检查 | 32个动作通过：8＋16＋8 | `relocated-spine-build.log`、`final-spine-test.log` |
| 旧Spine桌面对照 | 无窗口构建、raster、Spine4.2与2.1模型渲染 | 通过，两个模型各4帧非空且动作变化 | `relocated-desktop-spine-build.log`、`final-desktop-spine-test.log` |
| 桌面／RK Live2D SDK | 原headless preset；LVGL缓冲输出与Yachiyo模型探针 | 本机macOS宿主通过，409个drawable；不是Linux x86窗口验证 | `final-desktop-live2d.log` |
| RK3506交叉产物 | 原Zig ARMv7脚本、核心／renderer静态库、probe ELF | 编译通过，ELF32 ARM EABI5；未上板执行 | `relocated-rk-armv7.log` |
| RK3506板级资料 | 原ST7796/FT6336U包摘要及3个Python脚本语法 | 通过；不触发SPI/I²C操作 | `final-rk-board.log`及原集成记录 |
| SDK2.0原始快照 | 独立原快照headless构建与运行 | 本机宿主通过；不是仅比较文件 | `sdk-v2-headless.log` |
| OpenMV原生ARM64 | 原完整CMake配置／编译 | 配置通过，编译失败：fmath.h旧ARM汇编约束不适用于AArch64 | `openmv-configure.log`、`openmv-build.log` |
| OpenMV macOS x86_64 C目标 | 原源码，CMake设置OSX_ARCHITECTURES=x86_64，target test_run | 构建及本机兼容运行通过；320×240样图识别2个圆 | `openmv-x86-configure.log`、`openmv-x86-build.log`、`openmv-x86-run.log` |
| OpenMV Python／RV1106 | 当前未建立匹配x86 Python开发库或RV1106工具链的验证环境 | 未验证；不能从C目标成功推断 | `vision/openmv/INTEGRATION.md` |

OpenMV输出的两个圆为 `(171,159,r=23)` 和 `(66,83,r=31)`。这是原样图、原阈值4000与半径15–80条件下的输出，不是通用准确率评估。原main.c在读图失败时也返回0，本次已检查实际加载与检测输出。

## 固件体积与配置边界

| 应用 | 最终本地应用文件大小 | 不能忽略的约束 |
|---|---|---|
| V1小智Live2D | 5,140,208字节，0x4e6ef0 | 0x4f0000槽仅余37,136字节，约1%；自动更新策略在应用里关闭 |
| S31小智Live2D | 6,418,272字节，0x61ef60 | 12MiB factory，标准双OTA槽未配置；NoAudioCodec与暂缓触摸仍保持 |
| 独立Agent | 3,799,664字节，0x39fa70 | IDF5.5.5兼容构建；原依赖锁5.5.4另存；未做板端回归 |

未为了构建通过换板型、扩应用分区、替换屏幕或补写缺失运行功能。V1、V2、S31与RK3506配置分别保留。各固件的flash命令可能由ESP-IDF构建日志自动打印，但本轮没有执行。

## 源码、资产与去重完整性

- `provenance`记录原摘要；66个导入后有意修改单独登记，未用新摘要覆盖原记录。共享源码只改变组织方式，字节一致的文件可直接验证。
- 最终检查3,004个共享源码映射和7,583个导入文件，0项差异。该数量是链接数，不是功能数或测试数。
- 原来源目录抽取范围内6,069个原文件再次核对，0项变化。四个新增ZIP与保留原件摘要一致。结果：`final-integrity-audit.json`。
- 35组数字资产、638个逐文件摘要全部匹配；53个本地资源链接检查通过。Klee原8192引用缺失仍如实列出，未制造原包。
- 153个整理文档导航链接检查通过；剩余56组重复源码按上下文保留并记录原因。
- 根CLI已有4项测试通过：目标选择、无设备dry-run、越界路径限制与未验证板卡组合。它们不替代各应用测试。
- `doctor`只检查路径与工具可用性，不能由0缺失推断OpenMV ARM64能编译、模型能上板或许可证已确认。
- 公开候选文件的源码链接均在仓库内、无断链、不含指向.local的素材链接。验证副本在`.local/validation/source-only-final`，从Git未忽略候选文件复制，保留源码链接而不跟随资产链接；无.local条件下构建／测试默认Core。日志`source-only-final.log`与`source-only-final-inventory.json`。

完整公开发行前仍需选择实际发布范围和逐项许可。上述是源码边界检查，不能把它称为全面敏感信息或许可证认证。

## 复现入口

```sh
cd /Users/howtion/Petanything
./petanything list
./petanything doctor
./petanything verify
python3 tools/restore_local_links.py --check
python3 -m unittest discover -s tools/tests -v
./petanything build core
./petanything test core
./petanything test esp32-frames
./petanything test esp32-spine
./petanything test desktop-spine-lvgl
./petanything build esp32-live2d
./petanything test esp32-live2d
./petanything build esp32-s31-live2d
./petanything test esp32-s31-live2d
./petanything build esp32-live2d-agent
./petanything build live2d-agent-tools
./petanything test live2d-agent-tools
./petanything build desktop-live2d
./petanything test desktop-live2d
./petanything test rk3506-st7796
```

桌面和RK两个SDK入口共用build目录，不要同时构建。OpenMV的原生失败与x86 C验证命令见其INTEGRATION。独立Agent和OpenMV没有默认设备行为test，CLI会明确报告未定义，而不是返回一个空成功。

## 还没有证明的事情

没有新的板端方向、触摸、联网对话、音频延时、功耗、OTA更新、长期稳定性测试。没有Linux x86图形环境实测、没有RV1106摄像头、没有Android/Electron完整构建。小智上游其他板型不在本轮已验证范围。用户自己的Agent／SDK2.0包内未找到目标按键休眠和低电量调用链，这项继续标为未找到，而不是补写成已有功能。

## 2026-10-28 BOX3 后续开发验证

本节是用户后续明确授权的移植/烧录任务，与上文2026-10-23源码整理验收分开。规范工作区为`/Users/howtion/Petanything`，当前入口`esp32-box3-pets`，完整状态见[BOX3资源与验收](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md)。

- Live2D、Spine、73帧透明比格已完成实际模型OTA；Klee与鲸鱼娘同类更新、三后端之间更新时核对完整应用ELF摘要不变。
- 三类后端均做过背景“房间→测试图片→房间”；缺令牌/错接口/超大/坏摘要/截断/无效MOC六项板端拒绝保持活动资源不变。
- 用户确认原Klee显示/触摸和修正BOOT入口后的单轮小智对话。随后第二轮录音实际DMA分配失败并崩溃，已据栈余量归还8KiB片内RAM；重复会话修正版仍待用户复测，不能把一次对话成功写成完全稳定。
- 用户反馈比格过大后新增资源包尺寸，当前内部96×104、原帧192×208不变。SC7A20H是加速度计，已有芯片ID、校准和双向倾角实板记录；大小与实际方向待用户反馈，不能声称原QMI8658六轴行为全部迁移。
- 最新BOX3固件与V1回归交叉构建通过；65项既有测试、原Klee真实模型sanitizer、4项包检查、1项倾斜/布局sanitizer通过。Spine两模型24动作、鲸鱼娘双纹理有独立主机sanitizer记录。
- 最新导入完整性检查：3011链接、7583导入文件、91有意修改、0项差异；54本地资源链接检查通过。没有将这项检查当作整库许可证认证。

原始串口、精确ELF/BIN、更新before/after JSON与失败证据保存在`.local/validation/alientek-box3`。模型/依赖/私有Wi-Fi/令牌继续保持在`.local`。尚未完成断电写入试验、长期压力、功耗、摄像头及电池管理验证；正常重启和最终固件回归进度以项目状态表为准。


## 2026-10-28 图片拖拽与架构修正

用户明确追加长按跳跃2秒后进入四向拖拽。实际布局/透明合成提出到core/picture，新增无平台依赖的手势状态机，BOX3资源适配调用；原素材和帧表保持。

- `petctl test esp32-box3-pets`整套通过：65项原测试、真实模型sanitizer、4项包测试、加速度和手势/合成sanitizer。
- `petctl build esp32-box3-pets`成功；3,289,408字节应用，4MiB槽约22%余量。新ELF `511a6b510db02a317800ed5e70c66b845688adbbee79bdaf60dfbc9ffbdfa31c`。
- app-only写入校验通过，其他镜像与之前清单逐项比对未变；比格profile74与房间资源保留。正常受控重启前后固件/资源摘要与槽位一致，持续渲染，无panic/看门狗。
- `verify`为3011共享链接、7583导入文件、91项意图修改、0差异。Skill格式校验通过。
- 物理拖拽、大小/体感方向仍待用户确认；重复语音重开仍待验。先前单轮语音确认不能扩大。旧V1本轮未改调用链、未重烧；以前交叉构建结果保留。

原始证据在`.local/validation/alientek-box3/picture-drag-*`、`flash-picture-drag.log`与`resource-ota-board.log`；复盘见[移植经验](box3-port-lessons.md)。
