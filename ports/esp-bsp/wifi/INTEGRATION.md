# ESP-IDF Wi-Fi 配网组件

从本机已使用的 `78/esp-wifi-connect 3.2.2` 提取，保留组件原 CMake、网页、头文件、实现和元数据。元数据声明 MIT、上游提交 `c24b97c194e6b4a1d7be0237b3c28980661cac1e`；逐文件摘要见 `provenance/esp-wifi-connect.json`。

职责是 ESP-IDF 下的 Wi-Fi station、AP 配网、HTTP/DNS 服务和 NVS SSID 管理。没有 Live2D、Spine、EAF 或宠物状态机依赖。显示配网提示和触发进入配网的应用逻辑另在 `link/xiaozhi/provisioning`。

在其他 ESP-IDF 应用中可作为本地组件引用 `idf_component.yml` 的 `override_path`。现有两个小智工程也使用本地覆盖引用它；依赖版本继续固定，未改网络连接行为。原 `README.md` 为组件用法，本次没有实机重做手机配网／路由器切换测试。


实际组件目录为`78__esp-wifi-connect/`，保留IDF组件名以避免同一源码按wifi与原组件名重复注册；工程components中的相对链接和manifest覆盖均指向这一个组件。
