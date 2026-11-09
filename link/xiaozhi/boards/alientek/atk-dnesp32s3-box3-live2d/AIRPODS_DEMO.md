# BOX3 按钮 AirPods 广播演示

用户于 2026-11-05 明确选择无配套 App 的 AirPods 模拟广播。
`esp32-box3-trio` 启用 `CONFIG_PET_AIRPODS_DEMO`，其他板型默认关闭。
BOOT 双击触发一次 10 秒会话，替换此前模型轮换；单击对话、长按热点配网保留。
会话期间及结束后 5 秒忽略重复双击；上电及蓝牙重新同步不会自动广播。

实现为 ESP-IDF 5.5.5 NimBLE 单一广播角色，按第一次双击启动；广播使用固定设备身份、
100–150ms 间隔、0dBm。NimBLE 原生持续时间结束后停止，工作任务另检查并停止残留广播。
蓝牙 host 启动后留驻，内存分配优先外部 PSRAM；控制器仍占片内 RAM，需实板验证与音频共存。
不创建 GATT、音频或配网服务。系统是否显示卡片取决于 iPadOS；不能从广播 API 成功推导弹窗成功。
广播可能被附近其他苹果设备收到，照片里的 iPad 蓝牙地址不是广播接收对象白名单。

数据来源：[AppleJuice 固定提交](https://github.com/ECTO-1A/AppleJuice/blob/a0937c464782dab57100911effeafc766cec7474/ESP32-Arduino/applejuice/applejuice.ino)。
采用其中第一代 AirPods 单一 31 字节模板，未移植上游随机型号或连续循环逻辑。
署名 Ronald Stoner，基于 chipik / _hexway / ECTO-1A & SAY-10 的工作；许可证见 LICENSE.AppleJuice。
上游文件 SHA256：`4ca560623d23faac277d1401fe8550e69d73056055c7cb27c1e2d34d7d806fac`。

本轮构建、设备写入与观察以仓库 `.local/validation/box3-airpods-2026-11-05/` 为准。
未获得 iPad 实物反馈前，弹窗兼容性保持待验。
