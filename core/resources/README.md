# 已有资源包逻辑

最初从 BOX3 现有实现逐字节迁入 `pet_package.h` 和 `pet_selection.h`，旧 include 路径保留相对兼容链接；随后按用户三角色需求扩展选择规则。

- `pet_package.h`：PETPAK1 包头、分段绑定与现有 profile 校验；不含文件读取、SHA 校验或安装事务。
- `pet_selection.h`：最多三个模型槽的逐角色轮换、可选内置 Spine、更新目标选择及操作预约。保留旧两槽规则；三槽配置按类型/profile/容量选择非活动槽，避免覆盖其他角色。持久化 source 2 仍表示旧内置 Spine，第三 Flash 槽使用 source 3。这套策略仍有 BOX3 布局假设。

CMake 消费目标：`petanything_resources`（INTERFACE，C++17）。它是已有代码的共享入口，不是全新通用包格式：固定画布、容量、帧数、字节序和结构体布局约束仍须逐目标核对。

时间/加速度驱动与倾斜算法分开，算法实际文件在 `core/picture/picture_tilt.h`；Flash/NVS/HTTP/渲染生命周期仍在 `ports/esp-bsp/pet_assets`。详情见 [平台集成记录](../../ports/INTEGRATION.md)。
