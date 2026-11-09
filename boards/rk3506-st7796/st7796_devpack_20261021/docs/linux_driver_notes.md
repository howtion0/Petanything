# Linux / 嵌入式开发说明

## 1. 设备节点检查

```bash
ls -l /dev/spidev* /dev/i2c-* /dev/input/event* /dev/fb* /dev/rga
cat /sys/class/input/event1/device/name
cat /proc/asound/cards
dmesg | tail -100
```

设备编号不能写死。应通过 `/sys/class/input/event*/device/name` 找到触摸设备，例如 `edt_ft5x06`，再决定使用哪个 event 节点。

## 2. 当前 RK3506 系统记录

之前在 Luckfox Lyra Zero W 上观察到：

```text
/dev/spidev1.0       外接 ST7796 用户态 SPI
/dev/i2c-2           FT6336U 所在 I²C 总线
/dev/input/event1    触摸输入（之前的编号）
/dev/rga             RK3506 RGA2 2D 加速
/dev/fb0             板载 DSI framebuffer，不是外接 ST7796
```

这些节点在换系统或重新配置设备树后可能变化，以现场检查结果为准。

## 3. 用户态 SPI 驱动结构

建议使用 `/dev/spidev1.0`，由程序负责：

1. 打开 SPI 设备。
2. 设置 mode 0、8 bit、初始 10～20MHz。
3. 通过 LCD_CS 选择屏幕。
4. 用 LCD_RS/DC 区分命令和数据。
5. 用 LCD_RST 完成硬复位。
6. 发送 `ST7796_Init.txt` 中的初始化命令。
7. 设置 `CASET`、`RASET`、`RAMWR` 后连续发送 RGB565 像素。

Linux `spidev` 只负责 SPI 时序；LCD_CS、LCD_RST、LCD_RS、LED 仍需要 GPIO 控制，除非这些信号已经由内核设备树和专用 panel 驱动接管。

## 4. 触摸读取

优先使用系统已经注册的 evdev：

```bash
evtest /dev/input/event1
cat /proc/bus/input/devices
```

如果没有内核触摸驱动，才考虑用 `/dev/i2c-2` 直接访问 FT6336U。直接访问时需要处理 FT6336U 的坐标寄存器、触摸数量、坐标翻转/旋转和中断。

## 5. 设备树检查

导出运行中的设备树：

```bash
adb exec-out cat /sys/firmware/fdt > live.dtb
dtc -I dtb -O dts -o live.dts live.dtb
rg -n "spi1|i2c2|ft6336|edt_ft5x06|spidev|rga" live.dts
```

如果系统没有 `dtc`：

```bash
sudo apt install device-tree-compiler
```

设备节点已经存在时，初版用户态屏幕程序不需要重新编译 DTS。只有 SPI 没有复用到对应引脚、I²C/触摸节点不存在、或需要内核 framebuffer/backlight 驱动时，才修改设备树或使用 Overlay。

## 6. 旋转和坐标

屏幕原生方向是 320×480。项目使用横屏 480×320 时：

- ST7796 使用 MADCTL 调整扫描方向。
- 触摸坐标也必须做同样的 90° 旋转。
- 如果出现“按下位置和显示位置不一致”，优先检查 X/Y 交换、X/Y 反向和屏幕旋转矩阵。

## 7. 相关 Live2D 资源

当前 OpenLive2D 工程使用 2048 双纹理和 RGB565+A8，总原始纹理约 24 MiB。内存不足时可把纹理降为 1024，或者实现分块/流式读取。RGA 可以辅助旋转、缩放和帧搬运，但不能替代 Live2D 三角形和 clipping mask 软件渲染。
