# Textoon / PSD2Live 本地拉取与实测记录

日期：2026-11-05（Asia/Taipei）

本次只在 `.local/research/studio-repos-2026-11-05/` 中保存上游 checkout、构建缓存和示例输出，没有改动 PetAnything 的固件、板级配置或正式资源。两个 checkout 在实测后均恢复为干净的 Git 状态。

## 版本与入口

| 项目 | 官方仓库 | 实测 commit | 入口 |
|---|---|---|---|
| Textoon | <https://github.com/Human3DAIGC/Textoon> | `7fec72dc4606748214ed4ce7957fa390ea6bb8fe` | `main.py`、`app/gradio_demo.py`、`live2d-chatbot-demo/` |
| PSD2Live | <https://github.com/tsunehimatoi/psd2live> | `bafabab1a360e208671d39adf5087c62f6cae1f2` | `./gradlew run`、`export` CLI |

## PSD2Live：实际跑通的路径

环境：macOS arm64，Homebrew OpenJDK 21.0.13，Gradle Wrapper 9.6.1。源码声明 JDK 21；用 JDK 17 仅能完成 Gradle 配置/help，执行编译测试会因找不到 Java 21 而失败。

### 测试

```sh
JAVA_HOME=/opt/homebrew/opt/openjdk@21 ./gradlew test --no-daemon \
  -Ppsd2live.testForks=1 -Ppsd2live.testHeap=1g
```

结果：`BUILD SUCCESSFUL`，13 分 25 秒，`50 actionable tasks: 50 executed`。这是源码测试通过，不等于目标平台硬件或 Cubism Editor 验收。

Rust `p2lrt` 没有构建：主机没有 `cargo`，Gradle 明确回退到编辑器内置求值器。

### PSD → Cubism 模型族

主仓库不携带示例 PSD；按其锁文件下载 `psd2live-examples` 的 `tml@1.0.0`（README 声明 CC0 1.0，9.7MB）后运行：

```sh
JAVA_HOME=/opt/homebrew/opt/openjdk@21 ./gradlew run --no-daemon \
  --args="--input examples/tml/psd-input/tml.psd \
          --output build/example-output-run-20261105"
```

结果：`BUILD SUCCESSFUL`，生成 20 个文件，包括 `tml.moc3`（2,592,704 bytes）、4096 贴图、`model3.json`、动作/表情/物理文件和 `tml.cmo3`。导出器还报告了同名图层（通过稳定图层 ID 区分）以及嘴部默认姿态与 PSD 边界偏差约 1–8 px；这说明它能产出模型族，但仍需目标编辑器/运行时的视觉验收。

### PSD → Spine 4.2

```sh
JAVA_HOME=/opt/homebrew/opt/openjdk@21 ./gradlew run --no-daemon \
  --args="export examples/tml/psd-input/tml.psd --target spine \
          --output build/spine-output-run-20261105 --set json=true"
```

结果：`tml.json`、`tml.atlas`、`tml_0.png` 均生成；JSON 头部为 Spine `4.2.0`。实测统计：2 bones、28 slots、25 mesh attachments，并带有大量 `param/*` 和 `clip/*` 动画。

`tml.spine.report.json` 共 87 条损失：

- 56 条 `baked`：参数、Warp lattice、blend shape 被烘焙成采样姿态/网格 key；
- 8 条 `approximated`：遮罩、骨骼在 warp 下的旋转、参数网格等被近似；
- 23 条 `dropped`：主要是 Cubism physics pendulum 输出，Spine 目标没有等价角度通道。

因此它适合作为“PSD/Live2D → Spine 4.2 转换器与基准实现”，不适合作为无损 Live2D 参数/物理转换器。PetAnything 若需要原生 Spine 参数与动作，应把 PSD2Live 的中间 IR/网格算法作为参考，并自行定义动作保真策略。

### 合成栅格预览

为得到整角色而不是 atlas，另外运行了 MIT raster target：

```sh
JAVA_HOME=/opt/homebrew/opt/openjdk@21 ./gradlew run --no-daemon \
  --args="export examples/tml/psd-input/tml.psd --target png-sequence \
          --output build/raster-preview-run-20261105 --name tml \
          --set clip=Idle --set fps=1 --set size=768 \
          --set physics=false --set background=00000000"
```

结果：生成 12 张 768px 透明 PNG；`tml_0000.png` 是 Idle 首帧的合成预览。该导出报告仅有“结构栅格化”和“物理烘焙”两项预期损失。

另外用同一条 raster 管线导出了 512px、8fps、96 帧的透明 `tml.gif` 动态预览；GIF 额外有 256 色/1-bit 透明度损失，正式帧序列不建议使用 GIF 作为交付格式。

### PSD2Live 值得看的代码位置

- `format-model/`：MIT，角色/骨骼/网格的中间模型；适合研究 PetAnything 的 IR 边界。
- `format-compile/`：MIT，编译/导出框架。
- `targets/spine/`：MIT，Spine 4.2 JSON/二进制/atlas 写出器；本次已实测生成 JSON。
- `targets/raster/`：MIT，序列帧/GIF 等栅格导出。
- `core/`、`umamo/`、应用和 Cubism/PSD 目标：根项目 GPL-3.0，不能把“整个仓库 MIT”理解成可直接闭源集成。

## Textoon：实际跑通与阻塞点

环境：uv Python 3.11 虚拟环境 `.local/research/textoon-venv`，只安装了导入/图像 smoke test 所需的 Transformers、WebSocket、Pillow、NumPy、OpenCV 和阿里云 SDK，没有安装 PyTorch、ComfyUI、SDXL 权重或 Qwen 权重。

### 已跑通

```sh
python3 -m compileall -q .
PYTHONPATH=. .local/research/textoon-venv/bin/python main.py --help
```

`compileall` 通过；`main.py --help` 能正常列出命令行参数。使用仓库现有图片做纯图像处理 smoke test，宽高变换、OpenCV/PIL 往返和 mask 转换均通过。

前端：`live2d-chatbot-demo/` 的 `npm ci` 会因为锁文件缺少多个 esbuild 可选包而失败；使用不改 lockfile 的 `npm install --ignore-scripts --package-lock=false` 后，`npm run build` 成功（Vite 4.5.14，149 modules）。构建会重写 `dist/`，本次已恢复 checkout 内被重写的两个跟踪文件。

### 完整生成未跑通（是外部前置条件缺失，不是“模型效果通过”）

```sh
PYTHONPATH=. .local/research/textoon-venv/bin/python main.py \
  --text_prompt '一只蓝色猫咪，白色围巾' --translation_services google
```

调用在提示词解析阶段停止：`assets/model_configuration.json` 指向 `checkpoints/qwen2_5-1_5b-20250224-merged`，该目录未提交，Transformers 将其当作 Hugging Face 路径尝试访问并返回 401/代理失败。即使补齐该模型，完整链路仍要求：

1. 可用的 PyTorch（README 锁定 2.5.0）和 TextoonPromptParsing 权重；
2. `assets/haimeng/runtime20250208` 下的绑定 Live2D 模型/纹理（当前 checkout 缺失）；
3. 已启动的 ComfyUI、旧版本自定义节点、SDXL checkpoint 和 ControlNet；配置文件当前仍是 `x.x.x.x:xx`；
4. README 要求的海梦素材 EULA/数据准备以及翻译服务。

本次没有下载这些大模型、没有调用付费翻译/API，也没有用外部模型结果冒充生成结果。

### Textoon 的架构价值

它不是“任意图片自动绑定 Live2D”，而是固定模板换皮流水线：

`中文描述 → Qwen2.5 属性抽取/翻译 → 固定部件选择 → 拼装模板控制图 → ComfyUI SDXL 生成/补全 → 按固定 UV/矩形把部件贴回预绑定 Live2D 纹理 → 复制 model3/moc3 包`。

最值得参考的是 `assets/model_configuration.json` 的部件语义映射、`utils/transfer_part_texture.py` 的纹理矩形/UV 回填、`modules/inpainting_occlusion.py` 的遮挡补全接口和 `text2live2d.py` 的流水线编排。默认海梦资产、SDXL 工作流和外部 Live2D 模板不应直接作为 PetAnything 商业模板。

## 许可证与社区集成建议

- **Textoon：需确认授权。** README 有 Apache-2.0 徽章，但 checkout 没有根目录 `LICENSE` 文件；README 同时要求遵守 Live2D Free Material License Agreement。代码、海梦模板、纹理、绑定模型和第三方 ComfyUI/SDXL 资产不能按“Apache 全仓库”处理。若要把实现或模板打包进社区/商业服务，应向维护者和模板权利人取得书面许可，明确代码、模型、模板、用户下载/二次分享和 SaaS 输出的范围。
- **PSD2Live：可拆分复用，但必须按模块履约。** 根应用/`umamo`/Cubism/PSD 目标是 GPL-3.0；`format-model`、`format-compile`、`targets/spine`、`targets/raster` 等目录有独立 MIT LICENSE。闭源商业产品优先只复用独立 MIT 模块并保留版权/许可证；若链接或改造 GPL 应用层，按 GPL-3.0 评估源码提供和衍生作品义务，必要时与版权持有人谈商业授权。仓库内 Cubism SDK 仍是 Live2D 专有组件，不能因为 PSD2Live 开源就再分发。
- **示例素材单独看。** `psd2live-examples` 的 README 声明示例为 CC0 1.0；这不自动覆盖其它仓库的模板、模型、纹理或用户上传素材。

## 对 PetAnything 的直接结论

1. **Live2D 模板换皮**：参考 Textoon 的“语义部件选择 + 固定 UV 回填”思想，但换成 PetAnything 自有/获授权的宠物模板和国产模型 API；不要把 Textoon 的海梦资源或默认 Live2D 模型当作社区公共模板。
2. **Spine 自动生成**：可以先把 PSD2Live 的 MIT `format-model`/`targets/spine` 当作实验性导出器；上线前必须把报告中的 87 条损失纳入验收，并为每个动作定义允许的烘焙/丢失阈值。
3. **帧序列**：优先使用 PSD2Live MIT raster 思路或自有渲染器，把统一 IR 的采样姿态直接导出为帧；不依赖 GPL 桌面应用层。
4. **社区策略**：仓库代码可做“参考实现/插件适配”，但 Textoon 需要先拿到明确许可证解释，PSD2Live 则按 MIT 模块隔离或正式谈 GPL 商业授权。私下谈授权不是必需步骤，但涉及 Textoon 模板/资产和 PSD2Live GPL 应用层时，书面确认能显著降低后续社区分发风险。

## 产物位置

- [Textoon checkout](/Users/howtion/Petanything/.local/research/studio-repos-2026-11-05/Textoon)
- [PSD2Live checkout](/Users/howtion/Petanything/.local/research/studio-repos-2026-11-05/psd2live)
- [PSD2Live Cubism 输出](/Users/howtion/Petanything/.local/research/studio-repos-2026-11-05/psd2live/build/example-output-run-20261105)
- [PSD2Live Spine 输出](/Users/howtion/Petanything/.local/research/studio-repos-2026-11-05/psd2live/build/spine-output-run-20261105)
- [Textoon 研究虚拟环境](/Users/howtion/Petanything/.local/research/textoon-venv)

