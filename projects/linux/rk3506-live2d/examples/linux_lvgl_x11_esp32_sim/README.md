# linux_lvgl_x11_esp32_sim

x86/Linux LVGL X11 simulator for ESP32-style screen profiles.

This example is intentionally separate from `examples/linux_lvgl_x11/`.
Keep the normal desktop viewer clean for demonstrations, and put board-shaped
experiments here.

## Current Profile

```text
profile: esp32c3-round-240
target idea: ESP32-C3 + 4MB PSRAM + 1.28 inch round 240x240 LCD
window/canvas: 240x240
model: ATRI_lvgl_256
texture: RGB565+A8
filter: nearest
edge-aa: none
update-ms: 200
round-mask: enabled
view: upper body
```

This is a host simulation, not an ESP-IDF port. It is useful for estimating
resource pressure and tuning renderer defaults before board bring-up.

## Build

```bash
cd /run/media/howtion/thinkplus/live2d/openlive2dsdk
cmake --preset linux-x86_64-lvgl_x11_esp32_sim
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim -j2
```

## Run

```bash
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240
```

Automated smoke:

```bash
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240 --seconds 8
```

## Reference Output

```text
lvgl_x11_frame_bytes 115200
live2d_model ATRI_lvgl_256
live2d_filter nearest
live2d_texture_format rgb565+a8
live2d_texture_runtime_bytes 196608
live2d_edge_aa none
live2d_update_ms 200
live2d_model_updates 40 / 8s
live2d_render_avg_ms about 2.1-2.4ms
Linux X11 RSS sample about 5.6MB
```

## Notes

- Core is unchanged.
- This example still uses X11 on the host.
- A real ESP32-C3 port should use small LVGL stripe buffers instead of X11 buffers.
- Keep bilinear and edge smoothing disabled by default for this class of target.
