# 数字资产目录与分辨率

2026-11-03：[BOX3 六份素材集合](collections/box3-pets/README.md)集中提供原素材、设备包、分辨率和六花原 ZIP；本次板端最终选择 DS 鲸鱼娘、ATRI、六花，保留双固件槽。

这里集中浏览已经存在的Live2D、Spine与比格素材。`live2d/`、`spine/`、`picture/`是指向仓库`.local`数据的本地相对链接；工程继续使用原已验证路径。没有重新缩放或生成不存在的版本。完整工作区复制时需要带上`.local`，公开源码不包含这些角色文件。

尺寸表示纹理或图片像素，**不是模型在屏幕上的显示尺寸**。骨架本身没有固定像素分辨率；raw RGB565/A8另按对应图集、manifest或代码尺寸与字节数核对。逐文件尺寸、格式、大小和SHA-256见[catalog.json](catalog.json)。

| 类型 | 资产／版本 | 图集或纹理尺寸 | 本地入口 |
|---|---|---|---|
| live2d | ATRI | 256×256、4096×4096 | [ATRI](live2d/ATRI) |
| live2d | ATRI_lvgl_1024 | 1024×1024 | [ATRI_lvgl_1024](live2d/ATRI_lvgl_1024) |
| live2d | ATRI_lvgl_2048 | 2048×2048 | [ATRI_lvgl_2048](live2d/ATRI_lvgl_2048) |
| live2d | ATRI_lvgl_256 | 256×256 | [ATRI_lvgl_256](live2d/ATRI_lvgl_256) |
| live2d | ATRI_lvgl_512 | 512×512 | [ATRI_lvgl_512](live2d/ATRI_lvgl_512) |
| live2d | Haru | 2048×2048 | [Haru](live2d/Haru) |
| live2d | Hiyori | 2048×2048 | [Hiyori](live2d/Hiyori) |
| live2d | Mao | 2048×2048 | [Mao](live2d/Mao) |
| live2d | Mark | 2048×2048 | [Mark](live2d/Mark) |
| live2d | Natori | 2048×2048 | [Natori](live2d/Natori) |
| live2d | Ren | 2048×2048 | [Ren](live2d/Ren) |
| live2d | Rice | 2048×2048 | [Rice](live2d/Rice) |
| live2d | Wanko | 1024×1024 | [Wanko](live2d/Wanko) |
| live2d | Yachiyo | 500×500、8192×8192 | [Yachiyo](live2d/Yachiyo) |
| live2d | Yachiyo_2048 | 2048×2048 | [Yachiyo_2048](live2d/Yachiyo_2048) |
| live2d | lian | 8192×8192 | [lian](live2d/lian) |
| live2d | lian_lvgl_1024 | 1024×1024 | [lian_lvgl_1024](live2d/lian_lvgl_1024) |
| live2d | lian_lvgl_2048 | 2048×2048 | [lian_lvgl_2048](live2d/lian_lvgl_2048) |
| live2d | lian_lvgl_512 | 512×512 | [lian_lvgl_512](live2d/lian_lvgl_512) |
| live2d | Klee 可莉 / xiaozhi-live2d | 512×512 | [klee-512-xiaozhi-live2d](live2d/klee-512-xiaozhi-live2d) |
| live2d | ATRI / xiaozhi-live2d | 512×512 | [atri-512-xiaozhi-live2d](live2d/atri-512-xiaozhi-live2d) |
| live2d | Klee 可莉 / esp32-s31-live2d | 512×512 | [klee-512-esp32-s31-live2d](live2d/klee-512-esp32-s31-live2d) |
| live2d | ATRI / esp32-s31-live2d | 512×512 | [atri-512-esp32-s31-live2d](live2d/atri-512-esp32-s31-live2d) |
| spine | rikka | 512×512 | [rikka](spine/rikka) |
| spine | rikka_yurine | 1024×512 | [rikka_yurine](spine/rikka_yurine) |
| spine | yurine | 1024×128 | [yurine](spine/yurine) |
| spine | gfl-medusa | 1024×128 | [gfl-medusa](spine/gfl-medusa) |
| spine | gfl-rvectoragent | 512×128 | [gfl-rvectoragent](spine/gfl-rvectoragent) |
| spine | gfl-yurine | 1024×128 | [gfl-yurine](spine/gfl-yurine) |
| picture | 比格多栋 / bigeduodong-expression-repair-v2 | 1536×2288 | [bigeduodong-expression-repair-v2](picture/bigeduodong-expression-repair-v2) |
| picture | 比格多栋 / bigeduodong-jumping-repair-v3 | 1536×2288 | [bigeduodong-jumping-repair-v3](picture/bigeduodong-jumping-repair-v3) |
| picture | 比格多栋 / 当前图集与73帧输入 | 1536×2288 | [bigeduodong-source](picture/bigeduodong-source) |
| picture | 比格多栋 / 固件EAF | 192×208／帧，73帧 | [bigeduodong-eaf](picture/bigeduodong-eaf) |
| picture | 比格多栋 / EAF还原预览 | 1536×2288 | [bigeduodong-qa](picture/bigeduodong-qa) |

## 当前使用与版本边界

- V1当前使用Klee的512纹理；S31保留Klee与ATRI素材，板级仍为屏幕启动模式。两份Klee元数据引用8192原包，但固件目录只有512转换结果；本轮在相关源目录中未找到原8192源包，不把它标记为已收齐。
- ATRI原包与256／512／1024／2048转换版本、lian原8192与512／1024／2048版本、Yachiyo原8192与2048版本均在上表保留；其他SDK模型也按实际尺寸登记。
- Spine六花原版512×512、六花／百合铃换皮1024×512、百合铃1024×128；制作源图也保留在各目录source／parts中，逐图尺寸详见JSON。
- 比格当前主图集1536×2288，单格192×208；73帧是固件选用数。历史表情修复和跳跃修复final版本另列，尺寸相同也保留不同内容版本。
- 图片头检查和文件存在不等于动画兼容性验证。模型JSON缺引用的列表保存在`missing_model_references`，尤其不要把固件裁剪子集当成完整编辑器工程。
- 原始来源和导入摘要沿用`provenance`及`.local/imports`；新增比格历史final版本记录在`.local/imports/asset-variants.json`。现有角色的再分发授权未因整理而改变。

## 新补充的获奖基线素材

[独立Agent的ATRI512](live2d/agent-atri-512)：原包512×512 RGB565+A8纹理、240×320背景、4段16kHz双声道s16le PCM均已保留。音频时长由字节数换算，详见catalog.json；没有将它们混为图片分辨率。
