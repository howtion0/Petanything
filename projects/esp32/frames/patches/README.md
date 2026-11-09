# EAF 第73帧补丁

针对 esp_emote_gfx 3.0.5。补丁从本机组件管理器缓存中的未修改源码与原项目修复版比较生成，保留 Apache-2.0 文件头。

原解码器 SHA-256：`9abe971731decd5c53f4f75feec3d8da01aa4a30e9f6a6ae8323f1cfe4d78fbb`。

`python3 tools/apply_eaf_patch.py` 可幂等应用关键修复；`--check` 仅检查。统一 diff 也已在原始 3.0.5 源码副本上实测应用通过。
