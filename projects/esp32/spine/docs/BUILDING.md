# 构建入口

整理后的命令、依赖路径与恢复步骤见 [INTEGRATION.md](../INTEGRATION.md)。

核心需要 CMake >= 3.16、C99 编译器、libm 和单独许可的 Spine 2.1 runtime。素材制作工具需要 Python 3 与 Pillow；GIF 预览另需 NumPy。ESP32 固件需要 ESP-IDF 5.5.x 和组件管理器提供的 Waveshare BSP 2.0.3。

纯库配置与安装：

```sh
cmake -S . -B build-sdk -DOPENSPINE_LIBRARY_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-sdk
cmake --install build-sdk --prefix "$PWD/stage-sdk"
```

消费者 `find_package(OpenSpineSDK CONFIG REQUIRED)` 后链接 `OpenSpine::openspine`。交叉编译入口 `cmake/toolchains/generic-gcc.cmake` 不变；实际 CPU/FPU/ABI 参数由目标板决定。

本轮未烧录；历史实机验证见 `docs/history/VALIDATION.original.md`。
