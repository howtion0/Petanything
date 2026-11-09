# OpenSpineSDK

当前固化版本 **0.1.0**。从 [文档索引](docs/README.md)、[构建指南](docs/BUILDING.md) 和 [项目状态](PROJECT_STATUS.md) 开始。下文保留演示开发记录；最新资产入口以 docs/assets/pipeline.md 为准。

# OpenSpineSDK

纯 C99 的 Spine 2.1 骨骼播放器与 RGB565 + A8 软件渲染器。当前默认角色：小鸟游六花（AI 同人重绘，复用百合铃原骨架和动作）；保留角色：花园百合铃；参考板：Waveshare ESP32-S3-Touch-AMOLED-1.8 **V2**。

## 构建与运行

- ESP-IDF 5.5.5 六花新版：`./idf.sh -DOPENSPINE_CHARACTER=rikka_yurine build`
- 上一版简易六花：`./idf.sh -DOPENSPINE_CHARACTER=rikka build`
- 切回百合铃：`./idf.sh -DOPENSPINE_CHARACTER=yurine build`，随后执行烧录命令。
- 烧录：`./idf.sh -p /dev/cu.usbmodem1101 flash`
- 监视：`./idf.sh -p /dev/cu.usbmodem1101 monitor`
- 电脑：`cmake -S . -B build-host -DOPENSPINE_DESKTOP=ON && cmake --build build-host`
- 电脑验证：在 SDK 根目录运行 `./build-host/openspine_check rikka_yurine 1024 512`；百合铃运行 `./build-host/openspine_check yurine 1024 128`。

当前 idf.sh 使用本机已有 ESP-IDF 工具链，只在当前工程下生成构建和依赖缓存。迁移电脑时调整 idf.sh 中工具链路径。核心库也可以独立加入其他 CMake/交叉编译工程，不依赖 LVGL、ESP-IDF、FreeRTOS 或 SDL。

## 目录与边界

- include/openspine：C API，C++ 可通过 extern C 调用。
- common/runtime：固定 Spine 2.1 后端与播放器；当前不声称兼容 Spine 4.x。
- common/renderers/software：纯 C RGB565 三角形、透明混合；支持普通和加法混合。
- ports/esp-idf/components：相同核心源文件的 IDF 组件封装。
- boards/waveshare_s3_amoled_1_8_v2：通过 BSP 2.0.3 初始化 CO5300/CST820；屏幕旋转、触摸映射和 DMA。
- tools/pack_yurine.py：将游戏预乘 alpha PNG 转换成直通 RGB565 LE + A8。
- examples/desktop：逐动作采样边界、生成横屏 fit.h，并实际渲染所有动作。
- main：参考应用，双核任务、触摸动作和缓冲区所有权。

## 双核与缓冲

沿用所提供 OpenLive2D SDK 的 CPU1 模型计算/软件渲染，CPU0 提交/交互、PSRAM 三画布、内部 DMA 分块、完成信号量模式。V1 引脚与驱动没有沿用，硬件全部由微雪 V2 BSP 服务初始化。

CPU1：独占播放器可变状态，接收动作命令，更新骨骼，写当前可用画布，再交给 ready 队列。每帧让出 CPU，不关闭看门狗。

CPU0：LVGL task 处理触摸；present task 在 BSP LVGL 锁下更新图像、同步刷新。当前显示画布保持占用，直到下一张画布取代它，才归还 available 队列。三张画布均在 PSRAM。图像不可变数据指针始终有效，渲染任务不会覆盖正在显示的数据。

LVGL 合成缓冲在 PSRAM。flush 将逻辑 448x368 横屏映射到物理 368x448，顺便转换 RGB565 字节序，按 16 行写入两块内部 DMA buffer，每块 11776 字节。准备下一块期间 DMA 传输上一块；提交下一块前等待完成，最终等待最后一块完成后通知 LVGL。没有异步复用未完成 DMA buffer。

逻辑触摸坐标使用屏幕旋转的逆变换。IMU 不初始化。

## 交互和构图

上电直接循环待机，不自动演示。点击底部 Next action 按钮或按实体 BOOT 按钮，共用同一序号按固定顺序播放。百合铃顺序：attack → die → move → reload → s → victory → victoryloop → wait，之后从头循环。每个动作结束后回到持续待机；待机不会重置下一动作序号。点击角色本身不触发动作。

六花顺序：wave（挥手）、nod（点头）、walk（走路）、jump（跳跃）、cast（施法）、umbrella（持伞）、victory（庆祝）、tilt（歪头）、laugh（笑）、shy（害羞）、no_no（摇头）、bow（鞠躬）、dance（舞步）、sleepy（犯困）、power_up（蓄力）、wait（待机）。共 16 个动作，3 种头部表情，14 根骨骼、13 个绘制槽。属于可编辑的骨骼动画，并非预渲染序列帧。

六花图集 512x512（768 KiB RGB565+A8），源图、独立部件、JSON 骨骼均在 assets/rikka；用 tools/build_rikka.py 重建后运行主机检查以更新 fit.h。生成使用内置 image_gen，提示词与来源记录在 assets/rikka/source/。

百合铃图集保留原始 1024x128（384 KiB RGB565+A8）；没有不必要地放大纹理。所有动作以 60 Hz 扫描边界，统一缩放到 448x368 中的 400x300 安全范围，避免机枪、倒下和胜利动作被裁切。画布和纹理格式不同：画布只有 RGB565，透明度已合成到背景。

## 来源与限制

Spine C runtime 源码来自 EsotericSoftware/spine-runtimes 的 2.1.25 标签，保留其文件内许可证。二进制读取器来源 semgilo/spine-runtime-binary-c，经修正 nonessential 字段、蒙皮迭代、整数字节移位和临时字符串释放。SDK 名称不改变第三方运行时及角色素材的授权条件。

当前载入器用于本项目随固件嵌入、经主机验证的 2.1.27 素材；尚不是面向任意不可信 .skel 文件的安全解析器。应用不得直接加载网络未知骨骼。运行时使用全局分配器，初始化加载需串行；每个播放器的更新/绘制由单个线程拥有。

reference/ 保存所提供 SDK 的任务/移植参考。所有新增工程文件均位于本目录。

BOOT 使用板级 GPIO0 扩展（BSP 2.0.3 无按键接口），CPU0 每 10ms 采样、30ms 消抖，只触发按下沿。长按不连发；PWR 保持电源功能。

## 六花原骨架重绘版

默认 `rikka_yurine`：49 个图集部件，82 根骨骼、41 个槽，保留百合铃 8 个原动作的身体、四肢、网格权重、FFD 和绘制顺序。枪的整体、伞柄和伞身分别使用原 gun / gun1 / gun2 部件；动作内部名称仍为 attack、die、move、reload、s、victory、victoryloop、wait。原武器动作换成持伞演出。

头发保留分段加权发链，两侧长度缩为原来的 48% / 24%；帽子替换为黄色侧发带，原发箍位置改为有独立动作的呆毛。眼罩换到六花对应一侧。新躯干自带领结，隐藏旧领结叠层避免重复。

资源在 assets/rikka_yurine，1024x512 RGB565 LE + A8（1.5 MiB）。原百合铃与上一版六花均保留。`tools/spine21_to_json.py` 导出可编辑骨架；`tools/build_rikka_reskin.py` 打包新皮肤；打包后运行主机检查更新 fit.h。

生成使用内置 image_gen，源图、透明部件、参考布局与完整提示词在 assets/rikka_yurine/source/prompts.json。`logs/reskin-motion.gif` 是同一个 C 渲染器以 20 Hz 导出的电脑预览，不代表板子实际帧率。

## 当前版本：表情骨骼与原头发蒙皮

最新默认六花为 84 根骨骼、41 个槽。原 82 骨骼中，身体与全部八片加权头发网格的拓扑、权重和动作曲线保持不变；两侧发链长度调整仍保留。黄色发带绑定 bianziL 发根。

脸部按用户最后的动画画风重绘。192 顶点的面部蒙皮绑定 face、Leye1 下新增的 rikka_lid、mouth1 下新增的 rikka_mouth；眨眼由眼睑收合和闭眼贴图配合完成。新脸生成提示词在 assets/rikka_yurine/source/anime-face-mask-prompt.txt。

资源重建需依次运行 tools/build_rikka_reskin.py、tools/apply_mesh_face.py，再运行主机 openspine_check 更新 fit.h。不要使用早期完整头贴图方案的 apply_cute_head.py / apply_anime_head.py。

主程序改为三张 PSRAM 画布，分别供当前显示、排队和渲染使用；旧显示画布仍在同步刷新完成后才回收。实机待机约 13 FPS，上一双画布版本约 9–10 FPS；电脑 GIF 以 20 Hz 输出，不代表硬件帧率。

最新资源重建：先运行 tools/build_rikka_reskin.py，再运行 tools/apply_body_derived_face.py，最后运行主机 openspine_check 更新 fit.h。新脸来自 source/coherent-head-v2/fullbody-final.png 的整体设计，八种表情只替换脸；原头发网格与动作保持。主机 fit 对六花应用 1.3 倍放大。
