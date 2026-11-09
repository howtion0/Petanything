# OpenLive2D SDK 2.0重要历史基线

用户提供的openlive2dsdk-main.zip完整保存在根目录.local/references；原始可构建解包副本在.local/versions/openlive2d-sdk-2.0。

逐文件核对2142项：2136项与现有SDK完全相同，没有缺失项；6项不同，原文件保存在original，三项C/H源码差异另保存diffs。原SHA与当前保留路径见provenance/openlive2d-sdk-v2.json；机器结果见comparison.json。

实际代码差异是本机后续版本为LVGL renderer增加多纹理接口，并让Linux X11示例加载Yachiyo两张纹理；其余三项是忽略规则和工具链路径／说明。此次没有把历史单纹理版本覆盖现有多纹理实现。

SDK2.0包含Linux OpenGL参考、LVGL/X11、headless、圆屏模拟器、动作编辑器、模型处理工具与ESP32示例。当前共用源码入口是projects/linux/rk3506-live2d，桌面浏览入口是projects/desktop/live2d。素材在既有资产目录已逐字节核对，不再复制另一套公共角色文件。

未在该ZIP的非第三方运行时代码中找到esp_light_sleep_start、esp_deep_sleep_start、低电量提示等目标调用链。LVGL按钮控件源码不等于设备按键休眠。这里保留实际版本和差异，不补写缺失实现。

原快照的headless构建记录见根docs/validation.md；它只代表本机宿主验证，不冒充Linux x86或ESP32板端新实测。
