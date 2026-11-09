# PetAnything · ESP32 Spine

这是现有 OpenSpineSDK 0.1.0 的整理版：C99 Spine 2.1 播放器、RGB565+A8 软件渲染、Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 示例。核心不依赖 LVGL / ESP-IDF；显示和触摸由板级代码负责。

先读 [迁移与验证说明](INTEGRATION.md)。旧开发过程保存在 [历史说明](docs/history/README.original.md)，其中历史路径、素材位置和构建包装方式不再是本仓库入口。

```sh
# 在本目录执行，依赖已经整理到仓库 .local 中
cmake -S . -B build-host -DOPENSPINE_DESKTOP=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-host -j 4
mkdir -p logs
./build-host/openspine_check rikka_yurine 1024 512
```

纯库：`cmake -S . -B build-sdk -DOPENSPINE_LIBRARY_ONLY=ON` 后构建。ESP32：先激活 ESP-IDF 5.5.x，再 `./idf.sh -DOPENSPINE_CHARACTER=rikka_yurine build`。构建不会烧录设备。

Spine 运行时和演示角色保存在 `.local`，不包含在公开源码包中。缺失时用 `python3 scripts/restore_local.py --source /path/to/existing/spine` 从已有 SDK 恢复，或传入对应 CMake 路径。角色可选 `rikka_yurine`、`rikka`、`yurine`。
