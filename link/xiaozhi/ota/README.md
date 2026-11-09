# 小智OTA与设备引导

`ota.cc/.h`是两套小智工程共用的原始实现，已从session单列；原应用路径通过相对链接引用它。此次保留行为，未调用升级接口或改动设备分区。它还承担设备激活和连接配置，不能简单删除OTA类来关闭自动升级。

## 调用流程

1. `GetCheckVersionUrl()`优先读取NVS `wifi.ota_url`，没有时使用`CONFIG_OTA_URL`。
2. `CheckVersion()`从运行固件读取版本；向服务发送设备系统信息，以及Device-Id、Client-Id、语言等请求头。返回JSON分别处理`activation`、`mqtt`、`websocket`、时间与`firmware`。
3. MQTT／WS配置写入对应NVS命名空间，随后应用根据配置选协议；激活challenge另由`Activate()`处理。因此“OTA地址”也是当前小智的设备引导服务入口。
4. 有新固件时由Application决定是否升级。`UpgradeFirmware()`关闭语音通道、进入升级状态、停止音频并显示进度，调用`Ota::Upgrade()`；失败恢复音频，成功重启。
5. `Upgrade()`选择`esp_ota_get_next_update_partition()`，GET下载镜像，以4KiB缓冲调用begin/write/end，再设置下次启动分区。结束时的ESP-IDF校验不能自动等同于已实现独立发布签名策略。
6. 正常启动后的`MarkCurrentVersionValid()`在pending-verify状态取消回滚；factory分区直接跳过。标记时机目前是引导检查完成后，不是板级长时间自检完成后。

## 两块板的当前实际策略

| 工程 | 启动自动替换固件 | 分区与实际限制 |
|---|---|---|
| ESP32-S3 V1 Live2D | 应用明确禁用自动固件替换，保留激活／语音服务配置 | 保留既有分区；当前应用槽空间紧，不能凭上游支持就宣称任意新固件可升级 |
| ESP32-S31 Live2D | 未命中V1禁用分支，会进入普通检查逻辑 | 当前为12MiB factory且没有ota_0/ota_1；没有可供标准OTA写入的备用应用槽，不能把OTA源码编译通过视为OTA可用 |

本次没有启用自动升级、改分区或下载运行固件。`Application::UpgradeFirmware()`、服务消息与MCP仍属于各自应用策略；结构整理不改变它们的权限与触发方式。

## 后续独立化边界

建议拆成服务发现／激活、版本策略、镜像下载写入三部分，以板卡ID、固件渠道、分区容量和显式策略决定是否接受升级。小智语音配置和宠物模型包更新不应与系统固件更新混为一个接口。模型／EAF资源包更新当前也不是此OTA类提供的功能。

源码待补的针对性测试：版本字符串目前按点分段`stoi`，不是完整SemVer；HTTP读取失败路径在已begin后没有统一abort清理；响应缺字段时对象旧状态需要明确重置；需覆盖短读、截断镜像、错误响应和无备用分区。此轮记录这些边界，没有顺带重写刷写逻辑。

完整网络关系见[语音与配网研究](../../../docs/xiaozhi-research.md)。来源摘要仍在原工程provenance；此目录没有另行覆盖上游许可。
