# 帧序列宠物：基础后端

帧序列是与 Live2D、Spine 并列的一条主线。当前可用实现是 ESP32-S3 AMOLED V2 上的 EAF 宠物：**73 帧、11 行动作、16 向视线**，含触摸、拖拽、长按、BOOT、IMU 与待机调度。

## 从哪里改

| 工作 | 位置 |
|---|---|
| 帧索引／动作时长 | `core/picture/pet_model.c`、`pet_model.h` |
| 输入优先级／动作切换 | `projects/esp32/frames/main/pet_controller.c` |
| IMU 处理 | `projects/esp32/frames/main/pet_motion.c` |
| 屏幕／BSP／EAF 播放接入 | `projects/esp32/frames/main/pet_board.c` |
| 素材生成 | `projects/esp32/frames/tools/build_eaf.py` |
| 资源、帧数、分区等校验 | `projects/esp32/frames/tools/validate_project.py` |
| 第 73 帧解码修复 | `projects/esp32/frames/patches/` 与 `tools/apply_eaf_patch.py` |
| 原始帧图、动画清单、EAF | `.local/esp32/frames/` |

## 上手顺序

1. 无开发板／无素材也可以先运行 `./petanything build core` 和 `./petanything test core`，验证实际帧时序模块。
2. 本机素材已恢复时，运行 `./petanything test esp32-frames`，检查 EAF 与固件约定。
3. 激活 ESP-IDF 5.5.5 后运行 `./petanything build esp32-frames`。
4. 替换宠物时，先准备有权使用的帧图和动作清单。阅读该工程 README、生成脚本与集成说明；用 Pillow 运行 `tools/build_eaf.py` 后重新校验，再构建。

生成器目前服务于现有动作行约定。新的帧数／动作分组需要同步修改帧模型、清单和交互映射，不声称能把任意 GIF 直接变成行为完整的宠物。不要将 EAF 当作 Live2D 骨骼模型。

完整资源保存在本机 `.local`；源码没有自动获得这些角色图片的公开分发许可。规划中的通用开放宠物包会以帧动画为基础能力，后续再加入可选的 Spine／Live2D 表现层。
