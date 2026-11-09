# GameSession v1：桌面与设备协同

这是待实现协议；现有 Agent 文本命令、小智 WebSocket/MQTT 语音协议及模型 OTA 均不解释这些消息。

## 1. 首版拓扑

电脑控制面继续位于 Agent Tools；本机原生 GameHost 用 stdin/stdout 的逐行 UTF-8 JSON 通信，日志只写 stderr。Web 宿主用受限 MessagePort 连接同一会话服务。插件拿不到设备凭证。

局域网链路选 **WebSocket + JSON**，拟议设备入口 `/game/v1/ws`，由独立游戏连接适配器提供。发布配置使用 WSS、设备配对和证书固定；明文 WS 仅限显式开启的开发配置。现有 8080 HTTP OTA 服务不是这个接口：它当前只有三个 URI handler，新服务/TLS/栈内存需独立评估，不能直接视为已有可用功能。

v0.1 不引入 broker；MQTT/BLE 可以以后作为承载，但不能让游戏作者关心 topic、MTU 或 ACK 水位。已有 BLE transport 仅对原 Agent 命令有效，新增协议需要双方实现与协商。

首版一台电脑是协调者，一块设备参与一个会话。支持角色 `controller` 和 `pet-feedback`；不含远程任意画布绘制、视频或自动迁移游戏进程。

## 2. 配对与认证

首次物理确认后建立设备身份/证书固定和随机会话凭证；凭证仅保存在宿主受保护配置中。WebSocket 升级阶段认证，不能让游戏包自行传任意服务器地址或复用小智云端 token。不同用途的 OTA token 不直接充当游戏权限。

只接受一个授权控制方。设备重启生成新 boot_id，已断开的旧会话不能恢复控制。实现前须有配对 UI/撤销流程；不能因为处于同一 Wi-Fi 就默认有控制权限。

## 3. 消息信封

```json
{
  "v": 1,
  "type": "session.start",
  "id": "req-17",
  "sid": "9b2c4c7b-8e53-41f1-9616-52f9b4d88f26",
  "epoch": 1,
  "seq": 1,
  "payload": {
    "game_id": "community.example.catch-snack",
    "version": "0.1.0",
    "owner": "desktop",
    "canvas": {"width": 224, "height": 184},
    "roles": ["controller", "pet-feedback"]
  }
}
```

- 单消息 UTF-8 解码后最多 4096 字节；碎片累计超限也拒绝。拒绝重复 JSON 键、NaN/Infinity、超深对象和未知 v。协议状态消息不承载资产文件。
- `seq` 为每连接方向从 1 开始的递增整数，上限 2^31-1；到上限前建立新会话。请求、响应和事件均带 seq；同一连接内旧 seq 拒绝。
- `id` 请求 ID，长度 ≤64 ASCII；结果带 `reply_to` 指向请求 ID；无需回复的事件省略 id。
- `sid` 由电脑生成 UUID；`epoch` 为该会话的正整数代次。握手前 hello 使用 sid=null、epoch=0；其余消息必须匹配当前会话。
- 接收方按类型做严格 payload 校验，不允许用 extra/raw 字段绕过能力约束。未知 type 返回 UNSUPPORTED，不终止健康游戏。

## 4. 首版消息表

| type | payload 与结果 | 语义 |
|---|---|---|
| `hello` | sdk="0.1", peer_id, boot_id, profiles[], capabilities[], viewport, limits | 交换身份、已实现能力和预算；不从板型号推测 |
| `session.start` | game_id, version, owner="desktop", canvas(width,height), roles[] | 只申请远端输入/反馈角色，不在设备下载/执行游戏 |
| `session.result` | reply_to, status, granted_roles[], reason | OK 后才进入 ACTIVE；拒绝时原宠物继续运行 |
| `input.edge` | source, source_seq, kind, action/down 或 x/y | 动作/指针边沿，保序，不合并 down/up/cancel |
| `input.state` | source, source_seq, held, move_x/y, pointer, accel(valid,mg) | 全量快照，连续值可合并；轴和指针遵守 SDK 单位 |
| `pet.react` | action | 只能请求 hello 支持的语义动作；错误为 UNSUPPORTED/BUSY |
| `session.pause` | reason | 取消输入与游戏音效；保留前台会话 |
| `session.resume` | 空对象 | 重新检查系统状态和能力，需要用户确认继续 |
| `session.stop` | reason | 幂等退出并回收控制；设备回到日常宠物 |
| `session.status` | 空对象 | 查询 idle/active/paused、当前 sid/epoch/game/owner |
| `result` | reply_to, status, reason | 普通请求结果；副作用请求不能只靠 TCP 写成功判断完成 |
| `ping` / `pong` | token | 活性检查，不能拿来校准两个系统的绝对时钟 |

通用 status 固定为 OK、INVALID、UNSUPPORTED、BUSY、NO_MEMORY、LIMIT、IO、INCOMPATIBLE、UNAUTHORIZED、STALE_SESSION。所有请求结果明确使用 request ID。

capabilities 注册表与 manifest 同步：`input.actions`、`input.pointer`、`input.accelerometer`、`graphics.basic`、`scene.overlay`、`pet.feedback`、`pet.avatar`、`audio.sfx`、`storage.checkpoint`。hello 额外列 `pet_actions` 支持列表；设备角色只授予实际需要的子集，不把本机存储/绘图能力直接暴露为远程 RPC。

hello.viewport 是设备自身可用输入区域；session.start.canvas 是本局逻辑画布。设备确认角色后，将输入区域等比映射到该画布，回传逻辑坐标；电脑不得再次按设备分辨率缩放。超出设备能支持的逻辑范围直接拒绝。primary 等动作由宿主绑定策略生成，未配置操作映射时不授予 controller。

## 5. 排队、超时与重连

- 边沿立即发送；连续状态最多 50Hz，无变化时至少每 100ms 同步 held/指针状态。接收方只使用本地到达时间决定队列新鲜度，不直接相减两端 uptime。
- 原始边沿队列最多 64，连续快照只保留最新一个；任何溢出触发 cancel + pause。快照纠正 held，但不能重建丢失的一次轻点；因此边沿丢失不能装作正常继续。
- 心跳每 1s，3s 未收到对端活动判掉线。断线后立即释放所有输入，电脑游戏暂停，设备宠物回日常；恢复连接要新 hello 和用户继续，不重放断线期间输入。
- 请求超时 3s 表示结果未知，不等于远端未执行。先查 session.status；不得自动重复非幂等动作。同连接缓存最近 64 个请求结果 30s，以 id 拒绝不同内容的重复请求或返回原结果。
- 新连接/设备 boot_id 改变后不能沿用旧缓存或 seq，先清理旧会话。会话协调服务重启默认设备通过心跳收回所有权。
- 游戏退出、对话开始和系统暂停优先于连续输入、宠物表情；不让大文件上传占满控制队列。消息回调只入队，不能同步执行模型切换或耗时 Flash 写入。

## 6. 宠物往返与游戏迁移

v0.1 实现的是控制和呈现位置的明确切换：目标拥有匹配资源才可显示，否则提示安装资源/不兼容。把桌面已有宠物隐藏并在设备显示，不等于游戏执行状态迁移。

任意游戏运行中迁移留在 v0.2。前置条件包括匹配的 game_id/version/save_version、目标运行时、资源摘要和可移植 checkpoint；流程必须有 prepare/ready/commit、唯一 owner、代次和失败回退。当前 manifest 强制 handoff=false，不定义假装能用的 handoff RPC。

真正第二屏幕属于独立媒体服务，不能通过 input/state 或 pet.react 传视频帧。协同游戏不应因此依赖视频编码器。
