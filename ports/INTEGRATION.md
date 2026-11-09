# 平台源码接入记录

日期：2026-11-03。范围：复用现有实现，建立实际源码和构建引用；没有实现新系统服务、驱动、网络协议或包安装器。

用户随后要求将根 ESP 平台目录改名为 `ports/esp-bsp`。已同步组件引用、测试路径、Wi-Fi 兼容链接及机器索引；provenance 只更新搬迁后的路径字段，原始 SHA 保持不变。嵌套原 SDK 的 ESP-IDF 组件目录、依赖包名称和上游网址保留。

后续用户明确要求烧录并选择鲸鱼娘 / ATRI / 六花、双固件槽，因此新增独立 `esp32-box3-trio` 配置，并扩展公共选择逻辑与 ESP 资源服务。此阶段不再是所有源码字节不变；旧入口保留，具体变更和本轮实板证据见 [BOX3 资源记录](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md) 顶部。

## 真实迁移

| 兼容入口（按最终目录名） | 实际源码位置 |
|---|---|
| `ports/esp-bsp/pet_assets/include/pet_package.h` | `core/resources/pet_package.h` |
| `ports/esp-bsp/pet_assets/include/pet_selection.h` | `core/resources/pet_selection.h` |
| `ports/esp-bsp/pet_assets/include/picture_tilt.h` | `core/picture/picture_tilt.h` |
| SDK `examples/linux_lvgl_headless/src/main.c` | `ports/common/headless/main.c` |
| SDK `examples/linux_lvgl_x11/src/main.c` | `ports/linux/x11/main.c` |

SDK 指 `projects/linux/rk3506-live2d`。以上文件迁移时字节不变，旧路径保留相对源码链接并登记到 `catalog/source-layout.json`；原 SDK 的 CMake、资源目录和工具调用上下文保留。没有把路径敏感的整套 SDK 复制到六个平台。

## 实际构建连接

- ESP-IDF：原组件继续编译 `pet_resources.cc`，直接包含 `core/resources` 和 `core/picture`；原固件入口与配置不变。
- Linux/macOS：各自 `CMakeLists.txt` 包含 `common/desktop.cmake`，调用原 SDK 的 Core、LVGL、渲染器、headless/X11 和模型 probe。根入口分别输出 `build/ports-linux`、`build/ports-macos`，不再共用旧 SDK 缓存。默认 headless；Linux 可显式选择 X11。
- Windows：`CMakeLists.txt` 调用原 `core/CMakeLists.txt`，只接已有公共库和帧契约测试，不声称实现了 Windows 窗口或完整应用。当前无原生 Windows 构建证据。
- RT-Thread/通用 FreeRTOS：各自 `core.cmake` 从已配置的 CMake BSP 接公共库，关闭主机测试；不是内核 port 或可启动固件。SCons BSP 尚无接线。

`core` 增加 `PA_BUILD_TESTS` 开关、`petanything_resources` 与 `petanything_picture` 头文件目标；默认根 core 行为仍构建原帧测试和 Live2D 核心。RTOS 包含接口只是库组合，没有伪造 RTOS API。

## 仍缺的实现

Linux/macOS 尚无完整三后端宿主、文件/SD 安装事务、小智设备端音频/网络接入；Windows 还缺平台构建验证及全部设备后端；RTOS 还缺选定 BSP、任务/驱动和实际固件。ESP-IDF 的 `pet_resources.cc` 仍混合渲染、资源激活及系统调用，不能把提取头文件理解为完成全量解耦。

各环境的命令与细项见其 README。实际验证记录另见 [本轮验证](validation-2026-11-03.md)，不要把构建声明、主机测试或旧日志当成新的板端运行。
