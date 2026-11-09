# LVGL Display

LVGL display integration.

This backend should own LVGL display registration, flush callbacks, buffer management, and integration with selected board display drivers.

## Current Interface

The current code provides a dependency-light display configuration and memory
estimation interface:

```text
include/openlive2d/display/lvgl_display.h
src/lvgl_display.c
```

`lv_display` is kept as an opaque pointer so this layer can compile before a
specific LVGL vendor tree or board port is selected.

For a 480x272 RGB565 display with two buffers:

```text
frame:       261,120 bytes
draw buffers: 522,240 bytes
```

## Real LVGL Validation

`examples/linux_lvgl_headless` validates this boundary against real LVGL APIs
without SDL. It requires the vendor source:

```bash
scripts/vendor/fetch_lvgl.sh v9.3.0
cmake --preset linux-x86_64-lvgl_headless
cmake --build --preset linux-x86_64-lvgl_headless
```
