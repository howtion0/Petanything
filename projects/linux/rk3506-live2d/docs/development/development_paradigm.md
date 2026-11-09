# OpenLive2D SDK Development Paradigm

This is the working pattern for the next developer taking over the SDK.

## First Rule

Prefer local evidence over assumptions.

```text
1. inspect existing SDK files first;
2. use board docs and downloaded vendor samples only to fill gaps;
3. keep third_party/esp-idf local and ignored unless the repository is
   intentionally converted to a submodule/vendor mirror;
4. update handoff docs in the same change that changes hardware behavior.
```

## Layer Boundaries

```text
examples/
  App wiring, selected assets, demo-specific parameter mapping, profiling logs.

boards/
  Concrete board pins, panel/touch/IMU/backlight setup, board state snapshots.

ports/
  OS or SDK services such as ESP-IDF heap/task/log/tick wrappers.

common/core/
  Cubism Core compatible API backend. No display, board, LVGL, or ESP-IDF logic.

common/renderers/
  Draw translation and rasterization. No board pins, touch controller, or app UX.

tools/
  Model inspection, asset distillation, conversion, and validation utilities.

docs/
  Stable architecture, board notes, handoff records, and measured evidence.
```

When a change crosses more than one layer, document the data flow explicitly.

## ESP32-S3 Work Loop

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py build
idf.py -p /dev/ttyACM0 flash
idf.py -p /dev/ttyACM0 monitor
```

Expected 1.2 baseline:

```text
ESP-IDF: v5.5.x through scripts/esp-idf/export.sh
board: Waveshare ESP32-S3-Touch-LCD-2
CPU: 240MHz
PSRAM: 8MB, 80MHz
Flash: 16MB
LCD: ST7789T3, 240x320 RGB565, SPI DMA
Touch: CST816D/CST816S over I2C
IMU: QMI8658 over I2C, cached 20ms samples
```

## Documentation Standard

Every hardware-facing change should update:

```text
CHANGELOG.md
PROJECT_STATUS.md
examples/<target>/README.md
docs/development/openlive2d_sdk_handoff_<version>.md
docs/zh/boards/<board>.md when the board behavior changes
```

Record concrete values:

```text
binary size
partition size and free space
asset byte sizes
task/core ownership
DMA status
measured timing logs
serial device used for flash/monitor
```

Avoid vague claims such as "faster" or "optimized" unless the old and new logs
are both present.

## Performance Rule

Measure before changing architecture.

Current known ESP32-S3 bottlenecks:

```text
LCD submit: about 3.3ms/frame, not the main bottleneck
RGB565 byte swap: about 11.6ms/frame
software draw: about 180ms/frame
model update: about 16ms/frame
```

Do not spend time moving static backgrounds or IMU sampling into more complex
paths until the software rasterizer and byte-swap costs are addressed.

## Asset Rule

Keep MCU assets explicit and inspectable:

```text
<model>_lvgl_<texture_size>
textures_<n>_rgb565a8/texture_00.rgb565
textures_<n>_rgb565a8/texture_00.a8
```

Use `tools/model_distill` for texture-size experiments and `tools/core_probe`
or `tools/model_inspect` before adding new Live2D parameter mappings.

## Git Rule

```text
1. keep generated build directories out of commits;
2. do not commit local ESP-IDF toolchains by accident;
3. tag hardware-verified releases as v<major>.<minor>;
4. push branch and tag together after build/flash validation.
```
