> 整理版：下文角色路径相对 `OPENSPINE_ASSETS_DIR`（默认仓库 `.local/assets/esp32-spine`），工具已支持该环境变量。原工程的 `assets` 不是公开源码包内容。

# 素材与重建

角色目录含 skeleton (.skel 或 .json)、.atlas、RGB565、A8、fit.h 和 manifest。当前只有一纹理页。第三方 Spine 源码保留文件内许可证；角色素材与AI同人图不是 SDK 通用代码许可的一部分，发布包默认不含角色，不能把完整包统一标 MIT。

六花沿用百合铃原身体和头发网格/动作，脸由全身协调设计提取，八表情绑定 face、Leye1 下眼睑、mouth1 下嘴部。原头发动态保持。新脸来源和内置 image_gen 提示词保存在 `assets/rikka_yurine/source/coherent-head-v2`；AI生成是离线资产制作步骤，不参与固件运行。

重建当前六花：

```sh
python3 tools/build_rikka_reskin.py
python3 tools/apply_body_derived_face.py
./build-host/openspine_check rikka_yurine 1024 512 logs/preview.raw
python3 tools/preview_gif.py logs/preview.raw
```

必须按顺序：build_rikka_reskin 生成原骨架重绘基线，apply_body_derived_face 追加脸骨与附件，host工具更新屏幕fit。新脸图集45项，84骨，192顶点面部网格；八表情实际为平静、微笑、闭眼、张嘴开心、嘟嘴、得意、难过、哭脸。眼睑曲线让闭眼保持约140ms，适应约10FPS板端。

早期 apply_mesh_face、apply_anime_head、apply_cute_head 都不是当前重建入口。八表情替换贴图本身仍是离散附件切换，眼睑/嘴部蒙皮提供局部连续过渡，不能称为任意表情连续混合。

准备新角色先在主机检查格式、动作、bounds；确认透明是真 A8，没有假棋盘格。保持纹理宽高与 main/CMakeLists.txt 一致。生成/替换后必须重新编译嵌入数据。Yurine 原始目录保留，构建时切角色，不必覆盖它。
