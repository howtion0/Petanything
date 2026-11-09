# 验证记录

## 已完成

- ESP-IDF v5.5.5 / Xtensa ESP32-S3 交叉编译通过；16MB Flash、8MB octal PSRAM。
- 本机 C99 同源核心：全部 8 个动作按 60Hz 采样边界并渲染；ASan/UBSan 无报错，记录 logs/asan-final-check.log。
- 设备 CO5300 初始化成功；触摸通过 BSP 的 CST816S 兼容驱动识别 0x15、IC ID 183。
- 实机实际触摸事件已触发 s、attack、die、reload、victory、wait。
- 验证固件已完整执行全部 8 个动作；日志记录 ALL_ACTIONS_OK。
- 早期应用取消自动演示；最终按钮顺序版本见下文。
- RGB565 + A8 图集为 1024x128 / 384 KiB，转成直通 alpha；逻辑横屏 448x368。
- CPU1 渲染、CPU0 LVGL/触摸/提交，PSRAM 双角色画布，2 x 11776 字节内部 DMA 分块。
- 调整横屏旋转的读取顺序后，实机提交从约 122ms 降到约 52ms；渲染约 53–57ms，约 9–10 FPS。并未宣称达到 30FPS。
- 稳态空闲内部 SRAM 约 240KiB，PSRAM 约 5.84MiB。
- 烧录日志 logs/flash-idle.log 包含哈希验证与硬件复位成功；设备日志在根目录 log.openspine_yurine.*.txt。

## 适用范围

第一版是可移植 C 源码 SDK + 已验证的 macOS/ESP32-S3 后端；没有宣称 STM32/Zephyr 实机验证。Spine 2.1.27 角色验证完成，Spine 4.x 尚未加入此 SDK。旧版解析器目前只用于打包并验证的内置素材，不能当作任意文件的安全解析入口。

## 按钮顺序版本

最新固件改为屏幕 Next action 按钮与实体 BOOT 共用顺序游标，取消触摸角色随机触发。顺序为 attack、die、move、reload、s、victory、victoryloop、wait。BOOT 的 GPIO0 板级扩展参考同一 V2 板既有 pet_board.c，30ms 消抖、只检测按下沿。构建与烧录成功日志：logs/flash-both-buttons.log；上电串口确认保持 wait。两个按键的最终实物交替操作反馈待用户确认。

实体 BOOT 已实测连续触发 1/8 attack、2/8 die、3/8 move、4/8 reload、5/8 s、6/8 victory、7/8 victoryloop，且动作完成返回 wait。日志 log.openspine_yurine.20260905213643.txt。

## 六花 16 动作版本

- 原百合铃资源保留，通过 OPENSPINE_CHARACTER 构建选项选择。
- 六花为 AI 同人拆件，Spine 2.1 JSON，14 骨骼、13 槽、16 动作；512x512 RGB565 LE + A8。
- 同一 C 运行时 ASan/UBSan 检查全部 16 动作，60 Hz 采样边界后适配横屏安全范围。记录 logs/rikka-host-check.log，动作静帧总览 logs/rikka-actions-16.png。
- Xtensa ESP32-S3 交叉编译成功，日志 logs/rikka-idf-build.log。
- 本版本仍需实物逐个检查新增动作的主观观感；主机检查不能替代屏幕视觉确认。

- 六花固件已烧录，Flash 哈希校验成功，见 logs/rikka-flash.log。上电 READY actions=16 / wait；实物 BOOT 已依次触发 wave 至 bow，动作完成返回 wait，见 log.openspine_yurine.20260905215018.txt（工程历史文件名仍带 yurine，实际角色为 Rikka）。
- 六花待机 60 帧约 4.95 秒，约 12 FPS；render 约 27ms、present 约 55ms，内部空闲 SRAM 243228 字节、PSRAM 6561468 字节。

## 六花复用百合铃骨架版本

- 原 .skel 转为 JSON 后，8 个动作中点渲染逐像素一致；边界与时长一致，见 logs/reskin-roundtrip.log。
- 最终重绘版保留身体/四肢曲线、FFD、槽动画和绘制顺序，仅修改头发配件曲线及部分附件配置。自动逐字段核对 logs/reskin-retarget-check.json。
- ASan/UBSan 主机检查全部 8 个动作通过；60 Hz 扫描边界，另用同一 C 核心渲染 353 帧动画用于预览，见 logs/reskin-host-check.log 与 logs/reskin-motion.gif。
- 模型为 82 骨骼、41 槽；图集49部件，1024x512，1.5 MiB RGB565+A8。

## 最终表情蒙皮版本

- ASan/UBSan 验证全部八动作通过，另渲染 353 帧预览：logs/mesh-face-host-check.log、logs/mesh-face-motion.gif。
- 逐字段验证原身体/头发曲线与头发网格权重不变，新增脸部权重归一化：logs/mesh-face-binding-check.json。
- 修复 Spine 2.1 JSON 读取末帧 curve 时访问不存在缓动段导致的堆越界；末帧没有后续插值段，直接忽略其 curve。
- 交叉编译、Flash 哈希校验成功：logs/mesh-face-idf-build.log、logs/mesh-face-flash.log。
- 上电 READY actions=8 / wait，三画布版每60帧约4.63秒，即约13 FPS。空闲内部 SRAM 243096字节、PSRAM 4741832字节。串口日志 log.openspine_yurine.20260905224833.txt。
- 主机完成所有动作检查；最终实机屏幕观感仍由用户确认。

## 2026-09-05 面部结构对齐修正

- 保留新版动画画风，192 顶点面部网格将眼睛、眼罩、嘴对齐原骨架侧脸落点；没有整体镜像。
- 原头发网格/权重与身体、头发曲线逐字段比对通过，脸部权重和为 1：logs/aligned-face-binding-check.json。
- ASan/UBSan 全八动作检查通过，353 帧 C 渲染预览：logs/aligned-face-host-check.log、logs/aligned-face-motion.gif。
- IDF 交叉编译成功，烧录哈希校验通过：logs/aligned-face-build.log、logs/aligned-face-flash.log。
- 串口确认启动进入 wait，观察到 BOOT 顺序触发 attack、die 并各自回到 wait；约 12.5–12.7 FPS，PSRAM 空闲 4717536 字节。其余动作本轮只做主机验证。

## 2026-09-06 SDK 0.1.0 固化

- 主机独立静态库 configure/build/install 通过：logs/sdk-host-build.log。
- 外部 C++ 工程 find_package + OpenSpine::openspine 链接运行返回0：logs/sdk-consumer.log。
- Generic GCC toolchain 编译 Xtensa ESP32-S3 静态库成功，无LVGL/IDF依赖：logs/sdk-xtensa-build.log。
- ESP-IDF工程重构后构建通过：logs/sdk-idf-build.log。
- 六花新脸八表情、原头发蒙皮、1.3倍显示，八动作ASan/UBSan通过；最后加长闭眼停留后再次验证并烧录：logs/body-derived-host-check.log、logs/body-derived-flash.log。
- 加长闭眼前板端观察到全部八动作顺序触发，动作后回wait，约10FPS；记录log.openspine_yurine.20260905233616.txt。最终版仅改变眼睑时间，不宣称再次手动验证全部动作。
- 1.3倍下胜利动作有三帧触边（20Hz主机采样）；其他动作未触边。STM32/Zephyr/RT-Thread未实测。
