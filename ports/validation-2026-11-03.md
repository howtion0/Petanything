# 现有源码接入验证（2026-11-03）

最初阶段是源码迁移、CMake 接线和本机验证。随后用户明确授权 BOX3 烧录，最终选择鲸鱼娘 / ATRI / 六花并保留双固件槽，新增 `esp32-box3-trio`；最新板端状态见 [BOX3 资源记录](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md) 顶部。日志保存在 `.local/validation/platform-ports-2026-11-03/`。过程中根 ESP 目录更名 `esp-bsp`，源码和测试路径已同步；嵌套 SDK 的 ESP-IDF 目录保留。

| 检查 | 结果与边界 |
|---|---|
| 注册与文档 | 最初 6 平台、17 个项目 ID、更名后 152 个本地链接核验通过；后续增加独立 trio 项目 |
| `doctor` / `verify` | 0 项缺失；3,016 个源码链接、7,583 个导入文件核对通过，0 项差异 |
| 五个迁移源文件 | 迁移时字节哈希不变，记录 `source-moves.json`；后续按用户需求修改公共 `pet_selection.h` 以支持逐角色轮换 |
| `build/test port-macos` | macOS 宿主构建通过；原帧契约、LVGL headless、显式选择的 Yachiyo 模型 probe 共 3 项通过 |
| `build/test core` | 原公共库构建及帧契约测试通过 |
| `build/test desktop-live2d` | 旧 SDK 入口回归通过，headless 与原模型 probe 均运行；证明旧路径继续有效 |
| `test esp32-box3-pets` | 74 项 unittest 与真实 Live2D smoke 通过，含包校验、倾斜/拖拽、切换、百合铃 8 动作 96 帧等价渲染；更名后已再次通过 |
| `build esp32-box3-pets` | 更名后的构建被后续角色需求取代并停止，没有最终成功结论 |
| `build/test esp32-box3-trio` | ESP-IDF 5.5.5 构建通过，应用 3,292,176 B；75 项 unittest、真实 Live2D smoke 通过，无内置 Spine 的三槽切换/定向上传/损坏恢复通过 |
| 真实 Spine 包 | 小 Rikka 16 动作、此次六花 8 动作与背景叠加检查通过；ASan/UBSan，释放后分配归零 |
| RT-Thread/FreeRTOS 库接线 | 在 macOS CMake 消费工程中分别编译公共库与公共头文件通过；确认没有启动主机测试目标，不是 RTOS 交叉编译或实板运行 |
| Linux/Windows 系统检查 | 在 macOS 上按预期拒绝错误目标；没有将 Mac 构建标为 Linux/Windows 成功 |

macOS 新入口使用独立缓存。默认配置只有无模型的 2 项测试；本轮通过 `PA_TEST_MODEL` 显式加入已有授权本地素材的 probe，才得到 3 项。headless 验证刷新、probe 验证模型解析/更新，它们都不证明桌面窗口或实际板端画面正常。

新增公共库头文件在消费工程中直接通过 `petanything_resources` / `petanything_picture` 的 include 路径编译，未借用 ESP-IDF include 或 stub。RTOS 消费工程仅是本机接线检查，未提供假 BSP、任务、显示或音频实现。

本轮没有 Linux、Windows 原生目标运行环境，也没有选定 RT-Thread/通用 FreeRTOS BSP。X11 真实代码已归位并保留原构建上下文，但本次未在 Linux 编译/打开窗口。Windows 仅接现有 core，其编译器兼容性仍待实测。没有新的六平台全部可用声明。

macOS 构建保留上游 LVGL 静态库重复链接提示，链接成功；未为消除提示修改第三方源码。

ESP 构建过程：首次等待依赖解析时因用户要求目录更名而停止；更名后的首次配置发现本地 `dependencies.lock` 仍指向旧 Wi-Fi 组件路径，配置失败。随后仅修正 V1/BOX3 与 S31 生成锁中的本地路径并备份，依赖版本/内容哈希未改；原 `dependencies.source.lock` 未改。`box3-build-final.log` 对应的重试随后被新角色需求取代；最终成功日志为 `box3-trio-build.log`，完整测试为 `box3-trio-tests.log`。没有修改厂商 SDK 或跳过依赖检查。
