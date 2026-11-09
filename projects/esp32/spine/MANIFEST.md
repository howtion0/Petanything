# 源码结构

- `SDK_VERSION`：基线版本。
- `include/openspine`：C API，C++ 通过 extern C 调用。
- `common/runtime`：资源加载、骨架动画、渲染分发。
- `common/renderers/software`：RGB565+A8 三角形软件光栅化。
- 仓库 `.local/dependencies/esp32-spine/spine21`：本地旧运行时源码，保留文件内许可，不在公开源码包中。
- `ports/esp-idf`：IDF 组件接入。
- `boards/waveshare_s3_amoled_1_8_v2`：显示、触摸、BOOT 驱动。
- `main`：当前板演示和双核调度，不属于可移植 API。
- `examples/desktop`：主机检查与预览。
- `examples/portable`：无 OS 假设的调用模板。
- `cmake`：独立静态库、安装包和通用 GCC 交叉编译入口。
- 仓库 `.local/assets/esp32-spine`：演示素材；工程 `tools`：离线转换；`docs`：接口、构建和移植指南。
- `scripts/package_sdk.py`：白名单集成源码打包和 SHA256 清单；不含本地运行时或素材。
- `scripts/verify_host.py`：已有三角色主机检查的统一入口。
- `scripts/restore_local.py`：从已有 SDK 恢复本地依赖和素材。
