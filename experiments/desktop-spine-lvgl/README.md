> PetAnything 整理版：先读 [INTEGRATION.md](INTEGRATION.md)。下列原开发说明中的 `vendor/`、`assets/` 已移至仓库 `.local`，实际路径以整理说明为准。

# Spine + LVGL 原生 C/C++ 示例

运行链路：Spine 4.2 数据 → spine-cpp 骨骼/网格/裁剪 → C 纹理三角形软件光栅化 → LVGL 9.2.2 image → 屏幕驱动。

应用入口与光栅化器使用 C99；Spine 适配层使用 C++17，并提供 C ABI。运行时无 JavaScript、Python、Unity 或浏览器。构建需要 CMake 和 C/C++ 编译器。Python 仅用于本机准备 CMake 或检查输出图像，不参与动画运行。

## 构建与运行

本机可直接执行 `./run_demo.sh`，自动构建并打开动画窗口。验证记录见 `VALIDATION.md`。

依赖位于 vendor；首次检出项目执行 `./fetch_deps.sh`。依赖保留各自的许可证。Spine 资源的导出主次版本应与运行时匹配，本示例固定 4.2。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSL_USE_SDL=ON
cmake --build build -j 4
ctest --test-dir build --output-on-failure
mkdir -p output
./build/spine_lvgl_demo \
  vendor/spine-runtimes-4.2/examples/spineboy/export/spineboy.atlas \
  vendor/spine-runtimes-4.2/examples/spineboy/export/spineboy-pro.json \
  walk output/spineboy 0.55 240 430 --window
```

关闭窗口结束。去掉 `--window` 可在没有桌面的环境中确定性渲染 120 帧，在第 0、30、60、119 帧保存经过 LVGL 显示回调的 PPM 文件。无窗口构建可省略 `-DSL_USE_SDL=ON`，不依赖 SDL。

参数依次是 atlas、json/skel、动画名称、输出前缀、缩放、屏幕 X、屏幕 Y；坐标指定骨架原点。替换为自己的资源时保持 atlas 引用的 PNG 相对位置。

## 在现有 LVGL 工程使用

```c
#include "spine_widget.h"
char error[512];
sl_player *player = sl_create(lv_screen_active(), 320, 320,
                            "hero.atlas", "hero.json", "idle",
                            error, sizeof error);
if (player) {
    sl_transform(player, 160, 300, 0.5f);
    /* 在 LVGL 线程/定时器里，以真实经过的秒数调用： */
    sl_update(player, 1.0f / 30.0f);
}
/* 删除父对象或屏幕前：sl_destroy(player); */
```

`sl_update` 更新动画、光栅化并标记图像失效；由现有 LVGL 主循环刷新屏幕。示例入口为了输出确定性帧使用固定时间步。窗口示例也采用固定时间步和延时，低性能设备上会变慢；生产集成应传入实际时间差。

## 支持范围与移植

- Spine Region、Mesh（包括权重和变形）、动画状态、裁剪由官方 runtime 处理。
- C 光栅化器支持普通、加法、正片叠底、滤色混合，亮/暗双色调，直通与预乘 Alpha PNG；共享三角形边只混合一次。
- 当前使用最近邻纹理采样、钳位寻址。没有双线性过滤、MSAA、GPU 加速或 atlas repeat wrap。
- 当前图像为不透明 XRGB8888，背景色为 `0x182431`。混合在该背景上完成；若要在任意 LVGL 控件上透明叠加，需另行设计透明合成策略，尤其 multiply/screen。
- 当前 PNG 解码使用 stb_image 和文件系统；MCU 可替换 TextureLoader 为 Flash/SD 资源读取。运行时需要 C++ 编译支持、堆内存和浮点运算。
- 480×480 动画像素缓冲约 900 KiB；桌面入口另有各 900 KiB 的 LVGL 绘制缓冲和输出缓冲，尚不包括纹理和骨架。1024×1024 RGBA 纹理本身占 4 MiB。
- 移植 MCU 时替换 main.c 的 flush 回调、时钟与文件读取，按设备 RAM 配置 LVGL 局部绘制缓冲；动画离屏缓冲仍按动画区域分配。不能从桌面验证推断 ESP32/STM32 的帧率，需要在目标设备测量。
- API 必须在同一个 LVGL 线程使用；动画对象必须先于父对象和 display 销毁。

## 代码位置

- `src/main.c`：LVGL 驱动与可选 SDL 窗口示例。
- `src/spine_widget.h/.cpp`：C ABI、Spine 加载、动画更新与 LVGL image 生命周期。
- `src/raster.h/.c`：纯 C 软件三角形光栅化器。
- `tests/raster_test.c`：接缝、绕序、混合、PMA 和边界检查。

官方参考：[Spine C++ runtime](https://esotericsoftware.com/spine-cpp)、[Spine 4.2 源码](https://github.com/EsotericSoftware/spine-runtimes/tree/4.2/spine-cpp)、[LVGL 9.2 文档](https://docs.lvgl.io/9.2/)。

## 免费官方角色验证

当前依赖已经包含下列 Spine 4.2.22 官方样例，均已在桌面 C/C++ + LVGL 中连续渲染 120 帧，并检查画面非空、动画帧有变化。对比图见 `output/cute-spine-preview.png`。

| 样例 | 骨骼总数 | 插槽总数 | 当前加载的 RGBA 贴图内存 | 说明 |
|---|---:|---:|---:|---|
| Chibi Stickers / misaki | 44 | 61 | 6.25 MiB | Q 版女孩，31 个动画；原 atlas 包含所有角色，当前 loader 会全部加载，S3 应先裁减资源 |
| Mix-and-Match / full-skins/girl | 143 | 80 | 2 MiB | 蓝发女孩，6 个动画；适合进一步测试皮肤、权重网格和约束 |
| Owl | 20 | 27 | 2 MiB | 猫头鹰，6 个动画；适合先验证较少骨骼的模型 |

这里的骨骼数是完整文件统计，不等于每个皮肤的活动骨骼数。贴图内存不含 PNG 解码临时内存、骨架对象和帧缓冲，不能据此直接判断目标板总内存。

```sh
./run_cute_demo.sh misaki
./run_cute_demo.sh girl
./run_cute_demo.sh owl
```

新增 `sl_set_skin(player, "misaki")` C 接口，成功返回 1、无效参数或不存在的皮肤返回 0，再调用 `sl_update` 刷新。桌面示例也可通过 `SL_SKIN` 环境变量选择皮肤；嵌入式直接调用接口即可。

素材来源：
- https://esotericsoftware.com/spine-examples-chibi-stickers
- https://esotericsoftware.com/spine-examples-mix-and-match
- https://github.com/EsotericSoftware/spine-runtimes/tree/4.2/examples/owl

样例可免费下载。各目录 `license.txt` 明确限制样例图片不得商用，再分发需附该许可证；运行时仍适用 Spine Runtimes 许可。这里只用作移植验证，不作为商业产品美术授权。

## 少前 Q 版：旧版 Spine 2.1 骨骼

运行 `./run_gfl_demo.sh`，默认播放随机选中的 Vector Agent / rvectoragent 的 wait 动作。
可切换：`./run_gfl_demo.sh move`（其他动作：pick、sit、lying）。
该角色来自本机用户素材目录的副本 `assets/gfl-rvectoragent`，65 根骨骼、37 个插槽、512×128 图集，版本 2.1.27。
使用独立目标 `spine21_lvgl_demo`：旧版 Spine C 运行时 → C 软件三角形绘制 → LVGL → SDL 桌面窗口。
窗口大小 480×480，角色放大 2 倍。PNG 按预乘 alpha 绘制，可用环境变量 `SL_PMA=0` 切换直通 alpha。
现有 Spine 4.2 目标保持独立。此次只验证本机；尚未在 ESP32-S3 上验证内存占用或帧率。
旧版二进制加载器的来源、修改和限制见 `src/spine21/README.md`。

当前选定设计角色：**花园百合铃（yurine）**。
运行 `./run_yurine_demo.sh` 播放待机；可传入 `attack`、`move`、`reload`、`victory`、`victoryloop`、`die` 或 `s`。
素材为少前联动 Q 版，包含眼罩、礼帽、双马尾及机枪。Spine 2.1.27，82 根骨骼、41 个插槽。

运行 `./run_yurine_all.sh` 可在同一个窗口依次演示百合铃全部 8 个动作；窗口标题显示中文动作名。每段重置骨骼，胜利动作留出完整 7 秒，演示结束后返回待机。
