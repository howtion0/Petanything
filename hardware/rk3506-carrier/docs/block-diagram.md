# 系统框图

```mermaid
flowchart LR
    VIN["12 V 输入（暂定）"] --> P5["5 V / ≥3 A Buck"]
    VIN --> P33["3.3 V / ≥2 A Buck"]
    P5 --> CORE["HD-RK3506G-CORE"]
    P5 --> SW["限流高边开关"]
    SW --> WIFI["USB Wi-Fi / USB-A Host"]
    P33 --> CAMREG["摄像头电源/负载开关"]
    P33 --> LCDREG["SPI 屏逻辑与背光"]

    CORE -->|"OTG0 D+/D-"| USBC["USB-C Device\n下载 + ADB"]
    CORE -->|"OTG1 D+/D-"| WIFI
    CORE -->|"UART0 3.3 V"| DBG["调试排针"]
    CORE -->|"FLEXBUS1 DVP + I2C2 + XCLK"| CAM["GC2145 DVP 摄像头（建议）"]
    CORE -->|"SPI0 + DC/RST/TE/BL"| LCD["SPI 显示屏"]
    CORE --> GPIO["GPIO 排针组\n3.3 V 为主"]
    CAMREG --> CAM
    LCDREG --> LCD
```

USB 不能替代早期启动日志，因此 OTG0 与 UART0 都保留。核心板输出的 3.3 V/1.8 V 只用于上拉、参考和轻载电平转换，不作为外设主电源。

