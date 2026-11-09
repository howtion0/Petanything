# 小智融合版 LVGL 渲染器

由两套小智融合工程逐字节相同的 `lvgl_renderer.c` 与头文件提取。原 ESP-IDF 组件路径通过相对链接编译这里，组件自己的 CMake 保留。

这是已有 CPU/LVGL 实现，不等于 SDK 多纹理版渲染器，也不替换独立 Agent 的 renderer。分别从完整应用构建和测试：`esp32-live2d`、`esp32-s31-live2d`。原上层许可说明见各应用 `live2d_components/THIRD_PARTY.md`；未新增统一许可。
