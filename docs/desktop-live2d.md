# x86／桌面Live2D方案

桌面方案是已有主线。浏览入口为`projects/desktop/live2d`，它与`projects/linux/rk3506-live2d`指向同一SDK，按用途提供两个入口，不维护两套重复源码。重要SDK2.0原版与当前版本差异见`versions/openlive2d-sdk-2.0`。

## 已有四个构建方案

| 原CMake preset | 已有用途 | 本轮证据 |
|---|---|---|
| `linux-x86_64-opengl_sdl` | Cubism Framework + PurismCore + OpenGL参考显示 | 源码及原说明保留；本轮未在Linux x86重新运行 |
| `linux-x86_64-lvgl_headless` | 无窗口LVGL RGB565缓冲与flush验证、核心探针 | 当前macOS宿主构建运行通过；原SDK2.0另有独立快照检查 |
| `linux-x86_64-lvgl_x11` | Linux X11下真实模型软件渲染、动作预览 | 已有源码；本机后续版含Yachiyo多纹理路径；本轮未开Linux X11窗口 |
| `linux-x86_64-lvgl_x11_esp32_sim` | 240×240 ESP32-C3圆屏配置的桌面模拟 | 已有源码与preset；不代表C3固件已验证 |

这些名称中的x86_64是原项目的preset命名，并不是强制设置交叉编译器。当前Apple Silicon电脑构建headless得到宿主程序；真正Linux x86验证需在相应环境运行，不能改个名字就算验证。

## 根入口

```sh
./petanything info desktop-live2d
./petanything build desktop-live2d
./petanything test desktop-live2d
```

默认用已有headless与模型probe；不需要显示服务器。与`rk3506-live2d`共用build目录，不能让两个AI同时编译这两个别名。

## 在具备Linux图形依赖的机器使用原入口

进入SDK目录，按原README安装所选目标的X11／OpenGL／窗口依赖，然后选对应preset：

```sh
cmake --preset linux-x86_64-lvgl_x11
cmake --build --preset linux-x86_64-lvgl_x11 -j4

cmake --preset linux-x86_64-lvgl_x11_esp32_sim
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim -j4

cmake --preset linux-x86_64-opengl_sdl
cmake --build --preset linux-x86_64-opengl_sdl -j4
```

以上是已有构建入口的整理，不是本轮已全部执行。模型来自本地assets目录，分辨率与缺失引用见根资产清单。

## 已有动作编辑与预览工具

`tools/action_editor/index.html`及`common/`提供浏览器编辑UI；`models/atri/`保存参数配置和已有动作；`scripts/render_action_preview.py`调用真实Linux LVGL/X11渲染器做原生预览。

原README明确浏览器里的形象是近似HTML puppet，不能当成真实moc3渲染效果；原生预览才写入模型参数并调用核心更新。SDK2.0提供自定义动作制作，但当时ESP32仍使用内置C动作表，导出的动作JSON不能据此认定已直接在ESP32播放。

桌面入口适合先检查模型加载、纹理尺寸、渲染和动作。芯片PSRAM、SPI速度、DMA、触摸和音频时序仍需对应板验证。
