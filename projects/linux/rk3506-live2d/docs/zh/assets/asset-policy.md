# 资源策略

模型资源通常和代码使用不同 license，必须单独管理。

## 资源分类

```text
assets/models/     示例模型目录。
assets/textures/   可共享测试纹理。
assets/motions/    motion 和 expression 测试资源。
assets/resources/  当前迁移过来的参考资源。
```

## 规则

- 不要把未知 license 的模型放进默认可分发资源。
- 第三方模型 license 必须和模型放在一起。
- 大模型资源保持可选。
- 自动化测试优先使用小型、合成或宽松 license 的资源。
- 打包工具必须保留原始元数据。
- 蒸馏运行包必须使用 `<source>_<profile>_<texture_max>` 命名。
- 蒸馏后的 `model3.json` 文件名必须和目录名一致；运行时引用文件尽量保持原名。
- 不要手动改 `build/Resources`，应该改 `assets/resources` 后重新构建，让资源同步目标复制。

## 打包目标

嵌入式目标可能需要不同资源形式：

- 只读 flash blob
- 文件系统目录
- 压缩资源包
- memory-mapped resource table

Framework 内部不应该强依赖 POSIX 文件路径。

## 当前蒸馏资源

```text
assets/resources/ATRI_lvgl_1024/
assets/resources/lian_lvgl_1024/
assets/resources/ATRI_lvgl_2048/
assets/resources/lian_lvgl_2048/
```

这些包保持 `*.moc3` 不变，只按 LVGL 资源档位缩小贴图。
`*.psd`、`*.cmo3` 等编辑源文件不会进入运行包。

验证结果：

```text
ATRI 1024: 37.25 MB -> 0.82 MB，moc hash 不变，可见贴图 PSNR 24.09 dB
ATRI 2048: 37.25 MB -> 1.33 MB，moc hash 不变，可见贴图 PSNR 29.00 dB
lian 1024: 31.92 MB -> 1.18 MB，moc hash 不变，可见贴图 PSNR 22.65 dB
lian 2048: 31.92 MB -> 1.63 MB，moc hash 不变，可见贴图 PSNR 25.84 dB
```

推荐选择：

```text
小 MCU / PSRAM 紧张：1024
Linux/fbdev 或有外部 RAM：2048
lian 用在较大屏幕：内存允许时优先 2048
```
