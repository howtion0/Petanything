# PetAnything Studio：国产模型、自动拆层与三格式生成调研

信息核对日期：**2026-11-05，Asia/Taipei**。面向商业产品，技术栈为 Python + ComfyUI，可切换本地推理与中国厂商 API。

本报告完成了资料检索、模型卡、许可证和部分格式解析源码的检查；**没有调用付费生成 API，没有进行模型效果实测、显存实测、交叉编译或实板测试**。下文的效果评价区分厂商展示与工程判断；“立即可用”表示已有可接入组件并有相应商用许可，不表示 PetAnything 已集成或验收通过。

日期规则：有明确发布日期则列发布日；没有则列仓库/模型最后更新日，或写“发布日期未找到，2026-11-05 核对”。GitHub 的 pushed_at 与 Hugging Face 的 lastModified 是仓库活动时间，不能当作新模型发布日期。精确模型元数据留在 `.local/research/petanything-studio-2026-11-05/`，不进入发布包。

许可规则：代码、主权重、文本编码器/VAE、LoRA、训练数据、素材、SDK 分别判断。API 未开放的代码和权重写“未公开”，付费调用不等于获得权重再分发权。本文采用“**中国团队发布的生成模型主干**”作为国产范围；外部文本编码器、VAE 等依赖单独注明。若要求所有依赖也必须国产，需要再收紧白名单。SDXL 的国内微调不纳入推荐国产生成主干。

## 先做的技术选择

1. **三种导出共享语义部件和动作意图，但不强行共享完全相同的变形表示。** Live2D 的 ArtMesh/Deformer/参数曲线与 Spine 的 bones/weights/IK 不同；IR 应允许各格式的附加字段。
2. **首发路线建议采用国产图像 API + 自有绑定模板 + Python 几何和打包。** 可先用 Qwen-Image-2.1 Pro API 生成透明部件，Seedream 5.0 Flash/Pro 拆层与定点编辑；逐步用 Z-Image、Qwen-Image-Edit-2511 和 Layered 替换 GPU 推理环节。
3. **帧序列默认从已生成的骨骼模型离屏渲染。** 这样三种产物的身份、服饰和动作保持一致，也省掉视频生成费用。Wan/可灵/Seedance/Vidu/海螺作为额外“自由动作”模式。
4. **最新公开权重不等于最新可免费商用权重。** Qwen-Image-2.1 的公开权重是 Research License，不能直接用于商业服务；2512、Edit-2511 和 Layered 仍为 Apache-2.0。商业 API 是另一条授权路径。[2.1 许可证](https://huggingface.co/Qwen/Qwen-Image-2.1/blob/main/LICENSE)、[Qwen 模型集合](https://huggingface.co/collections/Qwen/qwen-image)。

## 总表：按商业产品采用状态分组

“需确认授权”也包含必须接受专用 SDK 条款、登记商用、或权重许可链仍有缺口的情形；不是一律禁止。工程尚不成熟的组件也单列风险。

| 分组 | 组件与链接 | 代码许可 | 权重/素材许可 | 商用结论 | 显存/运行条件 | ComfyUI | 一句话结论 |
|---|---|---|---|---|---|---|---|
| 立即可用 | [Z-Image / Turbo](https://github.com/Tongyi-MAI/Z-Image) | Apache-2.0 | Apache-2.0 | 允许 | Turbo 官方称 16GB 消费卡可用 | 原生 | 24GB 本地角色草稿和批量出图首选 |
| 立即可用 | [Qwen-Image-2512](https://huggingface.co/Qwen/Qwen-Image-2512) | Apache-2.0 | Apache-2.0 | 允许 | 20B，24GB 需量化/卸载 | 原生 | 高质量生成备选，显存压力大 |
| 立即可用 | [Edit-2511](https://huggingface.co/Qwen/Qwen-Image-Edit-2511) | Apache-2.0 | Apache-2.0 | 允许 | 24GB 需量化/卸载 | 原生 | 本地身份一致编辑的主选 |
| 立即可用 | [Qwen-Image-Layered](https://huggingface.co/Qwen/Qwen-Image-Layered) | Apache-2.0 | Apache-2.0 | 允许 | 20B，多层输出；24GB 需卸载 | 原生 | 国产拆层起点，需要语义映射和补层 |
| 立即可用 | [InstantX Qwen ControlNet](https://huggingface.co/InstantX/Qwen-Image-ControlNet-Union) | 推理框架另计，Diffusers Apache-2.0 | Apache-2.0 | 允许 | 在 Qwen 基础上增加开销 | 原生/社区 | 支持姿势、边缘、深度约束 |
| 立即可用 | [Z-Image Fun ControlNet 2.1](https://huggingface.co/alibaba-pai/Z-Image-Turbo-Fun-Controlnet-Union-2.1) | VideoX-Fun Apache-2.0 | Apache-2.0 | 允许 | 24GB 是合理工程起点，非本轮实测 | 原生/VideoX-Fun | 模板轮廓与姿态控制优先试它 |
| 立即可用 | [Qwen 商业 API](https://help.aliyun.com/zh/model-studio/qwen-image-generation-and-editing-api-reference) | 服务端未公开 | 服务端未公开；按服务条款 | 可接商用应用；再销售具体权利按合同 | 客户端无需 GPU | core 已有 3.0 API 节点；2.1 可自封装直连 | 2.1 Pro/Turbo 的 RGBA 很适合部件生成 |
| 立即可用 | [Seedream 5.0 API](https://docs.volcengine.com/docs/ark/seedream-5-0-pro?lang=zh) | 未公开 | 未公开；按服务条款 | 同上 | 客户端无需 GPU | core 已有 Pro/Flash 与拆层节点 | 当前纯 API 拆层的重要候选 |
| 立即可用 | [Wan2.2](https://github.com/Wan-Video/Wan2.2) | Apache-2.0 | Apache-2.0 | 允许 | 5B 官方卸载配置 24GB；14B 原版通常需 80GB | 原生，含首尾帧例子 | 本地自由动作视频主选 |
| 立即可用 | [Animated Drawings](https://github.com/facebookresearch/AnimatedDrawings) | MIT | 检测/姿态权重 MIT；外部动作分别核对 | 项目代码、所列模型可商用 | CPU 可走流程，未找到统一最小显存 | 未找到官方节点 | 可借鉴 2D 自动绑骨，不能直接当 Spine 导出器 |
| 立即可用 | [earcut](https://github.com/mapbox/earcut) / [libigl](https://github.com/libigl/libigl) | ISC / MPL-2.0，部分依赖另计 | 不适用 | 按各自条件允许 | CPU | 自定义节点 | 三角剖分与蒙皮可不依赖生成模型 |
| 立即可用 | [DragonBones Tools](https://github.com/DragonBones/Tools) | MIT | 不适用 | 允许 | CPU/Node.js | 未找到官方节点 | 互转可参考，不能保证 Spine 4.2 无损 |
| 立即可用 | [ComfyUI core](https://github.com/Comfy-Org/ComfyUI/blob/master/LICENSE) | GPL-3.0 | 不适用 | 允许收费，分发履行 GPL | 随模型 | 本体 | 服务端运行与桌面分发应分别设计 |
| 需确认授权 | [Qwen-Image-2.1 / Turbo 本地](https://huggingface.co/Qwen/Qwen-Image-2.1-Turbo) | 自有发布材料受 Qwen Research；Diffusers 自身 Apache-2.0 | Qwen Research，仅非商用 | 商用须另获许可 | 7B，CPU offload 可用；最小显存未找到 | 原生 | 不能把“公开权重”当成 Apache 升级版 |
| 需确认授权 | [MiniMax-H3 本地](https://huggingface.co/MiniMaxAI/MiniMax-H3) | 主项目链接 H3 Community License，第三方文件另计 | H3 Community License | 允许地域内有条件商用；排除美/EU/UK/韩，年营收超 $2000万需书面许可 | 公开模型33B级，24GB统一最低配置未找到 | 官方已支持 | 视频 API 可用，但本地部署有专用许可门槛 |
| 需确认授权 | [Kolors](https://github.com/Kwai-Kolors/Kolors) | Apache-2.0 | Kolors Model License | 3 亿 MAU 以下也要登记 | 官方最小值未找到；16–24GB 为预算 | 有 | 老牌中文模型，但商用流程比 Qwen/Z 繁琐 |
| 需确认授权 | [HunyuanImage](https://github.com/Tencent-Hunyuan/HunyuanImage-3.0) | 腾讯专用许可 | 腾讯专用许可 | 地域、规模及用途限制 | 2.1 量化卸载 24GB；3.0 多卡 | 有，节点许可另核对 | 3.0 不适合单张 24GB 首发 |
| 需确认授权 | [HiDream-I1](https://huggingface.co/HiDream-ai/HiDream-I1-Full) | MIT | DiT MIT；Llama 3.1、T5、VAE 另计 | 有条件允许 | 17B，24GB 需量化/卸载 | 原生 | 不能把整个管线都标成 MIT |
| 需确认授权 | [Live2D SDK / 自有模板](https://www.live2d.com/en/download/cubism-sdk/release-license/) | Live2D 专用许可 | 画师合同；Core 专用许可 | 需匹配 SDK 和模板再分发范围 | 普通图形环境 | 需自封装 | 绑定资产授权是商业模板换皮的核心前提 |
| 需确认授权 | [Spine Runtimes](https://github.com/EsotericSoftware/spine-runtimes/blob/4.2/LICENSE) | Spine Runtimes License | 无神经权重；美术另计 | 按 Editor/Runtime 条款 | CPU/GPU 渲染 | 需自封装 | JSON 生成器许可不会免除运行库条款 |
| 需确认授权 | [BiRefNet 已发布权重](https://github.com/ZhengPeng7/BiRefNet/issues/306) | MIT | 模型卡 MIT，但作者确认训练集授权问题 | 不建议未经澄清作为默认商用抠图权重 | 官方 FP16 1024 约 3.45GB | 社区节点 | 须核对具体 checkpoint，不能仅看 MIT 标签 |
| 需确认授权 | [RIFE](https://github.com/hzwer/ECCV2022-RIFE) | MIT | 独立权重商用许可未找到 | 源码可商用，固定权重须核实 | 分辨率相关，最小值未找到 | 社区节点 | 少量补帧有用，像素风未必适合 |
| 需确认授权 | [PSD2Live](https://github.com/tsunehimatoi/psd2live) | 应用 GPL-3.0；中间格式/部分导出 MIT | 不自带统一生成权重 | 代码允许商用；Cubism 相关组件另核对 | CPU/图形环境 | 未找到官方节点 | 有自动绑定和实验性 Spine 4.2 导出，先验证兼容 |
| 不建议用 | [See-through 默认生成链](https://huggingface.co/layerdifforg/seethroughv0.0.2_layerdiff3d) | Apache-2.0 | Open RAIL 继承 + Apache 自有贡献 | 权重允许有条件商用 | 1280 约 12–16GB；NF4 约 8GB | 有 | 因 SDXL/Animagine 底模不符合本项目国产生成主干要求 |
| 不建议用 | [Textoon 原配链](https://github.com/Human3DAIGC/Textoon) | 未找到独立通用代码许可 | SDXL 微调及 Live2D 模板各自条件 | 不可直接认定可商用复用 | 完整管线最低值未找到 | 使用 ComfyUI 工作流 | 可研究方法，不原样纳入商用依赖 |
| 不建议用 | [spine-animation-ai](https://github.com/GenielabsOpenSource/spine-animation-ai) | PolyForm Noncommercial 1.0.0 | 不适用/外部素材另计 | 当前许可不允许你的商业用途 | CPU 工具为主 | 非必要 | 排除代码复用，只作概念参考 |
| 不建议用 | [BRIA RMBG 开放权重](https://huggingface.co/briaai/RMBG-2.0) | 实现与权重分开 | 非商用专用许可 | 商用需单独购买 | 随模型 | 有 | 不因它使用 BiRefNet 架构就当成 MIT 权重 |
| 不建议用 | 来源不明的 B 站拆层整合包、Civitai/网盘 LoRA | 未找到即不明确 | 未找到即不明确 | 未获明确授权不纳入产品 | 未找到 | 可能有 | 教程演示、可下载和可商用是三件事 |

各行发布日期与证据细节见以下 1–31 项。

## A. 角色生成

### 1. Qwen-Image 全系列与 API / 本地边界

核对官方账号公开模型列表及模型卡，当前最新公开图像权重系列为 **Qwen-Image-2.1**，其较新变体为 **2.1-Turbo（模型卡更新2026-10-12）**；最新列入百炼的商业图像系列包括 **3.0 / 3.0-pro**。不是停留在 2512，也不能把 3.0 当作已有公开权重。

| 版本 | 发布/更新信息 | 代码许可 | 权重许可及商用 | 显存 | 节点/结论 |
|---|---|---|---|---|---|
| [Qwen-Image](https://huggingface.co/Qwen/Qwen-Image) | 2025-08 发布；HF 更新 08-18 | Apache-2.0 | Apache-2.0，可商用 | 20B；DiT BF16 参数本身约 40GB，完整运行还需编码器与激活 | 原生；旧基线 |
| [Qwen-Image-2512](https://huggingface.co/Qwen/Qwen-Image-2512) | 官方发布 2025-12-31 | Apache-2.0 | Apache-2.0，可商用 | 24GB 采用 FP8/GGUF、编码器卸载、VAE 分块；统一官方最小值未找到 | 原生；免费商用本地生成主选之一 |
| [Edit / Edit-2509 / Edit-2511](https://github.com/QwenLM/Qwen-Image) | HF 分别更新 2025-08-25、09-22、12-23 | Apache-2.0 | Apache-2.0，可商用 | 见第 6 项 | 原生；独立编辑分支 |
| [Layered](https://huggingface.co/Qwen/Qwen-Image-Layered) | 权重更新 2025-12-19；论文 12-17 | Apache-2.0 | Apache-2.0，可商用 | 见第 10 项 | 原生；独立拆层分支 |
| [Qwen-Image-2.1](https://huggingface.co/Qwen/Qwen-Image-2.1) | Research License 日期 2026-09-20；HF 更新 09-30 | 发布材料受 Research License；Diffusers 自身另计 | 仅非商用，商业授权需申请 | 7B 视觉生成主干；可 offload；官方最小值未找到 | 原生；有透明 RGBA、最多 10 参考图，但本地商业服务需另授权 |
| [Qwen-Image-2.1-Turbo](https://huggingface.co/Qwen/Qwen-Image-2.1-Turbo) | HF创建2026-10-09、更新10-12；明确发布日期未找到 | Qwen Research；Diffusers 自身另计 | 仍是仅非商用，不因Turbo变为宽松许可 | 同7B主干，8步；最小显存未找到 | 有对应推理支持；更快但不能直接商用部署 |
| [2.1-PE-T2I](https://huggingface.co/Qwen/Qwen-Image-2.1-PE-T2I)、[PE-I2I](https://huggingface.co/Qwen/Qwen-Image-2.1-PE-I2I) | HF更新2026-09-20 | Qwen Research | Qwen Research，商用另授权 | Qwen3.5-VL 9B 提示词改写，非图像生成主干；最低显存未找到 | 不是另一套生图权重；自封装或Transformers调用 |
| [2.0 / 2.0-pro 及日期快照；2.1-pro / 2.1-turbo；3.0 / 3.0-pro API](https://help.aliyun.com/zh/model-studio/qwen-image-generation-and-editing-api-reference) | API 文档更新 2026-10-10；各具体发布日未全部找到 | 服务端未公开 | 服务端权重未公开；按 API 服务合同 | 客户端无需 GPU | 2.0/3.0 未找到对应官方公开权重；2.1 API 不能假定等于公开 7B checkpoint |

**二次元和全身立绘：** 官方支持多种艺术风格，但未找到专门面向“Live2D 模板全身立绘”的统一测试集或成功率。工程判断：可作为母版生成器，必须固定全身构图、四肢分离、少遮挡、服饰复杂度；文字与海报榜单不能代替可绑定性评估。2.1 的 RGBA 展示有利于透明角色资产，和“已拆好眼白/口腔/后发”不是同一能力。

### 2. Z-Image / Z-Image-Turbo

来源：[官方仓库](https://github.com/Tongyi-MAI/Z-Image)、[Turbo 模型卡](https://huggingface.co/Tongyi-MAI/Z-Image-Turbo)、[基础版模型卡](https://huggingface.co/Tongyi-MAI/Z-Image)。Turbo 发布 2025-11-26，基础版发布 2026-01-27；HF 最后更新分别为 2026-01-30、01-28。

代码、主要权重均 Apache-2.0，允许商用。6B 主干；Turbo 官方为 8 NFE，H800 上亚秒级，官方称适配 16GB 消费卡。**未找到可直接套用到任意 24GB 卡的固定秒数**。24GB 可优先使用 BF16/FP8 与编码器卸载；8GB 社区量化不等于官方统一要求。

ComfyUI 已原生支持。基础版约 50 步、支持负面提示和微调；Turbo 快、身份/构图多样性较低，官方模型表也不把它作为最佳微调起点。动漫效果有多风格展示，未找到角色拆层适用性的官方量化成绩。**结论：Turbo 用于草稿和批量候选，基础版更适合自有风格/角色 LoRA。** Omni-Base 和 Edit 在官方模型表仍标 To be released，不能按描述认定权重已发布。

### 3. Seedream 5.0：版本、官方单价与多图一致性

来源：[方舟教程](https://docs.volcengine.com/docs/ark/seedream-5-0-pro?lang=zh)、[Image API](https://docs.volcengine.com/docs/ark/image-generation-api?lang=zh)、[方舟官方定价](https://docs.volcengine.com/docs/ark/model-pricing?lang=zh)。Pro/Flash 专属教程更新 2026-10-13，通用教程更新 2026-11-02；价格为 2026-11-05 读取的人民币按量价。

| 型号 | Model ID / 快照 | 输出价格 | 参考图上限 | 其他 |
|---|---|---|---|---|
| 5.0 Lite | `doubao-seedream-5-0-260128`，亦支持 lite 别名 | ¥0.22/张，输入免费 | 最多 14，且输入参考图 + 输出图 ≤15 | 模型列表标即将下线，不宜作为长期唯一依赖 |
| 5.0 Pro | `doubao-seedream-5-0-pro-260628` | 普通图 ≤261 万像素 ¥0.30，超出 ¥0.60；拆层每个输出 ≤261 万像素 ¥0.15，超出 ¥0.30 | 普通生图最多 10；拆层仅单张输入 | 输入第一张免费，第二张起 ¥0.02/张 |
| 5.0 Flash | `doubao-seedream-5-0-flash-260915` | ¥0.12/输出张，输入免费 | 普通生图最多 10；拆层仅单张输入 | 低成本候选，支持拆层 |

闭源服务：代码、权重未公开；客户端不需要 GPU。面向商用应用提供服务，但 API 合同、原始素材权利与模板转售范围分别处理。后续核查 [ComfyUI core 的 ByteDance API 节点源码](https://github.com/Comfy-Org/ComfyUI/blob/master/comfy_api_nodes/nodes_bytedance.py)已确认 Pro/Flash 和图层分离请求类型存在。官方 Partner Nodes 通道与直连方舟是不同计费接入，本文价格用方舟牌价；商业后台也可自写薄封装直连方舟，保留完整边界框与图层元数据。

厂商展示支持参考图融合和主体一致性；**未找到二次元同角色多视图/模板 UV 对齐的官方成功率**。结论：Pro 用母版与难编辑，Flash 做批量候选和拆层；最多 10 图是 Pro/Flash 的限制，不能沿用 Lite 的 14 图。

### 4. 其他国产模型

| 项目/日期/链接 | 代码许可 | 权重许可与商用限制 | 显存和 ComfyUI | 一句话结论 |
|---|---|---|---|---|
| [HunyuanImage-2.1](https://github.com/Tencent-Hunyuan/HunyuanImage-2.1)，2025-09 系列，精确发布日期此轮未核实 | 腾讯 Hunyuan 专用许可，须读该版本 LICENSE | Hunyuan 社区许可；不能写 Apache-2.0 | 官方 2K 最低 24GB 条件为 FP8 + CPU offload；有社区/原生支持路径 | 消费卡能跑，但优先级低于无地域附加条件的候选 |
| [HunyuanImage-3.0 / Instruct / Distil](https://github.com/Tencent-Hunyuan/HunyuanImage-3.0)，3.0 发布 2025-09-28，后两者 2026-01-26 | Tencent Hunyuan Community License | 同专用许可；EU、UK、韩国不在授权地域，超 1 亿 MAU 需单独许可；禁止用输出改进其他 AI 模型等 | 官方推荐 Base ≥3×80GB，Instruct/Distil ≥8×80GB；社区节点有单独非商用/双许可案例 | 不作为 24GB 默认方案；不能仅看 active 13B 推导显存 |
| [Kolors](https://github.com/Kwai-Kolors/Kolors)，Model License 日期 2024-07-06 | Apache-2.0 | Kolors Model License：≤3 亿 MAU 仍须向许可方登记；超出需获特别许可 | 官方统一最小显存未找到；16–24GB 是配置预算；有 ComfyUI 节点 | 中文友好，但有登记和模型用途限制 |
| [HiDream-I1 Full/Dev/Fast](https://github.com/HiDream-ai/HiDream-I1)，2025-04 发布，Full 模型卡更新 2025-07-17 | MIT | DiT 为 MIT；T5、FLUX Schnell VAE、Llama 3.1 编码器分别受 Apache-2.0 / Llama 条款等 | 17B；Comfy 文档建议至少 24GB、较高分辨率 40GB+，24GB 依赖量化/卸载；原生节点 | 可商用但不是整条管线 MIT，也不是最轻选项 |
| [LongCat-Image / Edit](https://github.com/meituan-longcat/LongCat-Image)，2025-12 技术报告；2026-03-22 有集成更新 | Apache-2.0 | 官方主模型 Apache-2.0；外部依赖另计 | 官方例子 CPU offload 约 17GB；有 ComfyUI 路径 | 6B 生成和编辑备选，需补动漫样本验证 |

Hunyuan 的具体限制以[该版本原始 LICENSE](https://github.com/Tencent-Hunyuan/HunyuanImage-3.0/blob/main/LICENSE)为准，不能引用节点作者把主模型误写为 Apache 的注释。

### 5. 国产主干的姿势 / 线稿控制

| 方案与日期 | 代码 / 权重许可 | 控制内容 | 显存与节点 | 结论 |
|---|---|---|---|---|
| [InstantX/Qwen-Image-ControlNet-Union](https://huggingface.co/InstantX/Qwen-Image-ControlNet-Union)，更新 2025-08-26 | Diffusers Apache-2.0；权重 Apache-2.0 | Canny、soft edge、depth、pose | 20B 基础模型 + ControlNet；24GB 要量化/卸载；ComfyUI 支持 | Qwen 老 20B 主干控制方案，别直接加载到 2.1 架构 |
| [Z-Image-Turbo-Fun-Controlnet-Union-2.1](https://huggingface.co/alibaba-pai/Z-Image-Turbo-Fun-Controlnet-Union-2.1)，更新 2026-02-26 | VideoX-Fun Apache-2.0；权重 Apache-2.0 | Pose、Canny、HED、Depth、MLSD、Scribble、Gray；有 lite 和补绘版本 | 具体最低显存未找到；24GB 优先 lite、顺序加载；有节点 | 模板轮廓生成首选尝试 |
| [Z-Image 基础版对应 Fun ControlNet](https://huggingface.co/alibaba-pai/Z-Image-Fun-Controlnet-Union-2.1)，发布日未找到，查询日核对 | 框架/权重 Apache-2.0 | 同类多控制，针对基础版 | 不能混用 Turbo/base 适配器；有节点路径 | LoRA 与基础版生成搭配使用 |
| [Qwen-Image-2.1-Fun-Controlnet-Union](https://huggingface.co/alibaba-pai/Qwen-Image-2.1-Fun-Controlnet-Union)，2026-09 系列 | 框架另计；适配器 Qwen Research | 多控制条件 | 有社区支持；最小显存未找到 | 因权重非商用，不进入免费商用本地组合 |

Canny/OpenCV 可 CPU 生成，无神经权重。DWPose/MMPose 的检测器和姿态权重许可另核对。轮廓控制能约束形状，**不能保证生成图像逐像素落在模板 UV 中**，最后仍需遮罩、锚点配准和重采样。

## B. 角色一致性编辑

### 6. Qwen-Image-Edit 最新独立分支

截至查询，独立的 `Qwen-Image-Edit-*` 官方公开分支最新为 **2511**，发布/模型卡更新 2025-12-23；统一生成编辑的新系列另有 2.1 和商业 3.0。[模型卡](https://huggingface.co/Qwen/Qwen-Image-Edit-2511)、[ComfyUI 官方工作流](https://docs.comfy.org/tutorials/image/qwen/qwen-image-edit-2511)。

代码/权重 Apache-2.0，可商用。20B，原生 ComfyUI；24GB 推理采用量化、CPU offload、单批次，官方统一最低显存未找到。

| 需求 | 证据与适用程度 | 对产品的限制 |
|---|---|---|
| 改表情 | 官方展示身份保持编辑；可以作为表情候选生成 | 不保证眼睑、瞳孔、嘴角位置不动 |
| 改动作 | 官方展示多图编辑和人物一致性 | 大幅动作可能改变衣物褶皱、手指和配饰 |
| 改视角 | 官方明确展示基础模型直接产生新视角 | 背面和被遮挡花纹属于推测，不是对原设定的恢复 |
| 补全遮挡 | 可设计局部编辑/补绘流程 | 未找到专门“后发、眼白、口腔完整恢复”的官方基准 |
| 已知局限 | 官方称缓解 drift，未宣称消除；公开资料没有统一失败率 | 连续编辑应每次回引母版，固定遮罩和锚点，别无限串联结果 |

最后一栏为工程风险判断，非本轮效果测试结论。

### 7. 多参考图与 LoRA

| 方案/日期/来源 | 代码 / 权重 | 显存 / ComfyUI | 商用与结论 |
|---|---|---|---|
| Edit-2509/2511，日期见第 1 项 | Apache-2.0 / Apache-2.0 | 20B，24GB 需量化卸载；原生 | 可商用，多图编辑先试，无需一开始为每宠训练 LoRA |
| Qwen-Image-2.1 Pro/Turbo API，2026-10-10 文档 | 服务端均未公开 | 无本地显存；自封装 API 节点 | 商业 API 路径，最多 10 参考图并有 RGBA |
| Seedream 5.0 Pro/Flash，2026-10-13 文档 | 服务端均未公开 | 无本地显存；API 节点 | 普通生成最多 10 参考图；对不同部件/服饰使用明确图号指代 |
| [Ostris AI Toolkit](https://github.com/ostris/ai-toolkit)，仓库更新 2026-11-04 | 训练代码 MIT；生成底模和训练样本另计 | 支持 Qwen、Z-Image 训练；24GB 配置可尝试量化/卸载，非任意分辨率保证；训练通常独立进程，结果用 ComfyUI LoRA 加载 | 商用允许的底模 + 自有样本训练，不能解除 NC 底模限制 |

建议工作流（设计方案，未执行）：选定母版 → 准备 15–30 张已审查的一致角色图，覆盖全身/头部/服饰/正侧背 → 去除相互矛盾的 AI 图 → 逐图描述视角、表情与服装 → 用商用许可底模训练低秩 LoRA → 留出测试提示，检查换姿势时配色、尾巴、左右配饰是否稳定 → 在 ComfyUI 加载 LoRA + 轮廓控制。数量是启动实验建议，非官方最低训练集要求。

一次性生成单只宠物先用多参考编辑；持续生成几十种动作或同一 IP 多次换装再考虑 LoRA。训练有一次性成本，不能算成每次出图都必须发生的费用。

### 8. 角色设定表工作流

独立、无需训练的“设定表专用国产模型”及其官方完整商用工作流：**未找到可直接认定的统一方案**。可用第 6–7 项模型搭建，许可/显存继承对应模型，ComfyUI 为组合工作流。

建议分两阶段：

1. 生成一张无遮挡全身正面母版，锁定比例、色板、左右标记、配饰和服装文字描述。
2. 每个视图独立请求，参考母版及已经确认的相邻视图；依次正面、3/4、侧面、背面。最后单独生成 6–8 个表情。
3. Python 对齐头顶/脚底/肩线与画布尺寸，拼成设定表；审查标记和服饰在背面的合理性。
4. 若一次请求生成多格设定表，先拆成单格再质检；文字标签由程序画，避免把模型文字错误带进资产。

结论：**分视图生成、共享母版与程序排版更可控；一张多格图只用于预览，不能直接视作严格几何一致数据。**

## C. 图层拆分与遮挡补全

### 9. See-through：版本、23 类、PSD、节点与失败案例

来源：[官方仓库](https://github.com/shitagaki-lab/see-through)、[论文，2026-02-03 起](https://arxiv.org/abs/2602.03749)、[生成权重](https://huggingface.co/layerdifforg/seethroughv0.0.2_layerdiff3d)、[作者许可澄清，2026-09-28](https://github.com/shitagaki-lab/see-through/issues/43)。仓库创建 2026-03-31；API 记录最后推送 2026-10-05，不能据此宣称发布 v0.0.3。

当前主推生成权重 **`seethroughv0.0.2_layerdiff3d`**；深度模型 `seethroughv0.0.1_marigold`；可选 body parsing 为 `l2d_sam_iter2`。有 NF4 变体。

代码 Apache-2.0。生成权重自有贡献 Apache-2.0，并继承 Animagine XL 4.0 / SDXL 的 Open RAIL++-M、LayerDiffuse 的 Open RAIL-M、VAE 的 MIT；深度模型继承 Marigold 的 Open RAIL++-M；SAM-HQ body parser 为 Apache-2.0。**作者已经明确允许三类权重商用**，服务条款须传递 Open RAIL 使用限制。旧文章说“权重协议未声明”已落后于这次更新；也不能反向说“全部 Apache”。

官方 BF16 1280 约 12–16GB；NF4/块交换可在约 8GB，速度受卸载影响。ComfyUI 包装有 [jtydhr88/ComfyUI-See-through](https://github.com/jtydhr88/ComfyUI-See-through)，README 标 MIT，但封装中的上游代码和权重保留各自许可。该封装未必覆盖当前上游全部变化。

**23 个语义类别**来自官方 [`VALID_BODY_PARTS_V3`](https://github.com/shitagaki-lab/see-through/blob/main/common/live2d/scrap_model.py)，不是猜测的 Live2D 分层标准：

| # | 原始名称 | 中文 | # | 原始名称 | 中文 |
|---|---|---|---|---|---|
| 1 | front hair | 前发 | 13 | mouth | 嘴 |
| 2 | back hair | 后发 | 14 | neck | 脖子 |
| 3 | headwear | 头饰 | 15 | neckwear | 颈饰 |
| 4 | face | 脸 | 16 | topwear | 上装 |
| 5 | irides | 虹膜 | 17 | handwear | 手部穿戴/相关区域 |
| 6 | eyebrow | 眉毛 | 18 | bottomwear | 下装 |
| 7 | eyewhite | 眼白 | 19 | legwear | 腿部穿戴 |
| 8 | eyelash | 睫毛 | 20 | footwear | 鞋 |
| 9 | eyewear | 眼镜 | 21 | tail | 尾巴 |
| 10 | ears | 耳朵 | 22 | wings | 翅膀 |
| 11 | earwear | 耳饰 | 23 | objects | 其他物体 |
| 12 | nose | 鼻子 | — | — | — |

类别和实际 PSD 图层数不同：不存在的部件可能不出现，左右拆分、深度拆分会增加实际图层。某些封装仍写“24 层”、输出清单还缺 `neckwear`，不能据此修改官方 23 类定义。`mouth` 也不代表已经分出舌头、牙齿、上下唇和口腔内壁。

PSD 是带透明通道的语义部件栈，按估计深度安排遮挡关系；像素具有画布位置。它**不包含 Cubism 的绑定网格、变形器、参数键形或物理绑定**。源代码有 `--tblr_split` 进一步尝试左右拆分，`--save_to_psd` 输出 PSD。具体组名和最终图层数应读取实际文件，未找到可当作长期 API 的固定 PSD 文件夹 schema。

节点连法：Load Image + SeeThrough Load LayerDiff Model + SeeThrough Load Depth Model → SeeThrough Decompose → SeeThrough Save PSD；也可 Parts To Layers → ComfyUI Create Layered Image。低显存先缓存 tag embedding、卸载文本编码器，降 depth resolution，最后尝试 group offload。不要把极低 allocated VRAM 数字当作整机显存占用。

失败证据：[细节与线条损失、婚纱面纱和尾巴缺失，Issue 23](https://github.com/shitagaki-lab/see-through/issues/23)；[非方形 PSD 宽高反转报告，Issue 46](https://github.com/shitagaki-lab/see-through/issues/46)；另有手部穿戴分类、遮挡关系排序和非典型画风问题。Issue 是报告，不意味着每个版本都必然重现。**结论：动漫拆层研究很有价值，但其 SDXL 生成链不符合本项目国产生成模型要求。**

### 10. Qwen-Image-Layered

发布权重更新 2025-12-19；截至查询未找到官方 `Layered-260x` 或 `Layered-2.1` 新版。[官方模型卡](https://huggingface.co/Qwen/Qwen-Image-Layered)、[ComfyUI 原生工作流](https://docs.comfy.org/tutorials/image/qwen/qwen-image-layered)、[论文](https://arxiv.org/abs/2512.15603)。

代码、权重 Apache-2.0，允许商用；20B 主干，24GB 应采用量化/CPU offload、640 桶、少层逐步递归；官方统一最低显存未找到。官方例子推荐 640 桶、50 步、`layers=4`，可变层数与递归拆分均有说明。

可以提供图像描述和控制层数，**未找到“每一层绑定固定语义 ID、指定第 n 层只能是左眼白”的官方硬约束接口**。它能拆出 RGBA 的物体/设计元素，并不天然等价于动漫脸部绑定拆层器。对动漫精细部件的专项成功率未找到。

建议用于“角色/背景/前景”及大部件粗拆，再由关键点、模板语义遮罩、局部编辑生成缺失层；瞳孔、上下眼睑、嘴内部必须专门处理。不要把某个第三方 Stable-Layers LoRA 的许可混到原模型：原模型 Apache，适配器另有许可，未审查不默认启用。

### 11. 其他自动拆层 / PSD 工具

| 项目、日期与链接 | 代码许可 / 权重 | 商用与运行 | 节点与结论 |
|---|---|---|---|
| [illust2psd](https://github.com/CVIndomitable/illust2psd)，更新 2026-03-29 | MIT；SAM2、ISNet、补绘模型另计 | 源码可商用，模型链须逐项核对；支持 CPU/MPS，建议 16GB 系统内存，不等于 16GB 显存 | 未找到官方节点；开发中，可借鉴 PSD 定位与导出 |
| [PNGAL](https://github.com/1mm-module/PNGAL)，README `ui-ver0.45.01e`，推送 2026-09-01 | 自有代码 Apache-2.0；其打包 ComfyUI/See-through 权重和代码各自许可 | 本地 Windows；统一最小显存未找到；默认链包含非国产生成底模 | 内含 ComfyUI 工作流；做 PSD、表情、眨眼、口型与精灵图，不等于生成 moc3 |
| [PSD2Live](https://github.com/tsunehimatoi/psd2live)，推送 2026-11-02 | GPL-3.0 / MIT 模块划分；无统一生成权重 | 可商用，Cubism 预览/组件按自身条款；CPU 和图形环境 | 未找到官方节点；**输入已分层 PSD**，负责绑定/导出，不是解决拆层的同一个项目 |
| B 站“psd 自动拆分 / psd2live2d”整合包 | 未找到可统一确认的原始代码/权重许可 | 不能凭视频描述或网盘链接认定可商用 | 可用于发现项目，正式依赖追溯原作者 |

**结论：先确认工具到底输出 PSD、可变形动画、还是可在官方运行时加载的 moc3，避免把三者算作同一种完成度。**

### 12. 被遮挡区域的专用补全

专门面向“后发、脖子、眼白、口腔内部”且可直接商用的一套国产公开专用权重：**未找到**。See-through 有语义层补全但生成主干不符合本项目约束；Textoon 的模板补绘方式可参考。

可用的国产实现路线：Qwen Edit-2511（Apache-2.0，24GB 量化卸载、原生节点）或 Seedream/Qwen 商业 API（服务端未公开、无本地显存，自写 API 节点），在**单个部件画布**内补绘。用模板完整遮罩定义不可见范围，而不是只在原图上涂一个洞。

| 部件 | 建议生成约束 | 必须程序/人工检查 |
|---|---|---|
| 后发 | 移除前景脸/身体参照遮挡，补足后发整片，再按后发遮罩裁切 | 头转两侧和发根连接是否露洞 |
| 脖子 | 让皮肤延伸到下巴/衣领后方，保留局部肤色和线条 | 是否把衣领或项链烘焙进皮肤 |
| 眼白 | 左右独立完整眼球底层，虹膜和眼睑另层 | 极限注视和闭眼时有无底色缺口 |
| 口腔 | 以画师授权的口腔底层为主，补舌、牙等差分 | 张嘴极值是否穿帮，牙齿是否重复 |

结论：**不可见区域是设计推测，优先由自有模板保证拓扑与覆盖范围；AI 负责风格与纹理，不负责猜出唯一真值。**

## D. Live2D 模板驱动生成

### 13. Textoon：已公开什么

来源：[通义实验室项目页](https://human3daigc.github.io/Textoon_webpage/)、[官方代码](https://github.com/Human3DAIGC/Textoon)、[论文](https://arxiv.org/abs/2501.10020)。论文首发 2025-01-17，仓库最新推送 2025-07-02。

**代码已公开，并非只有论文。** 仓库含 `modules/`、ComfyUI 工作流、应用代码、模板配置和生成模型的流程。PromptParsing 微调模型有 ModelScope 下载入口，基于 Qwen2.5-1.5B；完整专有模板和各模型不是一个统一权重包。

正文方法为：文字解析 → 组合部件轮廓模板 → SDXL/ControlNet 约束外观 → 重编辑 → 分割和补全 → 替换模板纹理并沿用绑定。示例部件有后发、侧发、刘海、眼色、眉、脸型、上装、下装和鞋。**未找到可视为全产品通用规范的、完整固定部件类别枚举**，应以模板配置为准。

仓库 License 段要求遵守 Live2D Free Material License，并要求按 `assets/EULA.pdf` 获取 haimeng 模板；未找到对全部自有 Python 代码明确授予 MIT/Apache 的独立 LICENSE。解析权重的独立、完整商用许可本轮未核实。论文中 4GB 是解析模型的运行描述，不能当作整条生图流水线显存；完整最低显存未找到。

ComfyUI 工作流已提供，但主要是 SDXL 及其二次元微调链。**结论：可复查实现方法；商业产品应重做已授权模板和国产生成模块，不把整个仓库默认当作宽松商用 SDK。**

### 14. 其他模板换皮 / 自动绑定项目

| 候选、日期和来源 | 代码 / 权重 | 商用、资源与 ComfyUI | 与目标的关系 |
|---|---|---|---|
| [PSD2Live](https://github.com/tsunehimatoi/psd2live)，更新 2026-11-02 | 应用 GPL-3.0，部分 IR/导出模块 MIT；不要求生成模型 | 可商用但分发义务及 Cubism 组件另核对；CPU/图形环境；未找到官方节点 | 自动生成网格/变形器、参数、动作和导出，值得做独立样本兼容性实验 |
| [Iki](https://github.com/zeikar/iki)，更新 2026-10-31 | MIT；外接生图模型许可另计 | 代码可商用，WebGL，未找到官方 ComfyUI 节点 | 基于角色命名部件自动绑定的开放 `.iki`，不是 `.moc3` 导出器 |
| [Rev2D](https://github.com/RevStudio/Rev2D)，更新 2026-10-06 | MIT；素材/外部 AI 另计 | 代码可商用，headless/CLI/MCP；未找到官方节点 | 开放 JSON rig，有 Spine 互操作；Live2D 只交换动作等 JSON，明确不支持 moc3 |

另一套同时具备“已绑定 Live2D 模板换皮、完整公开权重、清楚商业授权”的论文实现：**本轮未找到可直接替代 Textoon 的确定候选**。不要把头像驱动、口型视频或 PNGTuber 当作输出完整 Live2D 模型的证据。

结论：模板换皮本身可以是确定性的纹理工程；不必依赖某篇论文代码才可实现。自有模板可先覆盖猫、狗、Q 版人形等少量拓扑，每种模板独立验证。

### 15. model3.json、moc3 与 texture atlas 的关系

来源：[Live2D About Models，更新 2026-01-29](https://docs.live2d.com/en/cubism-sdk-manual/model/)。技术文档非开源组件；使用 SDK 时分别遵守 Framework/Core 与发行许可；无神经权重、无生图显存要求、没有官方 ComfyUI 换皮节点。

`model3.json` 是文件入口清单：`FileReferences.Moc` 指向 `.moc3`，`FileReferences.Textures` 是按顺序排列的纹理页，另有 motions、expressions、physics、pose 等引用。`.moc3` 存储模型、ArtMesh、UV、参数关联与变形数据；**修改 JSON 不能凭空修改绑定或生成新的 moc3**。

换皮需要保持：纹理页索引和顺序、每个 UV 岛的空间位置、轮廓覆盖、透明边缘与 padding；角色五官/关节锚点应与模板一致。改变贴图尺寸而保持相同比例通常不改变归一化 UV，但会改变清晰度、边缘采样和内存；不能移动/旋转/重排 UV 岛而继续沿用旧 moc3。Straight/Premultiplied alpha 与目标渲染器保持一致，检查 clipping、multiply/screen、mipmaps 和缩放时漏色。

工程建议：每个模板附一份 `atlas_layout`、每个 ArtMesh 的语义 ID、遮罩、锚点、可动边界和压力姿势截图。最终生成的是纹理页；保留原已授权 moc3 与动作，按需更新 JSON 路径。涉及拓扑改变时回到模板工程重新导出。

**结论：AI 生成贴图后，程序应把部件配准到模板，再按已知 UV 烘焙；不宜直接让 AI 绘制一张复杂 atlas 后原样加载。**

### 16. 从模板 ArtMesh 导出遮罩和 UV

来源：[Live2D SDK 官方渲染示例](https://docs.live2d.com/cubism-sdk-manual/cubismsdk-compare/)、[CubismPartExtr](https://github.com/shitagaki-lab/CubismPartExtr)、[其 LICENSE](https://github.com/shitagaki-lab/CubismPartExtr/blob/master/LICENSE.md)。官方 API 页发布日期未找到；CubismPartExtr 推送 2026-05-04。

SDK 提供 drawable ID、纹理索引、顶点、UV、三角形索引、draw/render order、opacity、clipping 等数据访问。可通过：

1. 在模板默认参数状态遍历 drawable，读取 `GetDrawableTextureIndices`、`GetDrawableVertexUvs`、`GetDrawableVertexIndices` 等。
2. 将三角形光栅化到 atlas UV 坐标，得到纹理页上的 mesh 区域；与原纹理 alpha 相交可获得可见内容遮罩。
3. 另在模型画布上逐 drawable 渲染，记录全画布位置与局部 bbox；不要把 UV 空间和角色空间混用。
4. 用模板自带语义表将多个 ArtMesh 合为一个生成部件。Parts 名称不一定足以推导语义，需要画师命名约定。

CubismPartExtr 基于 CubismNativeSamples，可作逐部件导出参考。它的许可是 Live2D Open/Proprietary Software 及样例素材条款，不是 MIT；集成前核对发行许可。CPU/普通 GPU 渲染，未找到统一最低显存；未找到官方 ComfyUI 节点。

**结论：有官方数据接口，不需要反推 moc3 二进制；网格遮罩、alpha 遮罩与动作最大暴露区域应分别保存。**

### 17. Cubism Editor 自动化能力与接口

[面部动作自动生成官方手册](https://docs.live2d.com/zh-CHS/cubism-editor-manual/face-auto-edit/)，更新 2023-09-21。功能包括生成面部变形器、生成角度 X/Y 动作、四角形态补全，属于半自动功能，要求五官 ArtMesh 先正确分组，且官方明确**仅适用正面脸**。自动网格、物理预览等功能也不能替代输入素材和绑定结构设计。

代码/软件为 Live2D 专有授权；无公开神经权重，显存需求为编辑器图形工作负载，统一最小生成显存不适用；没有官方 ComfyUI 编辑器节点。

截至查询，**未找到 Cubism Editor 官方、通用、稳定的 headless CLI 或脚本 API，能从任意语义图层自动创建完整 cmo3/moc3**。SDK 参数控制 API 是运行时接口，不是编辑器建模 API。PSD2Live 的 CLI/MCP 是第三方能力，也不能写成官方 Cubism 支持。

结论：首发把 Editor 留在“画师建立并验收模板”的阶段，在线生产阶段只做替换纹理；后续才评估第三方自动绑定导出。

### 18. 官方示例模型能否作为商业模板

“官方示例完全不能商用”这一说法过于绝对。[Live2D 官方 FAQ，2019-07-23](https://help.live2d.com/en/other/other_16/)与[Free Material License](https://www.live2d.com/eula/live2d-free-material-license-agreement_en.html)区分：一般用户/年销售额低于 1000 万日元的小规模企业，某些官方原创角色可在条件内商用；联名角色、其他企业规模和逐角色条款不同。

代码许可不适用；模型是素材专用许可，无神经权重、无生图显存需求、ComfyUI 不适用。允许制作某种商业作品，**不自动授予收费模板服务、批量换皮、转授权和素材包销售权**。本轮未获得官方对 PetAnything 模式的具体授权。

结论：不能替你确认“所有官方示例一律不可商用”；但也**不把官方示例当作你的已授权商品模板**。画师委托合同需明确包含 PSD/cmo3/moc3、网格/绑定/UV 的使用和修改权、批量衍生、服务端自动处理、衍生产物给终端用户、资产再分发和必要的训练用途；这是项目所需授权范围建议，并非对所有作品的统一法律结论。

## E. Spine 自动生成

### 19. Spine 4.2 JSON：以匹配版本的解析源码为准

来源：[官方格式文档](https://esotericsoftware.com/spine-json-format)、[4.2 SkeletonJson.ts](https://github.com/EsotericSoftware/spine-runtimes/blob/4.2/spine-ts/spine-core/src/SkeletonJson.ts)、[官方 4.2 示例导出](https://github.com/EsotericSoftware/spine-runtimes/tree/4.2/examples)。文档页更新日期未找到；4.2 系列于 2024 年发布；本报告按 2026-11-05 可见的 4.2 分支核对。

官方网页部分示例仍含旧版字段，不能只读网页然后写“完全符合 4.2”。代码为 Spine Runtimes License，非 MIT/Apache；无神经权重。生成 JSON 可用 CPU，实际运行库接入遵守[Editor License，更新 2025-04-05](https://esotericsoftware.com/spine-editor-license)：有效 Editor 授权时集成产品等条件须满足，不能因为模型由程序生成就忽略运行库许可。

| 结构 | 核心字段 | 编写要求 |
|---|---|---|
| `skeleton` | `spine`、`hash`、`x/y/width/height`、`images`、`audio`、`fps` | `spine` 与实际 runtime 匹配，不靠改字符串转换版本 |
| `bones[]` | `name`、`parent`、`length`、`x/y`、`rotation`、`scaleX/Y`、`shearX/Y`、`inherit`、`skin` 等 | 父骨在前，局部坐标相对父骨；角度用度 |
| `slots[]` | `name`、`bone`、`color`、`dark`、`attachment`、`blend` | slot 列表形成 setup 绘制顺序；slot 绑定 bone |
| `skins[]` | `name`、`attachments`，可含骨/约束集合 | `attachments[slotName][attachmentName]` 定义附件 |
| region | `type: region`（可省）、`path`、`x/y`、`rotation`、`scaleX/Y`、`width/height`、`color` | 图片区域名需与 `.atlas` 匹配；按 slot 骨的局部空间放置 |
| mesh | `type: mesh`、`uvs`、`triangles`、`vertices`、`hull`、`edges`、`width/height` 等 | UV 一对/顶点；三角形索引三元组；内部细分决定变形质量 |

网格和动画细节按 4.2 解析器实现：

- 无权重网格的 `vertices` 是 `[x0,y0,x1,y1,...]`。带权重时，每个逻辑顶点按 `[影响骨数, 骨索引, 该骨局部x, 该骨局部y, 权重, ...]` 编码；不是简单额外挂一个 `weights` 数组。权重归一化由生成器保证。
- `animations[action].bones[bone].rotate` 的单值关键帧在 4.2 使用 **`value`**；translate/scale 等有 `x/y`。不要照旧教程写 `angle`。
- `time` 单位秒。曲线缺省线性，`"stepped"` 为阶跃；4.2 Bezier 控制点数组按实际时间与数值解释，多通道可连续放多组四元控制点，不能一概当成旧版 0–1 归一化曲线。
- 4.2 的附件变形路径在 `animations[action].attachments[skin][slot][attachment].deform`，其关键帧含 `time`、`offset`、`vertices`、`curve`；不要原样使用旧的顶层 `deform` 结构。
- 还可能有 slot 附件/颜色、IK、transform、path、physics、drawOrder、events 等时间线。首版可明确只支持一个受控子集。

ComfyUI 未找到官方“任意图直接生成合规 Spine 4.2”的核心节点，需要 Python 导出节点/外部服务。**结论：用自己的 IR 写确定性 serializer，再用固定版本 loader 做加载和渲染验证，比让 LLM 自由手写整份 JSON 稳定。**

### 20. 可商用自动绑骨 / Spine 导出候选

| 项目、日期与来源 | 代码 / 权重 | 显存 / 节点 | 结论 |
|---|---|---|---|
| [PSD2Live](https://github.com/tsunehimatoi/psd2live)，2026-11-02 | GPL-3.0 应用，部分 MIT 模块；不依赖统一权重 | CPU/图形环境；未找到官方 ComfyUI 节点 | README 标 **实验性 Spine 4.2 导出**，不能当已验证产品级兼容 |
| [Rev2D](https://github.com/RevStudio/Rev2D)，2026-10-06 | MIT；外部 AI/素材另计 | headless CLI/MCP；无统一最低显存；未找到官方节点 | 能程序编写 rig 并导入/导出 Spine，适合作为 IR/验收工具参考 |
| [Animated Drawings](https://github.com/facebookresearch/AnimatedDrawings)，2025-09-03 最后推送 | MIT，检测/姿态权重 MIT | CPU 可用，OpenGL 渲染；官方 ComfyUI 节点未找到 | 自动检测、骨架与形变方法可借鉴，需另写 Spine serializer |
| [spine-animation-ai](https://github.com/GenielabsOpenSource/spine-animation-ai)，查询日核对，具体发布日未找到 | PolyForm Noncommercial 1.0.0 | 与本产品不适用 | **排除商业代码复用** |

未找到一个有充分证据证明“任意二次元单图 → 稳定自动拆层+完备网格权重+生产级 Spine 4.2”且能免授权直接商用的成熟一站式方案。

### 21. 动漫关键点 / 姿态识别与 Animated Drawings

| 模型/项目、日期与链接 | 代码 / 权重许可 | 商用与显存 | ComfyUI、效果结论 |
|---|---|---|---|
| [bizarre-pose-estimator](https://github.com/ShuhongChen/bizarre-pose-estimator)，WACV 2022，仓库更新 2025-02-03 | AGPL-3.0；发布包/转换权重按相应许可核对 | AGPL 允许商用，网络服务须履行适用开源义务；最小显存未找到 | [AnimePose 包装](https://github.com/dalai2/ComfyUI-AnimePose)，更新 2026-08-09，同 AGPL；针对插画训练，比纯照片检测器更贴题 |
| [DWPose](https://github.com/IDEA-Research/DWPose)，2023 研究，当前发布日未逐项核实 | 仓库 Apache-2.0；检测/姿态权重按各来源 | 可以在相应许可下商用，CPU ONNX 可用；统一最低显存未找到 | 有成熟预处理节点；真人分布对大头、非人形和遮挡立绘可能失败 |
| [Meta Animated Drawings](https://github.com/facebookresearch/AnimatedDrawings)，仓库更新 2025-09-03 | README 明确代码、检测/姿态权重、Amateur Drawings 为 MIT；ChildlikeSHAPES 为 CC-BY-4.0；外部 BVH 动作另计 | 项目所列代码/模型可商用；CPU/系统内存可跑，统一最小显存未找到 | 未找到官方节点；面向儿童人形绘画的检测、分割、关节与运动迁移 |

Animated Drawings 能让分开的四肢绘画动起来，**不等于适应所有精细二次元、长裙、多尾和宠物四足骨架**。关键点置信度不足要允许编辑，不能把幻觉关节直接变成最终骨骼。真正的猫狗模板建议采用独立骨架标注，勿强套人形 17/18 点。

### 22. 三角剖分与蒙皮权重

以下均无神经权重、无 GPU 显存硬要求；ComfyUI 可自行封装 Python/C++ 节点。页面未找到统一发布日期，按 2026-11-05 核对许可。

| 算法/库与链接 | 代码许可 | 商用与用法 | 结论 |
|---|---|---|---|
| [mapbox earcut](https://github.com/mapbox/earcut) | ISC | 可商用；轮廓含孔多边形三角剖分 | 适合轮廓封口，但只做边界剖分不足以产生柔软关节的内部网格 |
| [libigl](https://github.com/libigl/libigl)，含 BBW | core MPL-2.0；外部模块另计 | 可商用，修改 MPL 覆盖文件按条件提供源码；有 harmonic/BBW/ARAP 等 | 适合固定骨架控制点后求平滑权重；选用依赖需单独核对 |
| [SciPy spatial](https://docs.scipy.org/doc/scipy/reference/spatial.html) | BSD-3-Clause，Qhull 另有许可 | 可商用；Delaunay + 多边形内外筛选 | 普通 Delaunay 不保证保留凹边界和孔，需要约束/裁切处理 |
| [Triangle](https://www.cs.cmu.edu/~quake/triangle.html) | 专用许可证 | 官网明确商业使用需联系作者 | **不要因为 Python 包可 pip 安装就默认可无条件商用** |

工程方案：alpha 边界 → 简化/保孔 → 在关节和高曲率区域补内部点 → 三角化 → 去退化三角 → 骨架局部坐标 → 先距离权重并归一化，再比较 BBW → 限制每顶点影响骨数 → 用极端姿势检测翻面、裂缝和穿插。距离权重只是廉价基线；BBW 也不会自动理解衣物和人体应如何分开。

### 23. DragonBones 与 Spine 互转

[DragonBones/Tools](https://github.com/DragonBones/Tools) 最新推送 2022-06-09，代码 MIT、无模型权重，可商用、CPU/Node.js，未找到官方 ComfyUI 节点。CLI 提供 `2db -t spine`（Spine → DragonBones）和 `db2 -t spine`（DragonBones → Spine）。[DragonBonesJS](https://github.com/DragonBones/DragonBonesJS) 为 MIT 运行库。

**未找到工具对 Spine 4.2 全特性无损互转的官方保证**。老转换器对新版 physics、约束、权重、曲线、clipping 等可能丢失或解释不一致。结论：用于受控旧格式子集或参考实现；产品应直接从 IR 分别导出，避免经多次互转累积损失。

## F. 帧序列与动作

### 24. Wan2.2 首尾帧与无缝循环

来源：[Wan2.2 官方仓库](https://github.com/Wan-Video/Wan2.2)，首发 2025-07-28；[ComfyUI 官方 Wan2.2 工作流，含 14B FLF2V](https://docs.comfy.org/tutorials/video/wan/wan2_2)；[5B 首尾帧社区节点](https://github.com/stduhpf/ComfyUI--Wan22FirstLastFrameToVideoLatent)。后两者页面精确发布日未找到，查询日核对。

代码/权重 Apache-2.0，可商用；ComfyUI core GPL-3.0，5B 社区扩展也按 GPL-3.0。官方 TI2V-5B 脚本使用 CPU offload、`--t5_cpu`、dtype 转换时可在 24GB（如 4090）运行。A14B 原版官方单卡例子要求至少 80GB；24GB 上需量化/逐专家卸载/降分辨率，不能拿 5B 的显存说明套给 A14B。

官方仓库没有必要另找一个名为“Wan2.2-FLF2V”的独立 checkpoint：ComfyUI 官方 14B 首尾帧工作流沿用 I2V 高/低噪专家权重，使用 `WanFirstLastFrameToVideo`。5B 可以用上述扩展的 Wan2.2 VAE latent 编码。**本轮只确认工作流存在，未复现效果。**

循环工作流建议：相同规范化角色图同时接首帧和尾帧 → 固定相机、纯色背景、单个完整动作 → 先低分辨率/短时长出样 → 解码抽帧 → 对齐角色根节点和尺寸 → 检测末帧到首帧的形状/光流差异 → 必要时裁剪或局部过渡 → 删除重复端点 → 分割和打包。

**首帧=尾帧只约束位置/外观端点，不保证运动速度也连续。** 可能产生静止、突然加速或结尾停顿；呼吸、摇尾等小幅周期动作更容易验收。左右跑步等动作若已能由骨架渲染，应优先从骨架直接导出循环。

### 25. 国产视频 API：价格、首尾帧、一致性与透明背景

统一核对日期 2026-11-05。价格为官方按量牌价或明确标出的换算，不使用个人订阅积分价混充 API 价格。国内人民币与海外美元分别保留，不自行套当日汇率。

**下表的商业 API 服务实现与部署显存未公开，调用客户端不需要 GPU。** Wan3、Kling、Seedance、Vidu 所列旗舰未找到相应官方公开权重；MiniMax H3 是例外，另有公开代码和权重，见表后说明。商用应用接入按各服务合同；不意味着你拥有模型或第三方素材权利。表中“有 ComfyUI”指核心/伙伴 API 节点存在，平台最新型号是否全覆盖见备注；伙伴节点消费与厂商直连价格不同。

| 厂商/模型、版本日期 | 官方单价/秒 | 首尾帧 | 参考图一致性能力 | 原生透明视频 | ComfyUI / 一句话结论 |
|---|---|---|---|---|---|
| [Wan 3.0 / prime](https://help.aliyun.com/zh/model-studio/wan3-video-generation-guide)，文档 2026-09 起，精确首发日未找到 | [北京原价](https://help.aliyun.com/zh/model-studio/model-pricing)：标准 480p ¥0.30、720p ¥0.60、1080p ¥1.20；prime ¥0.45/0.90/1.80；页面标准档限时七折另计 | 支持 | 最多 10 参考图；2–30 秒，30fps，MP4；参考模式与严格首尾帧模式输入互斥 | 未找到 alpha 输出说明 | [core nodes_wan.py](https://github.com/Comfy-Org/ComfyUI/blob/master/comfy_api_nodes/nodes_wan.py) 有 3.0；很适合直接接中国官方服务 |
| [Kling 4.0 / Flash，另列 3.0](https://klingai.com/document-api/guides/capability-map/video.md)，确切发布日期未找到，官方当前文档已列 4.0 | [官方价格](https://klingai.com/document-api/pricing/base/video.md)：4.0 无输入视频 720p ¥1.00、1080p ¥1.50；4.0 Flash 720p ¥0.60；3.0 无声 ¥0.60/0.80，有声 ¥0.90/1.20 | 支持；4.0 还列中间帧 | Omni 支持主体、多图/视频参考；关键帧与参考任务应分别按文档组装 | 未找到 alpha 输出说明 | [core Kling](https://github.com/Comfy-Org/ComfyUI/blob/master/comfy_api_nodes/nodes_kling.py) 已有 3.0 等；4.0 新字段可直连封装；动作参考丰富但需计入视频输入费 |
| [Seedance 2.5 / 2.0](https://docs.volcengine.com/docs/ark/seedance-2-5?lang=zh)，快照 2.5 `260628`、2.0 `260128` | [方舟价格](https://docs.volcengine.com/docs/ark/model-pricing?lang=zh)：2.5 无视频输入，480p/720p ¥70/百万 token、1080p ¥77/百万；官方 16:9 5 秒示例约 ¥0.67/1.51/3.74 每秒。2.0 对应 ¥46/51 每百万，720p 同几何估算约 ¥0.994/秒 | 支持；2.5 `ratio=adaptive` | 2.5 全模态参考图最多 30；2.0 最多 9。角色、多视图、动作视频可参考，但需遵守任务组合规则 | 未找到 alpha 输出说明 | [core ByteDance](https://github.com/Comfy-Org/ComfyUI/blob/master/comfy_api_nodes/nodes_bytedance.py) 已有 2.5 首尾帧/参考/Draft；高质量自由动作候选，精确价格由 token 决定 |
| [Vidu Q3 / Q4 Preview](https://platform.vidu.cn/docs/model-map)，精确发布日未找到 | [官方价格](https://platform.vidu.cn/pricing)：Q3 Turbo 图生/首尾帧 720p 12 积分/秒=¥0.375；1080p 13=¥0.40625；Q3 参考 720p 12=¥0.375；Q4 公开精确价本轮未找到 | Q3 Pro/Turbo 支持；Q4 Preview 该项未列支持 | 主体库与多图参考；模型不同支持范围不同 | 未找到 alpha 输出说明 | [core Vidu](https://github.com/Comfy-Org/ComfyUI/blob/master/comfy_api_nodes/nodes_vidu.py) 存在；国产动漫/桌宠动作值得优先样测 |
| [海螺 Hailuo 2.3 / MiniMax H3 系列](https://platform.minimax.io/docs/pricing/overview.md)，2.3 为 2025-10 系列；当前价格文档含 H3 | H3 768p $0.08、2K $0.13；H3 Highspeed 480p $0.04、768p $0.06；Lite 480p $0.025、768p $0.04；Hailuo 2.3 旧版按条价见下段 | H3 官方表支持；Hailuo 02 有首尾帧接口，不能推定 2.3 每档都支持 | H3 图像/视频/音频参考；前 5 输入图免费，之后按型号收费 | 未找到 alpha 输出说明 | [core MiniMax](https://github.com/Comfy-Org/ComfyUI/blob/master/comfy_api_nodes/nodes_minimax.py) 存在；按所选 endpoint 区分 Hailuo 与 H3 |

MiniMax 同一[官方定价文档](https://platform.minimax.io/docs/pricing/overview.md)还列 Legacy 价格：Hailuo 2.3 Fast 768p 6s 为$0.19/条（约$0.0317/秒）、10s $0.32（$0.032/秒），1080p 6s $0.33（$0.055/秒）；Hailuo 2.3 768p 6s $0.28（约$0.0467/秒）、10s $0.56（$0.056/秒），1080p 6s $0.49（约$0.0817/秒）。**这些是按条价除时长的等效单秒价，不代表可以任意秒数购买。**

另已确认 [MiniMax-H3 官方仓库](https://github.com/MiniMax-AI/MiniMax-H3)和[官方公开权重](https://huggingface.co/MiniMaxAI/MiniMax-H3)，不是只有 API。[H3 许可](https://huggingface.co/MiniMaxAI/MiniMax-H3/blob/main/LICENSE)日期2026-08-02，发布新闻2026-07-31；主项目引向同一 Community License，未找到覆盖整个项目的独立 Apache/MIT 授权。可在授权地域内有条件商用，排除美国、EU、UK、韩国；商业年营收超过$2000万须事先书面许可，还有限制用输出改进其他模型等条件。官方说明本地768p与API额外的Context-IR/2K再生成阶段不同。统一24GB最低配置未找到，ComfyUI有官方支持；不纳入首发24GB自由商用白名单。

Seedance token 公式：`(输入视频秒数 + 输出视频秒数) × 输出宽 × 输出高 × fps / 1024`，再乘百万 token 单价；有输入视频时还有最低 token 限制。它不是所有视频每秒一个固定价格。Kling 4.0 有输入视频时也有特殊总时长规则；无输入视频与有视频参考的价格不能直接混比。

以上五家的普通 MP4 输出，不因上传 PNG/绿幕提示词就自动获得 alpha。推荐固定纯背景后抠图；若要真正 RGBA，优先从骨架离屏渲染，或使用已提供 alpha 的图像 API 逐关键帧生产。**未找到原生透明视频保证，就不在产品中承诺。**

社区 [T8mars/ComfyUI_Seedance](https://github.com/T8mars/ComfyUI_Seedance)也包装 Seedream、Kling、Vidu、MiniMax；但实际默认连接第三方 `api.seedance.nz`，不是方舟官方域名，独立许可证本轮未找到。不因仓库写“Official Version”就将它当成中国厂商官方 API SDK；本项目优先 core Partner Nodes 或自己直连厂商。

### 26. 视频转精灵图：工具链与许可

日期均为 2026-11-05 核对；没有明确发行版本的工具不编造更新时间。

| 环节、来源 | 代码许可 | 权重许可 | 商用 / 显存 / ComfyUI | 结论 |
|---|---|---|---|---|
| [FFmpeg 抽帧、去重、色板](https://ffmpeg.org/ffmpeg-filters.html) | 默认 LGPL-2.1+；启用 GPL 组件会变 GPL；nonfree 构建不能随意再分发 | 无 | 可按构建许可商用；CPU；常见视频节点封装 | `fps`、`mpdecimate`、`palettegen/paletteuse` 等适合前后处理 |
| [rembg](https://github.com/danielgatis/rembg) | MIT | 每个下载模型独立许可，不能用 rembg MIT 覆盖 | 工具可商用；CPU/GPU ONNX；社区节点 | 先选清楚 checkpoint，模型自动下载也要入依赖清单 |
| [BiRefNet](https://github.com/ZhengPeng7/BiRefNet) | MIT | 模型卡 MIT；[2026-06-06 作者承认训练集许可问题](https://github.com/ZhengPeng7/BiRefNet/issues/306) | 官方 FP16 1024 示例约 3.45GB；社区节点；具体商业权重需澄清 | 对发丝好，但不把旧通用权重无条件加入商业白名单 |
| [RIFE](https://github.com/hzwer/ECCV2022-RIFE) | MIT | 独立发布权重许可未找到明确统一声明 | 代码可商用；显存随尺寸变化、最小值未找到；有社区插帧节点 | 适合少量中间过渡，不保证补回运动中丢失的结构 |
| [Pillow](https://github.com/python-pillow/Pillow) | MIT-CMU/HPND 体系，保留 LICENSE | 无 | 可商用；CPU；可自封装 | 对齐、最近邻缩放、拼图、alpha 处理和基本调色板足够 |
| [pngquant / libimagequant](https://pngquant.org/) | GPL 或商业双许可，具体组件版本核对 | 无 | 可商用，分发/链接按许可；CPU；命令行包装 | 色板压缩有用，不把 GPL 库静态打进闭源分发包后忽略义务 |

推荐次序：抽帧 → 角色 root/画布对齐 → 稳定前景遮罩（时序传播+关键帧检查）→ alpha 边缘清理 → 剔除质量失败帧 → 采样到目标动作时序 → 必要时补帧 → 全动作共享色板 → 精灵图与 MCU 编码。逐帧独立抠图会产生边缘闪烁，逐帧独立色板会闪色。

去重必须保留累计时长：丢弃重复图像不等于丢掉该帧持续时间。Codex 标准动画由应用定义时序，MCU 可使用自己的 `duration_ms`；两种导出不要共享一个假定固定 fps 的清单。

### 27. 像素风和 MCU 小屏

生成仍选 Z-Image/Qwen 或国产商业图像 API，许可/显存见前表。**没有找到一款可以凭许可和模型卡就保证所有 MCU 宠物像素风效果的专用国产权重。** Pixel LoRA 必须逐个检查来源和许可，不能只继承底模的 Apache 标签。

建议用 512–1024 母版确定身份和轮廓，再在 64/96/128/192 等目标栅格进行减色与轮廓修整，预览后最近邻整数倍放大。最终目标若是 192×208，就以这个实际画布验收，不把“4K 原图更清晰”当 MCU 端效果保证。每个动作共享锚点、透明边缘规则和色板，减少细碎纹理。

[Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN)为 BSD-3-Clause 代码的国产图像修复项目，有动漫模型/ComfyUI 放大路径；具体权重独立商用声明本轮未逐一确认，不纳入默认生成依赖。Real-CUGAN 也可参考，代码与权重应另核。**真正像素风通常先用确定性缩放和色板处理，超分不是必要步骤。**

预算例子（不是压缩实测）：192×208 一帧 RGB565 为 79,872 字节，A8 为 39,936 字节，二者共 119,808 字节；73 帧未压缩共 **8,745,984 字节，约 8.34MiB**。仅 RGB565 也需 5,830,656 字节。必须以实际编码计算压缩大小、峰值解码缓冲和 SPI 传输量；不能用 PNG 文件很小推断运行内存很小。

### 28. Codex pets 格式与当前 PetAnything 的对应

官方公开文档能确认[安装深链和 `spriteVersionNumber` 1/2](https://learn.chatgpt.com/docs/reference/commands#pets)。页面更新时间未找到，2026-11-05 核对。详细网格/时序同时读取了本机安装的 [codex-pet-contract.md](/Users/howtion/.codex/skills/hatch-pet/references/codex-pet-contract.md) 和 [animation-rows.md](/Users/howtion/.codex/skills/hatch-pet/references/animation-rows.md)。本地副本修改/发行日期未核实；它是当前环境的兼容依据，不冒称一份具有固定版本号的全球公开标准。

代码/美术许可：格式本身不赋予任何内置或社区宠物美术再分发权。两份本地说明的独立公共转载许可未核实；下表为格式事实整理。生成可用国产模型，打包 CPU 即可，无专用 ComfyUI 官方导出节点，本项目可加确定性导出器。

| 格式 | 图集 | 单格 | 行 | Manifest |
|---|---|---|---|---|
| V1 兼容 | 1536×1872，PNG/WebP 透明 | 192×208 | 8 列×9 行 | 未指定版本时默认为 1 |
| 当前本机 V2 约定 | **1536×2288**，PNG/WebP 透明 | **192×208** | **8 列×11 行** | 必须 `spriteVersionNumber: 2` |

V2 前九行动作与时序如下，最后两行是方向姿势，不是额外的固定 fps 动画：

| 行 | 状态 | 帧数 | 逐帧持续时间 |
|---|---|---|---|
| 0 | idle | 6 | 280,110,110,140,140,320ms |
| 1 | running-right | 8 | 前 7 帧各120ms，末帧220ms |
| 2 | running-left | 8 | 同上 |
| 3 | waving | 4 | 前3帧各140ms，末帧280ms |
| 4 | jumping | 5 | 前4帧各140ms，末帧280ms |
| 5 | failed | 8 | 前7帧各140ms，末帧240ms |
| 6 | waiting | 6 | 前5帧各150ms，末帧260ms |
| 7 | running（工作中） | 6 | 前5帧各120ms，末帧220ms |
| 8 | review | 6 | 前5帧各150ms，末帧280ms |
| 9 | look A | 8 | 从朝上 0° 起顺时针至157.5°，间隔22.5° |
| 10 | look B | 8 | 180° 至337.5°，间隔22.5° |

合计 **57 个动作帧 + 16 个方向姿势 =73 个有效格**，图集共有 88 格，其余格透明。它没有一个通用于全部动作的单一 fps。0° 是朝上，正面中立是无方向死区回退 idle，不是第一个 look 格。

目录示例：

```text
~/.codex/pets/my-pet/
├── pet.json
└── spritesheet.webp
```

```json
{
  "id": "my-pet",
  "displayName": "My Pet",
  "description": "A small companion.",
  "spriteVersionNumber": 2,
  "spritesheetPath": "spritesheet.webp"
}
```

社区分享：[codexpets.org](https://codexpets.org/)、[codexpets.directory](https://codexpets.directory/)、[Codex Pets gallery](https://pets.ydb-qdrant.tech/about)。这些不是 OpenAI 官方素材授权库，下载包需看逐资产权利；分享站支持的 V1/V2 和安装方式也可能不同。

**与你现有代码的关系：** `core/picture/pet_model.c` 已有 11 行、73 帧和独立的动作映射，且 idle/部分动作被用户调过速度；不要用上表覆盖它。应从相同图像资产导出 Codex 的标准时序与 PetAnything 的现有 MCU 时序两个 profile。

## G. 竞品与商业化参考

### 29. 一键 Live2D / VTuber 产品与服务

价格按 2026-11-05 可公开读取页面，未购买、未注册或验证服务实物输出。对所有闭源服务：代码/模型权重未公开，客户端显存不适用，ComfyUI 官方接入未找到；付费使用不等于购买其模板或源码权利。

| 产品/链接 | 发布/更新时间 | 公开价格 | 页面能支持的结论 | 效果/缺口 |
|---|---|---|---|---|
| [Gamentic](https://gamentic.net/site/pricing) | 精确上线/更新日未找到，页面为 2026 产品 | Pro $29.90/月、Ultra $100/月含 Live2D 项，生成另消耗积分 | 页面把 Live2D rigs 列入 AI 生成消费项目 | 未找到足以核实“任意单图一键导出可商用 moc3/cmo3”的完整技术与权利说明；属于待试用候选 |
| [AnimArts Live2D 委托](https://animarts.studio/pricing/live2d) | 更新日未找到，查询日核对 | 页面基础 rig 从 $150、半身 $400、全身 $885 起 | 有美术/绑定服务报价与功能清单 | **人工委托服务**，不能当作一键生成算法或本产品 API 成本 |
| [Maoxy 委托及授权说明](https://maoxy.carrd.co/) | 页面“2026 价目表” | 部分价位数字遮罩，准确金额未找到 | 明确模板量贩、资源包、多终端分发需额外授权 | 可作为画师合同范围参考；明确不接 AI PSD，不能当本项目实际供应商承诺 |
| [PSD2Live](https://github.com/tsunehimatoi/psd2live) | 2026-11-02 | 开源代码，未找到固定商业服务价格 | 已分层 PSD 的自动绑定/导出 | 第三方工具，有生产格式声明但未替你做兼容性实测 |

**结论：确有自动生成/自动绑定相关产品，但本轮未核实到一项能明确覆盖“任意输入、完整 Live2D 工程、稳定效果、模板批量商用授权、公开按次报价”的成熟通用一键服务。** 不能把任何“照片动起来/VTuber头像”营销自动归到这个能力。

### 30. AI 桌宠产品及其生成流程

| 产品/日期/来源 | 价格 | 生成/使用流程 | 代码/权重/商用与资源 | 一句话结论 |
|---|---|---|---|---|
| [PetDex Studio](https://www.petdex.cc/ai-desktop-pet.html)、[价格页](https://www.petdex.cc/petdex-pricing.html)；发布日期未找到，查询日核对 | ¥9.9 基础、¥29.9 高级，定制另询 | 上传照片 → 多候选母版 → 选主形象 → 生成动作 → `.petpack`/宠物码 → Win/mac 客户端 | 未找到公开代码/权重/使用的模型；终端许可不等于资产转售许可；客户端生图显存不适用；节点未找到 | 和你的帧序列消费流程最接近，不能由其零售价倒推真实 API 成本 |
| [PicPets](https://zhuochong.net/)；精确上线日未找到 | 页面基础 ¥9.9（11动作）、高级 ¥29.9（22动作） | 先预览母版、付费再精调候选与动作，透明边缘和一致性检查后打包 | 闭源；底模/权重许可未找到；客户端不承担生成显存；节点未找到 | PetDex/PicPets 文案和流程有相似处，品牌关系未核实，不强行算两个独立供应商 |
| [DeskSprite](https://desksprite.com/)、[价格](https://desksprite.com/pricing/)；精确更新日未找到 | App/部分宠物免费；$19.99/年或$39.99终身，含1次自定义 | 上传1–3照片 → 全动作片段 → 自动抠图/打包 → 桌面 | 闭源，底模/权重未公开，素材转售未找到授权；客户端无需生成显存；节点未找到 | 适合参考首次生成、预览、重试和安装体验 |
| [AI Desktop Pet，42kami，Steam](https://store.steampowered.com/app/4227700/?l=schinese)，发行2026-04-28 | 页面显示 $12.99，地区价不同 | 导入形象/工坊资源 + 本地或云 LLM/TTS、互动 | 闭源/EULA；所用聊天模型自有许可；显示页提4GB可跑2B聊天模型，这不是生图显存；节点未找到 | 是运行与陪伴产品，未找到它提供单图自动生成完整皮套的证据 |
| [VPet](https://github.com/LorisYounger/VPet)，具体当前发布日期未找到 | Steam免费 | 导入/制作动画MOD → 工坊 → 桌面行为，AI聊天通过插件等 | 代码Apache-2.0，动画有单独版权条款；无统一生图权重；普通桌面环境；节点未找到 | 成熟交互/社区参考，不能把默认美术当Apache素材 |

竞品页面展示的“约5分钟”“自动一致性检查”是其公开描述，不是本轮独立测评；本报告没有验证它们是否只用国产模型。

### 31. ComfyUI GPL-3.0、自定义节点和云服务收费

来源：[ComfyUI core LICENSE](https://github.com/Comfy-Org/ComfyUI/blob/master/LICENSE)、[GNU FAQ](https://www.gnu.org/licenses/gpl-faq.en.html)、[GPLv3 原文](https://www.gnu.org/licenses/gpl-3.0.html)。GPLv3 发布 2007-06-29；仓库许可按查询日核对。无神经权重、无固定显存门槛；商用允许。

| 交付方式 | 实际影响 |
|---|---|
| 自己的服务器运行 ComfyUI，向用户收费并只返回资产 | GPLv3 本身没有 AGPL 的网络源码提供条款；可收费，通常不因单纯网络使用就必须公开服务器修改 |
| 给客户分发 ComfyUI、修改版、Docker 镜像或桌面整合包 | 要向对应接收者提供符合 GPL 的相应源码、许可和修改说明；“免费附赠”也可能是分发 |
| 分发与 core 紧密调用/共享数据结构的自定义节点 | 可能构成组合程序；不能仅因文件是自己写的就断言可闭源分发。MIT/Apache 节点需满足与 GPL 组合的要求 |
| 自有业务服务与 ComfyUI 通过独立任务 API 通信 | 可明确职责和许可边界，但 HTTP/进程隔离不是对所有派生关系的自动免责结论 |
| 使用 AGPL 插件/服务 | 额外审查网络交互用户获得对应源码的义务，不能套用上一行 GPL 的结论 |

公开商业实践：[Comfy Cloud](https://comfy.org/pricing/)提供收费服务与商业使用；[NVIDIA GenAI Creator Toolkit 的第三方声明](https://github.com/NVIDIA/NVIDIA-GenAI-Creator-Toolkit/blob/main/THIRD-PARTY.txt)逐项列 ComfyUI 节点等许可。可以参考“收费服务 + 保留开源组件许可/来源”的形式；**未找到它们私有法务方案的公开细节，不猜测具体豁免协议。**

还需特别区分：[Comfy Desktop 当前仓库](https://github.com/Comfy-Org/Comfy-Desktop)写 **AGPL-3.0-or-later / 商业双许可**，不能把 core 的 GPL-3.0 结论套到整个桌面壳。不同仓库同品牌不等于同一许可。

给 PetAnything Studio 的建议：业务 API/账号/计费与生成 worker 分开；固定 ComfyUI core 和节点版本；自己写的接入节点采用 GPL 兼容许可；给客户分发本地生成包时同时交付相应源码与声明。这个组织方式便于履行已知条款，不把“云服务收费”误写成被 GPL 禁止。

## 推荐的三条流水线

### 共同中间格式：语义稳定，导出可分化

建议 IR 包含：角色身份及母版、模板 ID/版本、画布坐标约定、语义层 ID、PNG/RGBA、可见遮罩与补全遮罩、bbox/z-order、锚点、规范骨架、网格三角形、UV、归一化权重、动作参数、逐帧时长、资源预算，以及每个素材/模型的来源和许可记录。Live2D 的 deformer/参数与 Spine 的 constraints 等放入各自扩展，不强行伪装成同一个绑定模型。

这是**建议格式，当前仓库未实现**。一份角色资产可以有多个 export profile，至少区分 `live2d-template`、`spine-4.2-desktop`、`spine-2.1-current-mcu`、`codex-v2`、现有 EAF 和 BOX3 picture 包。

| 流水线 | 单张24GB本地组合 | 纯API（不自部署AI GPU）组合 | 关键验收 |
|---|---|---|---|
| **Live2D 模板换皮** | Z-Image + 对应 Fun ControlNet 做母版/轮廓；Edit-2511做一致编辑/补全；Layered做粗拆；自有已绑定模板 + Python配准和UV烘焙 | Seedream5 Pro生成母版，Flash候选/拆层；Qwen2.1 Pro/Turbo API做透明部件、表情和局部修改；Python对齐和atlas烘焙 | 默认姿势重建、极限注视/张嘴/转头不露洞、左右配饰正确、纹理页顺序和峰值内存 |
| **Spine 自动生成** | 共用母版/语义层；可选Animated Drawings/MMPose辅助关键点；人工可调锚点 + earcut/内部细分 + 距离权重/BBW + 确定性动作模板和JSON导出 | 同一图像API生成部件；关键点由可编辑几何模板或合适视觉API辅助，最终坐标经校验；网格/权重/动作在CPU生成 | 指定runtime加载、骨局部空间、归一化权重、atlas一致、关节翻面、遮挡与动作可读性；4.2与2.1分开 |
| **帧序列 / 精灵图** | 默认从上述Live2D/Spine模型离屏渲染；自由动作另用Wan2.2-5B，或量化A14B首尾帧 | 默认仍从骨架CPU/普通图形环境渲染；自由动作优先样测ViduQ3、Wan3.0，可灵动作控制；高要求再试Seedance2.5/MiniMax H3 | 9状态+16注视、角色根点稳定、alpha边缘、循环速度连续、动作时序、压缩体积和目标屏幕画质 |

纯 API 指“不在你的服务器运行 AI 权重”，不是“几何、图片拼接和骨架渲染也必须外包 API”。普通 CPU/图形渲染仍是必要的产品后处理。

**建议顺序：先做“有限模板、三格式导出、共享身份”的稳定模式；再加自由视频动作。** 生成一个可变形 Spine 模型之后直接渲染出 Codex/MCU 帧图，能显著降低成本和漂移。若承诺任意四足/多足/人形都一键完美生成，则模板、姿态、拆层与动作预算都需要扩大，本轮资料不能证明该承诺已可交付。

## 国产 API 可以进一步衍生的功能

结合你后续提出的 API 方向，以下按“已开放能力”和“产品衍生方案”分别标注，均未在本轮调用测试：

| 衍生功能 | 可确认的API基础 | PetAnything可实现的工作流 | 不能直接承诺 |
|---|---|---|---|
| 角色母版与设定卡 | Qwen多图编辑、Seedream多参考 | 先锁主形象，再生成正侧背/表情，程序排版 | 所有背面设定都能从单图正确恢复 |
| 语义拆层到IR | Seedream `layer_decomposition` 返回 name/description、`z_index`、`bounding_box`；Qwen2.1 API支持RGBA | 将返回层映射到模板语义ID；缺失层按部件单独生成；坐标还原后输出PSD/IR | 一次通用拆层就具备Live2D级五官拓扑 |
| 按模板部件换皮 | Seedream框选/坐标编辑、Qwen带参考透明图编辑 | 部件目标轮廓/母版/色板作为输入，局部生成后严格裁切和配准 | 纯提示词能够逐像素对齐UV |
| 少层变精细层 | Seedream最多16图层、Layered可递归拆分 | 先头/身体/尾巴，再对头区域分眼睛/嘴；构建语义树 | 把最大16层误认为绑定所需层数固定为16 |
| 表情差分与换装 | 一致性图像编辑 | 从母版生成差分，再回贴原锚点；身体/服装模板分开 | 连续多次编辑完全没有身份漂移 |
| 关键动作补间 | 首尾帧视频API、动作/主体参考 | 相同角色首尾帧、固定镜头与单动作，抽帧后质量过滤 | 首尾同图天然就是无缝循环 |
| 低成本MCU版 | 图像API生产高质量源素材 | 统一色板、目标尺寸重采样、RGB565/A8或当前编码、动作数量预算 | 只减小文件尺寸就能解决板上卡顿 |

Seedream坐标信息尤其值得保留：输出可能是局部尺寸图层，应按返回边界框还原到共同画布，再计算UV；不要把每张局部PNG都居中。`bounding_box.normalized` 的数值刻度必须按厂商文档解释，不默认都是0–1浮点。

自定义节点建议只负责请求/结果适配，统一返回 `images + masks + bbox + z_index + semantic_candidates + model_id + usage`；API密钥放服务端配置，提示词、模型版本、重试与实际费用进入任务记录。这里描述待开发架构，不表示当前已存在这些节点或服务。

## 生成一只宠物的成本

### 计算口径

单位为人民币，另标美元者除外；采用查询日官方按量价。假设已经有一套**自有、已授权、已绑定并验收的模板**，产出一只简单角色，同时导出三格式。模板画师费、Editor/SDK许可、开发人工、人工修图、税费、存储/带宽、服务运维、失败审核和付款通道成本不含在边际推理成本中。

不是每只宠物都重新训练LoRA。所有用量是为了可复算而设的工程假设，**不是实际跑出的一次账单，也不是成功率承诺**。预算随模板数量、分层细度、画风、重试和动作数量变化。

### 纯 API：共用素材，骨架渲染帧图

以北京区域图像API价格举例：

| 用途 | 假设用量 | 单价 | 小计 |
|---|---:|---:|---:|
| 母版/设定候选 | Seedream5 Flash 12张 | ¥0.12/张 | ¥1.44 |
| 透明部件/表情 | Qwen2.1 Pro API 8张 | ¥0.25/张 | ¥2.00 |
| 一次拆层 | Flash实际返回13个输出 | ¥0.12/输出 | ¥1.56 |
| 局部补绘/修复 | Qwen2.1 Pro API 6张 | ¥0.25/张 | ¥1.50 |
| UV烘焙、网格、权重、动作、三种打包 | CPU/普通渲染 | 单独计服务器资源 | 未计入AI调用费 |
| **这组假设的AI调用合计** | | | **¥6.50** |

按总出图量增加到约1.5–2倍预留候选和修复，可先按 **¥10–15/只的AI调用预算**规划；精细人形、复杂饰品和很多补全层可能明显超出。若拆层实际17输出，Flash为¥2.04；Pro以各输出分辨率档计费，17个低档输出为¥2.55，输入费另按规则算。**拆层不是“只调用一次就只付一张图的钱”。**

若用Qwen3.0 Pro 2K做14次编辑，14×¥0.50=¥7，另有输入图费；不能拿2.1 Turbo的¥0.10/张成本估计所有高级编辑任务。

### 纯 API：额外生成9条自由动作视频

假设每个动作需要5秒素材，9个动作，每个平均生成2个可计费候选，共 **90秒**。这不是Codex需要90秒播放，而是视频API生成时长和抽样/重试的成本；最终只取各动作所需帧数。

| 视频方案 | 90秒视频调用费 | 加上述¥6.50图像调用 | 备注 |
|---|---:|---:|---|
| Vidu Q3 Turbo 720p首尾帧 | 90×¥0.375 = **¥33.75** | **¥40.25** | 不计错峰折扣，须确认该任务和账号可用 |
| Wan3.0 标准720p | 90×¥0.60 = **¥54.00** | **¥60.50** | 按原价；限时七折时视频为¥37.80，不能当永久价 |
| Kling3.0 无声720p | 90×¥0.60 = **¥54.00** | **¥60.50** | 若用4.0普通720p则视频¥90，合计¥96.50 |
| Seedance2.5 720p、16:9、24fps示例 | 约90×¥1.512 = **¥136.08** | **¥142.58** | 几何尺寸/token不同价格不同，无视频输入；有参考视频另算 |

16向注视姿势可从骨架参数/图像编辑产生，未额外为16个方向逐个购买5秒视频。高质量多候选、复杂动作和大量修复时，上表成本可进一步扩大。报价应使用实际账单测得的“每只可交付角色”成本，不以“每条成功API请求”成本代替。

### 单张24GB自部署

建议64GB及以上系统内存、足够磁盘缓存，生成、编辑、拆层、视频**依次加载**，不要求它们同时驻留24GB。Qwen20B不量化全部BF16常驻时不能把24GB当充足显存。具体CPU卸载速度需要本机样测。

| 方案 | 假设GPU总占用时间/只 | 按硬件+电费的自定预算 | 结果 |
|---|---|---|---|
| 图像生成+模板换皮+Spine+骨架渲染帧图 | 20–60分钟 | 电价¥0.8/kWh、整机平均0.6kW；硬件折旧维护另按¥2–5/小时 | 电费约¥0.16–0.48；含自定硬件摊销约 **¥0.83–5.48/只** |
| 再用Wan2.2生成自由视频动作 | 总45–150分钟 | 同上，具体和卡型/量化/分辨率/步数有关 | 电费约¥0.36–1.20；含自定硬件摊销约 **¥1.86–13.70/只** |

可作为初期预算粗取：**本地模板模式¥1–6/只；本地视频模式¥2–15/只**，均不含人工、模板和许可。GPU占用时间是待测假设，不能引用为4090性能承诺或云租赁市场报价。如果采用租卡，把公式替换为实际小时租价×占用时间，再加存储和带宽；本轮未核对租卡报价。

模板建立的一次性成本应单列，不能混进“生一只只需几元”的宣传。上文画师服务零售价也不证明能买到可再分发模板；相应授权价格本轮未找到。

## 结合 `/Users/howtion/Petanything/` 的现状

用户在调研期间提供该目录为当前项目。2026-11-05只读检查根说明、`docs/AI_HANDOFF.md`、`docs/module-map.md`、`docs/frames.md`、Spine集成说明、`catalog/projects.json`及部分源码；没有重新运行已有历史验收，也没有把项目文档中的旧烧录授权用于本轮操作。

| 现有入口 | 本轮看到的具体能力 | Studio应如何衔接 |
|---|---|---|
| `core/picture/pet_model.c` / `.h` | 11行动作索引、73有效帧；有效播放时长有用户调速逻辑 | 直接以当前行/帧契约生成MCU profile，另导出Codex标准时序 |
| `projects/esp32/frames/tools/build_eaf.py`、`validate_project.py` | 已有EAF制作和约定校验入口，当前V2实现 | 生成器输出规范帧图/清单后接现有工具，别替换设备输入状态机 |
| `tools/pet_asset_pack.py` | 已有BOX3离线`PETPAK1`打包/解析；96字节头、SHA256、四section；非通用跨设备包 | 作为明确的BOX3导出目标；不把当前格式冒称通用Studio IR |
| 同一打包器 picture 分支 | 固定192×208、73帧、profile73/74，包长上限约3MiB | 对生成资产做容量预检；不直接把88格整张WebP当设备包 |
| 同一打包器 Live2D 分支 | moc3 + RGB565/A8；已有单双纹理profile | 维持当前profile尺寸/页数约定，对新模板另作兼容性样测 |
| `core/spine` + `projects/esp32/spine/INTEGRATION.md` | 当前MCU主线是修正版Spine2.1；`.local`保留独立运行时依赖 | **不得把4.2 JSON改个版本号就直接下发**；需要2.1受控子集导出或另行升级runtime |
| `experiments/desktop-spine-lvgl` | 旧桌面对照含2.1/4.2目标 | 可作为特定版本对照，不取代嵌入式主线验收 |
| `tools/action-editor`、`model-distill`、`model-inspect`、`render-compare` | 指向已有SDK工具，预览/检查/处理各有边界 | 复用作人工修正和模型验收环节；没有据此发现完整AI生成Studio |
| 根README、架构及产品规划 | Studio、Hub、通用包、自动降级明确为后续规划 | 在生成服务侧建立IR/worker/exporter，保持现有后端入口与板型配置 |

**建议第一批落地范围：** 一个自有授权模板、Qwen/Seedream官方API适配、语义部件IR、确定性贴图配准；同时导出桌面可看模型、Codex V2图集及现有设备兼容帧包。Spine先匹配现有2.1子集，再增加独立4.2桌面profile。后续才评估自由骨架与视频动作生成。

现有六花画质/流畅度问题在接力文档仍明确未通过；本报告未测，不以高分辨率生成或新模型推荐宣称已经修复。资产目录中的既有游戏角色也不是Studio商品模板的默认授权来源。

## 本次交付与复查范围

- 本文件包含31项逐项资料、三类总表、三流水线组合、国产API衍生方案与两种成本模型。
- 读取到的原始网页/源码、Hugging Face元数据、GitHub元数据缓存在仓库忽略的 `.local/research/petanything-studio-2026-11-05/`。只下载了文本资料，没有下载生成权重。
- 这是资料检查与设计建议。未安装插件，未调用付费模型，未修改现有产品实现、固件、素材、分区、设备、来源hash或运行时依赖。
- “未找到”表示本轮没有取得足够明确的一手证据，不表示该功能/许可在世界上一定不存在。价格、API模型名、区域与许可可能变动，上线时固定版本并重新核对。
