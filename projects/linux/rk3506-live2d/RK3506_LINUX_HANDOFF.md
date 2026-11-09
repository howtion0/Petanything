# RK3506 / Luckfox Lyra Zero W 接力文档

更新时间：2026-10-17

这份文档用于把当前 Mac 上的 OpenLive2D + Yachiyo 开发环境交接到 Linux 主机。目标板是 Luckfox Lyra Zero W（RK3506B，三核 Cortex-A7），外接 LCDWiki 3.5 英寸 ST7796 SPI 屏和 FT6336U 电容触摸。

## 一、当前已经完成

- 已把 `openlive2dsdk-main` 作为主工程保留。
- 已下载 `open-yachiyo` 的模型资源，并整理出板端使用的 `Yachiyo_2048`。
- 两张 2048×2048 纹理已经生成 RGB565 + A8 原始格式。
- Live2D 软件渲染器已修正为支持多纹理。旧的单纹理 API 仍然保留。
- Yachiyo 加载器优先读取 RGB565+A8，缺失时才回退到 PNG。
- 主机版 X11 工程已在 Mac 上编译通过。
- 已用 Zig 交叉编译验证 Core 和 RGB565+A8 渲染器可以生成 ARMv7 hard-float 目标文件。

资源位置：

```text
assets/resources/Yachiyo_2048/yachiyo.moc3
assets/resources/Yachiyo_2048/yachiyo.model3.json
assets/resources/Yachiyo_2048/textures_2048_rgb565a8/texture_00.rgb565
assets/resources/Yachiyo_2048/textures_2048_rgb565a8/texture_00.a8
assets/resources/Yachiyo_2048/textures_2048_rgb565a8/texture_01.rgb565
assets/resources/Yachiyo_2048/textures_2048_rgb565a8/texture_01.a8
```

## 二、接力包内容

保留源码、`Yachiyo_2048`、RGB565+A8、`tools/core_probe`、构建脚本和本文档即可。可以排除：

- `build/`：Mac 上的构建缓存，Linux 重新生成。
- `assets/resources/Yachiyo/`：原始 8192×8192 纹理，约 134 MB，板端目前不使用。
- `toolchains/*.tar.xz`：主机工具链不放进工程包。
- `*.corrupt`：之前失败的下载文件。

完整工程约 282 MB；排除上述内容后压缩包会明显变小。

## 三、Linux 主机准备

Ubuntu/Debian：

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git adb file python3 python3-pip pkg-config xvfb
cd openlive2dsdk-main
```

如果 `lib/vendor/lvgl/lvgl/CMakeLists.txt` 不存在：

```bash
./scripts/vendor/fetch_lvgl.sh v9.3.0
```

## 四、Linux 主机版验证

有桌面环境时：

```bash
cmake --preset linux-x86_64-lvgl_x11
cmake --build --preset linux-x86_64-lvgl_x11 -j"$(nproc)"
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 \
  --model Yachiyo_2048 --seconds 5
```

没有显示器时：

```bash
xvfb-run -a \
  ./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 \
  --model Yachiyo_2048 --seconds 5
```

主机 X11 程序只用于验证模型加载和软件渲染，不能直接刷 RK3506 的 ST7796。

## 五、Linux 下交叉编译 RK3506

### 方案 A：不装 SDK、不用 Docker，使用 Zig

Linux x86_64 主机下载：

```text
zig-x86_64-linux-0.14.1.tar.xz
```

Linux ARM64 主机下载：

```text
zig-aarch64-linux-0.14.1.tar.xz
```

安装后执行：

```bash
export ZIG_BIN=/opt/zig/zig
chmod +x scripts/build_rk3506_zig.sh
ZIG_BIN="$ZIG_BIN" ./scripts/build_rk3506_zig.sh
```

脚本使用：

```text
target: arm-linux-gnueabihf
cpu:    cortex_a7
fpu:    vfpv3-d16
abi:    hard-float
```

输出：

```text
build/rk3506-zig/openlive2d_core_probe
build/rk3506-zig/libPurismCore.a
build/rk3506-zig/libOpenLive2DRendererLVGL.a
```

检查：

```bash
file build/rk3506-zig/openlive2d_core_probe
```

期望看到 `ELF 32-bit LSB executable, ARM, EABI5` 和 `/lib/ld-linux-armhf.so.3`。

### 方案 B：使用 Luckfox SDK 自带 GCC

官方 Lyra SDK 工具链目录通常包含：

```text
gcc-arm-10.3-2021.07-x86_64-arm-none-linux-gnueabihf
```

编译器名称：

```text
arm-none-linux-gnueabihf-gcc
```

它通常位于：

```text
<Luckfox-Lyra-sdk>/prebuilts/gcc/linux-x86/arm/
```

当前接力方案优先使用 Zig，因为它不要求安装完整 SDK，也不要求 Docker。

## 六、ADB 部署与板端检查

```bash
adb devices
adb shell uname -a
adb shell uname -m
adb shell cat /proc/device-tree/model
```

推送 core probe：

```bash
adb push build/rk3506-zig/openlive2d_core_probe /tmp/
adb push assets/resources/Yachiyo_2048/yachiyo.moc3 /tmp/
adb shell chmod 755 /tmp/openlive2d_core_probe
adb shell /tmp/openlive2d_core_probe /tmp/yachiyo.moc3
```

检查显示、触摸、音频和 RGA：

```bash
adb shell 'ls -l /dev/spidev* /dev/i2c-* /dev/input/event* /dev/fb* /dev/rga 2>&1'
adb shell 'cat /sys/class/input/event1/device/name 2>&1'
adb shell 'cat /proc/asound/cards 2>&1'
adb shell 'dmesg | tail -100'
```

之前板端已观察到的关键设备是：

```text
/dev/spidev1.0       ST7796 用户态 SPI 输出
/dev/i2c-2           FT6336U 所在 I2C 总线
/dev/input/event1    edt_ft5x06 触摸输入
/dev/rga             RK3506 RGA2 2D 加速设备
/dev/fb0             板载 DSI framebuffer，不是外接 ST7796
```

如果设备节点编号发生变化，以重新检查的结果为准，不要硬编码 `event1`。

## 七、ST7796 + FT6336U 接线

下面按当前已经确认的 LCDWiki 模块顺序记录。`GPIO n` 是 RM_IO 逻辑编号，不是 Linux 全局 GPIO 编号；不要沿用之前错误的 `Pin 26` 标注。

```text
LCDWiki ST7796 模块                  Luckfox Lyra Zero W

1  VCC       ─────────────────────── VSYS / 5V
2  GND       ─────────────────────── GND

3  LCD_CS    ─────────────────────── GPIO 14 / RM_IO14 / SPI1_CSN0
4  LCD_RST   ─────────────────────── GPIO 3  / RM_IO3
5  LCD_RS    ─────────────────────── GPIO 2  / RM_IO2
6  SDI/MOSI  ─────────────────────── GPIO 9  / RM_IO9 / SPI1_MOSI
7  SCK       ─────────────────────── GPIO 8  / RM_IO8 / SPI1_CLK
8  LED       ─────────────────────── GPIO 4  / RM_IO4
9  SDO/MISO  ─────────────────────── GPIO 10 / RM_IO10 / SPI1_MISO

10 CTP_SCL   ─────────────────────── GPIO 1  / RM_IO1 / I2C2_SCL
11 CTP_RST  ─────────────────────── GPIO 6  / RM_IO6
12 CTP_SDA  ─────────────────────── GPIO 0  / RM_IO0 / I2C2_SDA
13 CTP_INT  ─────────────────────── GPIO 5  / RM_IO5

14 SD_CS     ─────────────────────── 不接
```

信号分类：

- LCD 显示：SCK、MOSI、CS，加上 DC/RS、RST、LED。
- 触摸：I2C 的 SCL、SDA，加上 INT、RST。
- `SDO/MISO` 只在需要从 LCD 读 ID/状态时使用；只写屏时可不接，但当前接线保留。
- `SD_CS` 是模块上的 SD 卡片选，不使用 SD 卡就悬空。
- VCC 接 VSYS/5V 前确认手上这块 LCDWiki 模块的 VCC 输入规格；逻辑信号保持 3.3V 电平。

## 八、设备树和 Overlay

当前初始方案不需要重新编译设备树：系统已经提供 `spidev1.0`、`i2c-2` 和触摸输入节点。ST7796 可以由用户态程序通过 SPI 初始化，FT6336U 可以读取 `/dev/input/event*`。

导出当前运行设备树：

```bash
adb exec-out cat /sys/firmware/fdt > live.dtb
dtc -I dtb -O dts -o live.dts live.dtb
rg -n "spi1|i2c2|ft6336|edt_ft5x06|spidev|rga" live.dts
```

如果系统没有 `dtc`：

```bash
sudo apt install device-tree-compiler
```

只有在设备节点不存在、引脚复用不正确或需要内核 framebuffer/背光驱动时，才修改设备树。Overlay 是运行时叠加设备树节点，不是普通应用程序；内核必须启用相应 overlay 支持。

## 九、ESP32 方案迁移到 RK3506

参考 `examples/esp32s3_touch_lcd_2_atri`：

```text
RK3506 CPU0：触摸事件缓存、SPI LCD 提交队列、音频采样
RK3506 CPU1：参数更新、csmUpdateModel、RGB565+A8 软件渲染
RK3506 CPU2：音频能量/嘴型、动作调度、网络或后台任务
```

不要让多个线程同时写同一个 `csmModel`。模型更新和渲染在同一任务中完成，渲染完的 RGB565 帧通过双缓冲队列交给 SPI 线程。这和当前 ESP32 工程的任务边界一致。

## 十、当前限制和接手后的顺序

- 多纹理已经修好，Yachiyo 的两个 texture 会按 drawable 的 texture index 正确选择。
- 软件渲染器还没有完整实现 Cubism clipping mask、multiply/screen blend、physics3 和 motion3 播放；Yachiyo 初版可能出现遮罩、物理摆动或动作不完整。
- RK3506 板端最终程序还需要补齐：`spidev1.0` 的 ST7796 初始化/刷屏、GPIO DC/RST/LED 控制、evdev 触摸坐标映射、双缓冲队列和 CPU affinity。
- RGA2 可以用于最终帧的旋转、缩放或颜色搬运，但不能替代 Live2D 三角形和遮罩软件渲染。
- 2048 双纹理原始内存约 24 MB；如果内存压力大，后续可改成 1024 或按区域流式读取。

推荐顺序：

1. Linux 上运行主机版 Yachiyo 验证。
2. 运行 `scripts/build_rk3506_zig.sh`。
3. 交叉编译并运行 core probe。
4. 用独立 ST7796 测试程序验证 SPI、DC、RST、LED。
5. 接入触摸 event 节点。
6. 最后把 Core、renderer、SPI 提交线程和触摸缓存合成板端程序。
