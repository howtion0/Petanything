# 正点原子 BOX3 · 实战要点

适用目标是 **DNESP32S3B3**，不是 Espressif ESP-BOX3。这里只保留会改变移植决策的事实与故障教训；最新固件及逐项状态读取仓库 `projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md`，不要复制历史验收结论。

## 硬件差异速查

| 模块 | 此板核对值 | 迁移时的关键区别 |
|---|---|---|
| SoC/存储 | ESP32-S3、16MB Flash、8MB八线PSRAM | 仍需核实当前设备与分区 |
| 屏幕 | ST7789V2，320×240横屏 | 原逻辑448×368、内部224×184不能直接当物理尺寸 |
| SPI | SCLK15/MOSI16/MISO17/CS47/DC48 | 由唯一BSP初始化，颜色/方向实物确认 |
| I²C | SDA3/SCL2 | 共享总线，不另建宠物专用实例 |
| IO扩展 | AW9523B，0x59，ID0x23 | 方向寄存器0x04/05；不能当TCA95xx的0x06 |
| 触摸 | CHSC5432，0x2e | 32位大端地址，事件0x2000002c；再做坐标逆映射 |
| 音频 | ES8311+ES7210 | WS39/BCLK38/DIN41/DOUT40/MCLK21，完整小智会话 |
| 体感 | SC7A20H，当前0x19、ID0x11 | 仅加速度；轴映射与校准需要板端/实物分别确认 |

官方入口：[板卡目录](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/TOC/)、[IO扩展](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/example-idf/iic_exio/)、[触摸](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/example-idf/touch/)、[加速度](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/example-idf/sc7a20h/)。不同版本仍以实物和当前资料核实。

## 五个真正踩过的坑

**驱动兼容不能看名字。** 原上游BOX3目录在AW9523B地址使用TCA95xx接口，寄存器不匹配。新板适配读取ID、写入并回读方向；保留原上游板型。触摸/摄像头共用扩展器复位脚，复位时序属于BSP，不能在每帧执行。

**画面成功不会自动带来会话成功。** 旧板宏曾隐藏Live2D嘴型/会话路径，改为功能配置 `PET_LIVE2D_SESSION` 后仍需检查按键入口。BOX3误用 `ToggleChatState()` 导致没有session token，尽管Wi-Fi/MQTT已连接仍停在connecting。沿用 `ToggleDialogueMode()` 建立/取消会话，不清除配网或跳过token验证。

**两个单独能跑的任务可能组合后饿死空闲任务。** 初版SPI刷新和渲染在CPU1出现IDLE1看门狗告警。显示接口增加可选核配置，BOX3显示CPU0、渲染CPU1；默认值不改变原板。验收应包含不导致复位的WDT告警。

**一次对话不证明省电后重开稳定。** 曾在第二次录音重配I²S时DMA分配失败，随后驱动访问无效DMA数据。PSRAM尚多不代表片内内存充足。按实测栈空余将资源渲染栈20KiB降至12KiB只是修正措施，最终仍要观察多轮真实启停及最大DMA连续块。

**资源生命周期必须覆盖所有借用者。** 首轮资源OTA返回成功后出现MMU fault；临时映射释放使模型借用地址失效。改成校验映射向模型转移唯一所有权，禁止复制。完整方法读 [资源OTA](box3-resource-ota.md)。

## 使用哪个入口

- `esp32-box3-live2d`：保留的单Live2D入口，独立build-box3/sdkconfig.box3。
- `esp32-box3-pets`：三后端和资源OTA入口，独立build-box3-pets/sdkconfig.box3-pets。
- `esp32-box3-trio`：鲸鱼娘 / ATRI / 六花驻留案例，独立 build-box3-trio/sdkconfig.box3-trio，关闭内置 Spine，保留两个应用槽。与 pets 的资源布局不同；迁移前读 [容量与模型槽](model-slots.md)。
- 原V1配置继续保留；不要拿旧BOX3分区或历史镜像大小作为当前烧录参数。

图片尺寸、长按跳跃后二维拖拽及倾斜优先级，按需读 [图片交互](picture-interaction.md)。当前状态和原始证据放项目记录与`.local/validation`，不嵌入Skill当作所有设备的默认事实。

## 串口、网络与画面不要互相代替

打开 USB 串口可能触发 `USB_UART_CHIP_RESET`；观察过程端口消失也可能来自连接变化。保存复位原因、异常前后日志和观察时长，未定位时不要称作固件崩溃或连续长稳通过。

保存的热点不在附近时，小智可能按原逻辑进入配网；先检查实际状态。Wi-Fi/MQTT 已连而电脑 HTTP 超时，还要查双方路由/网络可达性，不立即归因于资源服务器坏了。

三角色案例中六花收到用户“卡卡的糊糊的”反馈，主机动作渲染与整片 Flash 校验都不能推翻该观察。按 [渲染质量](render-quality.md) 分开定位画布缩放、模型负载与显示成本；未修复/复测前，不写成三角色体验验收通过。
