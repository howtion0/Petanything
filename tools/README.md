# 整理工具与原有制作工具

根 `petanything` 调用 [petctl.py](petctl.py)：list、info、doctor、verify、build、test。它按 `catalog/projects.json` 执行已有构建流程，不刷机。

[restore_local_links.py](restore_local_links.py) 按清单恢复 `.local` 素材和依赖链接；先运行 `--check` 查看缺失情况。

下列都是原 OpenLive2D SDK 已有工具的直接浏览入口，共用原源码，不是本次新创作的 Studio：

| 入口 | 原有用途 |
|---|---|
| [action-editor](action-editor) | 浏览器动作编辑 UI 与模型参数配置 |
| [model-distill](model-distill) | 模型／纹理裁剪与处理 |
| [model-inspect](model-inspect) | 模型结构检查 |
| [asset-pack](asset-pack) | 原资源打包工具 |
| [boardgen](boardgen) | 原板级配置工具 |
| [render-compare](render-compare) | 原渲染比较工具 |

具体参数、依赖和已实现范围以各目录原说明及[SDK 工具目录](../projects/linux/rk3506-live2d/tools/README.md)为准；这些入口已整理，不代表每个工具都经过本轮运行验证。动作编辑器的 HTML 形象只是近似预览，真实渲染路径见[桌面说明](../docs/desktop-live2d.md)。
