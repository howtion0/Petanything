# 架构与边界

```text
application -> public C API -> Spine 2.1 runtime -> software raster
application -> framebuffer presentation -> LVGL/display driver -> board
```

核心只使用 C99、标准 C 库与 libm，没有 ESP-IDF、LVGL、POSIX 文件系统、线程或 GPIO 依赖。资源以内存 buffer 传入。C++ 项目无需改核心语言。

`common/runtime/player.c` 当前包含动画和绘制遍历；尚未拆成可插拔渲染器接口。软件 raster 是唯一实现，不能用一个选项切成 GPU。LVGL 是展示渲染完成的 RGB565 图像，不参与 Spine 蒙皮计算。

平台负责资源读取、分配器、时钟、输出缓冲、锁、DMA 完成；board 负责特定面板、旋转、触摸与按键。当前 `main/main.c` 是 Waveshare 演示，448×368、三画布和双核任务不属于 SDK 通用要求。移植不要复制这些硬编码去核心。

全局分配器只能初始化一次。单个 player 的 update/render/bounds/play 需要串行访问。首次移植先采用单线程和同步显示，验证后再做并行流水线。
