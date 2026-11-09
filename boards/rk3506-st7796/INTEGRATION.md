# PetAnything 集成说明：RK3506 ST7796 与 FT6336U

来源是 Luckfox Lyra Zero W / RK3506B 的独立屏幕与触摸实验，不是 HD-RK3506G 载板配置。保留 `st7796_test.py`、`st7796_touch_demo.py`、`touch_capture.py`、`st7796_touch.dtso`、`S40st7796-touch-overlay` 及 devpack 文档。来源摘要在 `provenance/rk3506-st7796.json`。

显示为 ST7796 SPI 480×320，触摸为 FT6336U。程序固定了 `/dev/spidev1.0`、`/dev/input/event1`、GPIO 2/3/4，触摸坐标还含当前实验板校准偏移。它们应作为 bring-up 工具，不能直接宣称通用驱动；运行前要核对具体硬件。

```sh
# 仅检查语法，不打开设备、不改系统
python3 -c "import ast,pathlib; [ast.parse(p.read_text(), filename=str(p)) for p in pathlib.Path('.').glob('*.py')]"
# 可选：本机安装 dtc 后只生成 overlay 文件
dtc -@ -I dts -O dtb -o st7796_touch.dtbo st7796_touch.dtso
```

`st7796_test.py` 在板端读取 `/tmp/st7796.rgb565`，要求 480×320×2 字节；RGB565 字节顺序必须与 ST7796 接口一致。touch demo 会初始化屏并持续读取 event1。init 脚本会更改运行时设备树和重绑 I²C 驱动，整理过程没有运行这些脚本。

厂商原理图、数据手册和初始化文本统一放 `.local/assets/rk3506-st7796/st7796_devpack_20261021/official`，由相对软链接访问，未纳入公开源码。来源链接保留在 devpack 的 `docs/official_sources.md`。未找到此独立实验代码的明确许可证，发布前需要确认授权范围。

本轮只做静态解析和可用的设备树编译，没有板端测试。历史记录所说设备节点和触摸校准不是本轮重新验证。

## 用户确认与资料包核对

用户确认这是已经跑通的RK3506项目。截图中的`ST7796_FT6336U_DevPack_20261021.zip`与本机资料包SHA-256一致：`e8d1670636af0bfe62ea2480511f857fef6e81a93426eb01fd0ea3febf77a0f4`，原包保存在根目录`.local/references`。这确认了项目与资料来源；本轮没有连接设备复测，也不把SDK主机探针称为完整实板宠物渲染测试。
