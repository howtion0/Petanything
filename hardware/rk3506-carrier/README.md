# RK3506 多 GPIO 载板

这是基于万象奥科 `HD-RK3506G-128F256LW`（RK3506G、128 MB 内存、256 MB 存储）邮票孔核心板的定制载板方案。目标是：

- 1 路 8-bit DVP 摄像头（首选 GC2145）
- 1 路 SPI 屏
- USB OTG0：Type-C 下载、ADB/调试
- USB OTG1：固定 Host，连接 USB Wi-Fi
- 独立 UART0 3.3 V 控制台
- 尽可能多的 3.3 V GPIO
- 1S电池 + AXP2101/TG28 电源路径，Type-C 5 V输入，外置5 V稳压给核心板

## 当前结论

- RK3506G2 只有 MIPI-DSI TX，没有原生 MIPI-CSI RX；摄像头按 FLEXBUS1 DVP 设计。
- 摄像头 `XCLK` 使用核心板 122 脚 `REF_CLK1_OUT`；126 脚是独立 `SPI0_MISO`。
- SPI 屏使用核心板 124/125/127 脚（CLK/MOSI/CS），126 脚作为可选 MISO。
- OTG0 固定 Device，OTG1 固定 Host，UART0 仍单独保留。
- DVP 采用 Rockchip Rev 1.5 与官方 `develop-6.1` BSP 一致的映射：73/74 为 VSYNC/HREF，75~80 为 D0~D5，85/86 为 D6/D7，89 为 PCLK。
- 屏幕 TE/MISO 均保留时可引出 49 路 3.3 V GPIO、1 路 1.8 V GPIO和 2 路通用 ADC；不使用 TE/MISO 可再释放 2 路。
- EasyEDA 系统库中的官方器件、符号、封装和 3D 模型已导入 `rk3506`；原理图及 PCB 均已回读确认 128 脚。
- 电源架构已锁定为AXP2101/TG28；它负责1S充电、电源路径、电量计与受控低压轨，RK3506的5 V和AIC8800的稳定3.3 V由外置转换级提供。

## 文件

- `docs/hardware-spec.md`：架构、电源和接口约束
- `docs/pin-allocation.csv`：核心板引脚分配草案
- `docs/schematic-checklist.md`：原理图/ERC/投板前检查清单
- `docs/block-diagram.md`：系统框图
- `docs/core-module-footprint.md`：核心板官方 EasyEDA 库记录与封装核验结果
- `docs/power-axp2101.md`：AXP2101手册结论、众筹烧码、电源框图、开源参考与首板验收条件
- `reference/vendor/`：已下载的厂商与瑞芯微参考资料

## 投板前阻断项

1. 确定摄像头具体模组、FPC 针数/方向和电源电压。
2. 确定 SPI 屏控制器、分辨率、接口针序、逻辑/背光电压，以及是否需要 MISO 回读。
3. 为“BL-AIC8800”锁定完整料号/购买链接；USB 方案当前候选为 `BL-M8800DU6-80`，拿到厂家正式尺寸图前不冻结其封装。
4. 锁定AXP2101/TG28的准确烧码批次并实测所有默认电压；不能只按芯片丝印采购。
5. 完成RK3506 + Wi-Fi + 屏背光 + 摄像头 + 补光灯的峰值功耗实测，以冻结5 V Boost和电池容量。
