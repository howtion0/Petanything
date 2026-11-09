# OpenMV 算法剥离版整合说明

来源：用户提供的 `openmv-for-rv1106-and-x86-main.zip`。原 ZIP 保存在根 `.local/references`；原始摘要与逐文件来源见 `provenance/openmv-minimal.json`。保留 100 个源码、说明和样图文件，103 个旧构建缓存／产物只留在原 ZIP，不混入源码。

## 独立模块的边界

这是视觉算法模块，入口为 `vision/openmv`。RV1106 和 RK3506 是不同芯片，不能因为都属于 Rockchip 就合并板级代码。当前没有把视觉检测结果接入宠物行为的现成调用链，因此没有新增感知协议或宠物接口。

| 部分 | 原有代码 | 实际作用 |
|---|---|---|
| 算法 | `imlib/`、`common/` | OpenMV 图像算法及数组、队列、分配兼容层；CMake 只编译其中一个子集 |
| C 入口 | `main.c` | JPG → 灰度 image_t → find_circles → 打印圆心和半径 |
| Python 入口 | `modules/py_image.c` | image.Image、width、height、find_circles；返回三元组列表 |
| 兼容头 | `py/`、CMSIS／board_config 等头文件 | 脱离原 MCU／MicroPython 环境所用的替代定义 |
| 样图 | `test.jpg`、`pythondemo/test.jpg` | 指向 `.local/assets/openmv` 中原 ZIP 的两份样图 |
| 历史示例 | `pythondemo/test.py` | 原脚本含旧 Linux 绝对路径；保留原文，运行时应传本机样图路径 |

`imlib` 中存在某算法文件，不等于当前 CMake 或 Python 接口已经编译、暴露、验证它。未实现 sensor、摄像头/V4L2、RV1106 ISP/MIPI、板端交叉构建链和完整 OpenMV 固件环境。旧 README 的路线图继续作为计划保存。

## 原生构建入口

```sh
cd /Users/howtion/Petanything
./petanything build openmv-minimal
```

调用原 CMake，构建 `test_run` 和 `image` 模块，需要 CMake、C 编译器与 Python 开发头文件。未改变原算法或 CMake。

2026-10-23 本机 macOS ARM64：配置成功，编译失败。`imlib/fmath.h` 的 `__ARM_ARCH >= 7` 分支在 AArch64 选择了使用 `=t` 约束的旧 ARM 浮点汇编，Clang 拒绝。日志在 `.local/validation/openmv-build.log`。这是现有代码的宿主兼容边界，不能记录为完整构建通过。

另外使用原代码和 CMake 的 `CMAKE_OSX_ARCHITECTURES=x86_64` 参数编译 C 目标：

```sh
cd vision/openmv
cmake -S . -B build-x86_64 -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build-x86_64 --target test_run -j4
./build-x86_64/test_run
```

该命令生成 macOS x86_64 程序；它不是 Linux ELF 或 RV1106 固件。Python 扩展需要与目标架构一致的 Python 库，不能拿本机 ARM64 Python 库声称 x86 Python 模块通过。运行结果以根 `docs/validation.md` 为准。

原 C 入口在样图不存在时也返回 0，判断成功必须检查实际加载图片和找圆输出。根 `test` 暂不登记为一个虚假的通过测试。后续在 Linux 使用原构建后，可用与编译时一致的 Python 执行：

```sh
PYTHONPATH=build python3 -c 'import image; p=image.Image("pythondemo/test.jpg"); print(p.width(), p.height()); print(p.find_circles(threshold=4000, r_min=15, r_max=80))'
```

保留各源文件的 OpenMV、STB 等版权和许可声明；没有给整个导入树新增统一许可证。
