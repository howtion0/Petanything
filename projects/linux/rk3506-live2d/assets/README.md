# assets

Example assets and packaged resources live here.

Keep licenses explicit. Do not add unknown-license model assets to the default distributable set.

Large models should remain optional. Small synthetic or permissively licensed test assets are preferred for automated tests.

## LVGL distilled resources

The LVGL resource name records the texture distillation size:

```text
<model>_lvgl_<texture_size>
```

Current packaged LVGL samples:

```text
ATRI_lvgl_256 -> textures_256
ATRI_lvgl_512 -> textures_512
ATRI_lvgl_1024 -> textures_1024
ATRI_lvgl_2048 -> textures_2048
lian_lvgl_512 -> textures_512
lian_lvgl_1024 -> textures_1024
lian_lvgl_2048 -> textures_2048
```

`texture_size` is the maximum distilled texture edge in pixels and should match the Python model distillation tool output. The current LVGL X11 example renders these packages into an `840x520` RGB565 canvas.

The 512 packages are the current lightest checked-in profile:

```text
ATRI_lvgl_256/texture_00.png -> about 37KB
ATRI_lvgl_512/texture_00.png -> about 103KB
lian_lvgl_512/texture_00.png -> about 92KB
```

They also include raw renderer textures:

```text
textures_<n>_rgb565a8/texture_00.rgb565
textures_<n>_rgb565a8/texture_00.a8
```

These files reduce runtime texture memory from RGBA8888 `4 bytes/pixel` to RGB565+A8 `3 bytes/pixel` while preserving transparency in the renderer.

Current low-memory asset parameters:

```text
ATRI_lvgl_256: package 1.8MB, runtime texture 196608 bytes
ATRI_lvgl_512: package 2.3MB, runtime texture 786432 bytes
lian_lvgl_512: package 2.7MB, runtime texture 786432 bytes
```
