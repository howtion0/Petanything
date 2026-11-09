# 素材、依赖与发布范围

当前目录是本机整合工作区，尚未对全部来源统一授予开源许可证。社区总纲建议的 Apache-2.0 是未来自有核心代码的候选方案，不能覆盖导入的全部工程。

## 已保留的边界

| 内容 | 本次处理 |
|---|---|
| 小智上游代码 | 保留原 MIT 文件与已有版权声明；本机新增适配仍需确认权属 |
| PurismCore | 保留其原许可文件；它不覆盖 Cubism Framework 和模型 |
| Cubism Framework | 保留其独立许可；未重新标为 Apache 或 MIT |
| Spine runtime／读取器 | 保留原声明，按工程方式单独管理；见各 `INTEGRATION.md` |
| LVGL、GLFW、GLEW、stb 等 | 保留导入版本及原许可文件 |
| Klee、ATRI、Yachiyo、游戏／同人角色和宠物图集 | 本地保留，不自动加入待提交源码；本次未验证再分发授权 |
| 厂商资料和历史规划附件 | 放入 `.local/` 作为本地参考 |
| 没有根 LICENSE 的自有实验工程 | 明确标记为待确认，未替作者补写授权 |

这是来源与文件组织记录，不是对授权适用性的法律结论。发布前需根据实际选用的运行时和素材核对各自原文；本轮没有发布仓库、模型或固件。

## 本机继续使用

`.local/` 保存模型、依赖快照、导入来源和本轮验证记录。代码中的资源链接指向当前仓库内的 `.local/`，不指回旧工程。它被 Git 忽略，搬迁完整本机工作区时需要一并备份。

恢复 `.local/` 后，可检查或重建资源链接：

```sh
python3 tools/restore_local_links.py --check
python3 tools/restore_local_links.py
python3 tools/petctl.py doctor
```

没有 `.local/` 的克隆只能运行不依赖模型的部分测试；其余项目需要按各集成说明补齐合法取得的素材／依赖。`catalog/local-links.json` 是路径映射，不包含素材内容。不要将忽略的资源链接强行加入公开发布包，也不要用跟随符号链接的方式打包整个工作目录。


共享后的代码继续保留原来源边界：`link/xiaozhi/LICENSE`沿用小智MIT；`ports/esp-bsp/wifi/78__esp-wifi-connect/idf_component.yml`声明MIT及原版本／提交。Spine二进制读取器SkeletonBinary的独立分发授权仍待核对，不能用运行时或仓库的许可证替代。`core/picture`只是从原帧项目提取代码，尚未另行授予统一许可证。
