# linux_lvgl_x11

Visible desktop LVGL validation example using X11.

This example uses real LVGL rendering and a custom display flush callback that
copies RGB565 draw data into an X11 window. It also loads a Live2D `*.moc3`
with `OpenLive2D::Core`, samples the distilled PNG texture, and renders the
model into an LVGL canvas with a lightweight software triangle rasterizer.

Current renderer scope:

- supported: one texture atlas, drawable render order, opacity, animated Core parameters;
- supported actions: built-in `idle`, `talk`, and `wave` parameter tracks;
- not yet supported: Cubism clipping masks, multiply/screen colors, motion3.json playback, physics.

## Build

```bash
cd /run/media/howtion/thinkplus/live2d/openlive2dsdk
cmake --preset linux-x86_64-lvgl_x11
cmake --build --preset linux-x86_64-lvgl_x11
```

## Run

```bash
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11
```

Select a distilled model:

```bash
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model ATRI_lvgl_1024
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model lian_lvgl_1024
```

Select an action:

```bash
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model ATRI_lvgl_1024 --action talk
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model lian_lvgl_1024 --action wave
```

For automated smoke checks:

```bash
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model ATRI_lvgl_1024 --action talk --seconds 5
```
