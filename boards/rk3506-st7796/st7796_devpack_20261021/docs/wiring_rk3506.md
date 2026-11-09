# Luckfox Lyra Zero W / RK3506B 接线记录

以下是当前项目使用的逻辑信号映射。这里的 `GPIO n` 是 RM_IO 逻辑编号，不是 Linux 全局 GPIO 编号。不要把旧记录中错误的 `Pin 26` 当作本模块连接依据；实际排针位置必须按手上 Zero W 的最新丝印和官方 pinout 核对。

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

## 连接数量说明

- LCD 显示：SCK、MOSI、CS，加上 RS/DC、RST、LED。
- LCD MISO：SDO/MISO，用于读 LCD 状态/ID；只写屏时可以不接。
- 触摸 I²C：SCL、SDA、INT、RST。
- 电源：VCC、GND。
- Micro SD 不使用，所以 SD_CS 不接。

## 电源注意

LCDWiki 页面标称模块输入 5V，Zero W 的 VSYS 是系统电源输出。使用 VCC=VSYS/5V 前，应确认当前 USB/电源输入以及模块版本；逻辑信号保持 3.3V。不要把 5V 直接送入没有电平转换的主控 GPIO。
