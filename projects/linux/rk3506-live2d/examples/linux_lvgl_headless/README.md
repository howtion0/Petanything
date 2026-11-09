# linux_lvgl_headless

Headless LVGL display validation example.

This example uses real LVGL APIs (`lv_init`, `lv_display_create`,
`lv_display_set_flush_cb`, `lv_timer_handler`) with an in-memory draw buffer.
It does not require SDL or a physical panel, so it is suitable for validating
the SDK display boundary on hosts that do not have SDL development packages.

## Prepare LVGL

```bash
cd /run/media/howtion/thinkplus/live2d/openlive2dsdk
scripts/vendor/fetch_lvgl.sh v9.3.0
```

## Build

Enable the example when configuring:

```bash
cmake -S . -B build/linux-x86_64/lvgl_headless \
  -DOPENLIVE2D_BOARD=linux-x86_64 \
  -DOPENLIVE2D_BOARD_VARIANT=lvgl_headless \
  -DOPENLIVE2D_RENDERER=lvgl \
  -DOPENLIVE2D_DISPLAY=lvgl \
  -DOPENLIVE2D_BUILD_LINUX_OPENGL=OFF \
  -DOPENLIVE2D_BUILD_LINUX_LVGL_HEADLESS=ON

cmake --build build/linux-x86_64/lvgl_headless -j2
```
