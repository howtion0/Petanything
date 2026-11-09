# 油炸鸡项目核对：Echo-Mate 与 TinyRT

核对日期 2026-10-28。根据作者 [No-Chicken](https://github.com/No-Chicken) 的公开仓库定位到两个相关方向。用户没有指定准确项目名，因此两者都核对，没有把 Echo-Mate 当成 ESP32 工程。

后续用户要求克隆与追溯上游，已完成两个 TinyRT 仓库的完整克隆和组件测试。最新结果以[源码拆解与接入方案](../../research/2026-10-28-tinyrt-upstream/README.md)为准：WAMR 是执行底座首选候选，乐鑫 ESP-WASMachine/ESP-WDF 是官方适配参考，TinyRT 是独立产品层候选。下文保留首次只读调研的证据，不代表热安装已接入。

## Echo-Mate：借鉴应用页面组织

[Echo-Mate](https://github.com/No-Chicken/Echo-Mate) 是 RV1106/Linux 项目，含 LVGL UI、聊天和视觉功能。官方[DeskBot 文档](https://no-chicken.com/content/Echo-Mate/10.deskbot.html)给出 Ubuntu SDL 仿真与 ARM 交叉构建方式；不代表该工程已在我们的 RK3506/ESP32 跑通。

实际读取 Demo4Echo commit `97973f751df531bf3e8a008bd65e40530275669b`：

- [ui.c](https://github.com/No-Chicken/Demo4Echo/blob/97973f751df531bf3e8a008bd65e40530275669b/DeskBot_demo/gui_app/ui.c) 按 name、init、deinit、page_obj 注册 Game2048Page 等页面。
- [2048 页面](https://github.com/No-Chicken/Demo4Echo/blob/97973f751df531bf3e8a008bd65e40530275669b/DeskBot_demo/gui_app/pages/ui_Game2048Page/ui_Game2048Page.c) 将 LVGL 按钮矩阵、手势和规则接在一个页面中；退出回前页，当前 deinit 函数为空。

可借鉴页面身份、进入/离开、电脑仿真。不能据此宣称它已有隔离的可安装游戏包或完善的资源清理。PetAnything 应从 manifest 生成注册表，避免社区每次编辑公共 ui.c；玩法接口不直接暴露 LVGL 对象，以保留 Web/其他渲染器的适配空间。

## TinyRT：热安装产品层候选

固定读取：

- [core](https://github.com/No-Chicken/tinyrt/tree/350787e0f2367352f9bd974e1875860afe48a6a2)，commit `350787e0f2367352f9bd974e1875860afe48a6a2`。
- [SDK](https://github.com/No-Chicken/tinyrt-sdk/tree/e8467e53f4961e9f18f0142d67043cb2be335aed)，commit `e8467e53f4961e9f18f0142d67043cb2be335aed`；其 contracts/source.json 指向上述同一 core revision。

这些仓库是本月新建的开发预览，不能称为长期成熟社区底座。其价值来自实际机制，而非社区规模。

| 已核对机制 | 证据 | 采用决定 |
|---|---|---|
| init/event/render/stop，宿主调用有界接口 | [guest-v1.h](https://github.com/No-Chicken/tinyrt/blob/350787e0f2367352f9bd974e1875860afe48a6a2/contracts/guest-v1.h) | 借鉴有界回调；PetAnything 另明确 pause/checkpoint 和宠物能力 |
| C → Wasm，模板、真实 runner 预览、打包和 BLE 安装工具 | [SDK README](https://github.com/No-Chicken/tinyrt-sdk/tree/e8467e53f4961e9f18f0142d67043cb2be335aed) | 不再另造 Wasm VM；通过 adapter 验证其可复用性 |
| 模板 init 明确检查 width==466、height==466 | [模板 main.c](https://github.com/No-Chicken/tinyrt-sdk/blob/e8467e53f4961e9f18f0142d67043cb2be335aed/templates/game/main.c) | 不能直接把该模板包丢给 BOX3；分辨率兼容要单独处理 |
| app.json 声明 permissions/memory_pages/budget | [模板清单](https://github.com/No-Chicken/tinyrt-sdk/blob/e8467e53f4961e9f18f0142d67043cb2be335aed/templates/game/app.json) | 社区页面显示真实目标和限制，不抹掉上游约束 |
| 签名包、原子安装、失败保留旧版本、受控 AOT | [core README](https://github.com/No-Chicken/tinyrt/tree/350787e0f2367352f9bd974e1875860afe48a6a2) | 若采用，复用其验证链；不让外层 ZIP 绕过它 |
| 可选 ESP-IDF AOT 映射、固定补丁和执行保护 | [平台说明](https://github.com/No-Chicken/tinyrt/blob/350787e0f2367352f9bd974e1875860afe48a6a2/ports/esp-idf/README.md) | 独立实验目标，不能直接替换当前 IDF 内存映射/保护设置 |

必须保留的差异：

1. 当前 TinyRT 主机完整测试依赖 Windows BCrypt，根构建明确不接受 Linux；macOS 不能直接使用其 Windows runner。PetAnything 现有开发机是 macOS，原生预览路线因此先独立完成。
2. TinyRT KV 只有每应用 16 个 i32，不等于我们定义的 4096 字节 checkpoint；没有原生可迁移状态能力前，不能声明 storage.checkpoint/handoff 支持。TinyRT guest 作为独立 profile 使用原 KV 即可，不能冒称完全实现 portable-c-v1。
3. 其运动事件是 raw sensor axes，PetAnything 规范为 screen axes；adapter 必须明确转换，不能两次旋转。其头文件关于旧固件重试订阅的注释与 SDK README 的拒绝/终止说明有差异，兼容行为应依据锁定版本测试，而非靠注释猜测。
4. 当前公开 ABI 没有 PetAnything 的语义宠物 host calls。TinyRT 独立游戏可以先全屏运行；要让游戏控制三类宠物，需要独立、有版本的扩展契约和双端验证，不能偷偷加 import 仍标原 ABI 完全兼容。
5. Wasm 线性内存、tracked runtime heap、图形池、AOT 映射、显示缓冲各有预算，不能只看 manifest.memory_pages。运行时 heap 上限为 2MiB；可选图形池另有 1152KiB，产品缓冲另计。
6. `.trpkg`、Wasm、目标相关 AOT 和外层发行 ZIP 含义不同。ESP32-S3 和 S31 AOT 不可混用。上游测试、开发钥与签名声明也不等于本产品验收或作者身份认证。
7. 两个 TinyRT 仓库 API 未返回统一许可证，README 明确不重新赋予整树许可；采用源码前需逐项确认 notices/依赖许可。本轮只读参考，没有 vendoring 或重新授权。Echo/Demo4Echo 的 GPL 标记不能自动覆盖独立 TinyRT 仓库。

结论：Echo-Mate 用来学习页面/业务分离；TinyRT 用来评估后续可安装设备游戏。**不以 TinyRT 是否通过评估阻塞原生小游戏和电脑协同接口，也不宣称它的游戏包现在已兼容 PetAnything。**

首次只读抓取记录保存在 `.local/research/game-interface-2026-10-28/source-fetch.json`，不进入发布包。首次调研未编译/执行上游代码；后续克隆分析已通过三个 C 组件套件和 53 项 Python 测试，范围与限制见上方新报告。仍没有本轮硬件测试或完整 WAMR runner 验收。
