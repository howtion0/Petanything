# LCDWiki 3.5 英寸 ST7796 SPI + FT6336U 触摸开发资料包

本资料包面向 Linux、RK3506、ESP32、STM32、Arduino 等设备开发，不依赖 OpenLive2D 工程。

## 模块身份

- LCDWiki 产品：3.5inch IPS SPI Module ST7796
- 有触摸版本 SKU：MSP3526
- 无触摸版本 SKU：MSP3525
- 显示控制器：ST7796U
- 触摸控制器：FT6336U
- 显示接口：4-Line SPI
- 触摸接口：I²C

## 核心参数

| 项目 | 参数 |
|---|---|
| 屏幕尺寸 | 3.5 inch |
| 面板 | IPS |
| 原生分辨率 | 320 × RGB × 480 pixels |
| 常用横屏分辨率 | 480 × 320 pixels，通过 ST7796 MADCTL 旋转 |
| 有效显示区 | 48.96(W) × 73.44(H) mm |
| 最大颜色数 | 16.7M（模块资料参数） |
| 典型软件像素格式 | RGB565，16 bit |
| 显示 IC | ST7796U |
| 背光 | White LED × 6 |
| 典型背光电流 | 95 mA |
| 典型亮度 | 300 cd/m² |
| 模块工作电压 | 5.0 V |
| 模块功耗 | 约 0.5 W |
| 显示工作温度 | -30～80 ℃ |
| 触摸类型 | 电容式 |
| 触摸分辨率 | 320 × 480 |
| 触摸 IC | FT6336U |
| 触摸接口 | I²C |
| FT6336U 芯片工作电压 | 2.8～3.6 V，模块带电平转换 |
| 模块接口 | 14P 2.54 mm 排针 + 0.5 mm FPC |
| 含触摸模块外形 | 约 55.5 × 98.0 × 14.28 mm（含排针） |

## 14 针接口

```text
1  VCC       屏电源正
2  GND       屏电源地
3  LCD_CS    LCD 片选，低有效
4  LCD_RST   LCD 复位，低电平复位
5  LCD_RS    命令/数据选择：低=命令，高=数据
6  SDI/MOSI  SPI 写数据
7  SCK       SPI 时钟
8  LED       背光控制；高电平常亮，低电平熄灭
9  SDO/MISO  SPI 读数据
10 CTP_SCL   触摸 I²C 时钟
11 CTP_RST   触摸复位，低电平复位
12 CTP_SDA   触摸 I²C 数据
13 CTP_INT   触摸中断，触摸时主控输入低电平
14 SD_CS     Micro SD 片选，不使用 SD 卡可不接
```

## 本包文件

```text
official/3.5inch_SPI_Module_Schematic.pdf   模块原理图
official/FT6336U_Datasheet_V1.1.pdf         FT6336U 数据手册
official/ST7796S_Sitronix.pdf               ST7796 资料
official/ST7796_Init.txt                    LCDWiki 初始化参考
docs/parameters.md                          参数和电气说明
docs/wiring_rk3506.md                       当前 RK3506 接线
docs/linux_driver_notes.md                  Linux SPI/I²C 开发说明
docs/official_sources.md                    官方网页和资料链接
```

注意：不同批次模块的电平转换和背光电路可能略有差异。最终接线以前板上丝印、原理图和实测电压为准。
