# 2026-10-23 迁移验证

在整理后的目录重新执行，原项目只读。

- Apple Clang / CMake Release 主机 C99 库与检查程序编译通过。
- `rikka_yurine` 8 动作、`yurine` 8 动作、`rikka` 16 动作逐动作边界扫描和实际渲染通过。
- Debug + AddressSanitizer / UndefinedBehaviorSanitizer 检查 `rikka_yurine` 全 8 动作通过。
- Generic GCC 工具链：Xtensa ESP32 静态库交叉编译通过，不需要 LVGL / IDF。
- 公开集成源码包检查通过，未包含角色、第三方运行时、日志或构建输出。
- Python 与 shell 脚本语法检查通过；迁移清单内原文件 SHA256 未变化。

复跑入口：完成主机构建后执行 `python3 scripts/verify_host.py`；ASan 构建可传 `--build-dir build-asan`。输出保存在被忽略的 `logs`，主机工具会更新 `.local` 中角色的 fit.h。

本轮没有重新构建整套 ESP-IDF 固件，没有刷写或连接设备。旧硬件记录见 [原验证记录](docs/history/VALIDATION.original.md)，不能作为本轮实机验证。Spine 4.x、STM32 / Zephyr / RT-Thread 未在本工程验证。
