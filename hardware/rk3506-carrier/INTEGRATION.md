# PetAnything 集成说明：RK3506 载板草案

仅导入原项目 README 与 docs，逐文件来源见 `provenance/rk3506-carrier.json`。这是万象奥科 HD-RK3506G-128F256LW 自制多 GPIO 载板方案，与 Luckfox Lyra Zero W 的 ST7796 实验是两块不同硬件。原项目厂商资料、输出文件、临时文件和不相关扫描工具未复制。

此处是历史设计草案，未执行 EDA 修改、硬件验证或投板。`docs/block-diagram.md` 仍显示旧 12V 输入，与 README / hardware-spec 的 1S + AXP2101 方案有冲突；保留原稿用于追溯，不能当作当前可制造设计。其余待定项以 README 的投板前阻断项为索引。

原 README 的 `reference/vendor` 指向原工程资料，当前源码只保留说明文档。未找到明确整体许可证，不能自动归入 PetAnything 新代码许可证。
