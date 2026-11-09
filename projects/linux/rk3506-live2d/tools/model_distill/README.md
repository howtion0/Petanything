# OpenLive2D Model Distill

This host-side tool creates lightweight runtime Live2D resource packages from
authoring/export directories. It is intentionally kept outside `common/`,
`lib/`, `drivers/`, and `ports/` so model preparation does not couple to the
runtime layers.

## Scope

The current distillation pass is asset-level only:

- copies runtime files referenced by `*.model3.json`;
- removes editor/source files such as `*.psd` and `*.cmo3`;
- resizes PNG textures to a target maximum edge;
- rewrites texture paths in `model3.json`;
- optionally emits renderer-ready `RGB565 + A8` raw texture files;
- emits a manifest and size report.

It does not rewrite `*.moc3` geometry or animation curves. That keeps Core
behavior comparable to the source model and makes the first LVGL profile safe
to validate.

## Virtual Environment

```bash
cd /run/media/howtion/thinkplus/live2d/openlive2dsdk/tools/model_distill
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
```

The `.venv/` directory is local tool state and should not be committed.

## Naming

Distilled model directories use:

```text
<source_model_name>_<profile>_<texture_max>
```

Examples:

```text
ATRI_lvgl_512/
ATRI_lvgl_1024/
lian_lvgl_512/
lian_lvgl_1024/
```

The model3 file name must match the directory name because the current sample
runner scans `Resources/<name>/<name>.model3.json`.

## Usage

```bash
python -m openlive2d_model_distill \
  --source ../../assets/resources/ATRI \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 1024 \
  --texture-format both
```

Texture format choices:

```text
png       PNG only, compatible with the original host loader.
rgb565a8  RGB565 color raw file plus A8 alpha raw file.
both      PNG plus RGB565+A8 raw files. This is the default.
```

## RGB565+A8 Output

`rgb565a8` is the low-memory runtime texture format for LVGL software
renderers and MCU/embedded ports.

For each source texture, the tool writes:

```text
textures_<texture_max>_rgb565a8/texture_XX.rgb565
textures_<texture_max>_rgb565a8/texture_XX.a8
```

File layout:

```text
texture_XX.rgb565
  raw pixels, little-endian RGB565
  2 bytes per pixel
  row-major order
  no file header

texture_XX.a8
  raw alpha plane
  1 byte per pixel
  row-major order
  no file header
```

The renderer must know the texture width and height from the distillation
profile or manifest. For the current checked-in LVGL packages, the texture is
square and its edge is the suffix in the model name:

```text
ATRI_lvgl_512 -> 512x512
lian_lvgl_512 -> 512x512
```

Runtime memory:

```text
RGBA8888    4 bytes/pixel
RGB565+A8   3 bytes/pixel
```

Examples:

```text
512x512 RGBA8888    = 1,048,576 bytes
512x512 RGB565+A8   =   786,432 bytes
1024x1024 RGBA8888  = 4,194,304 bytes
1024x1024 RGB565+A8 = 3,145,728 bytes
```

The raw format keeps transparency by storing alpha separately. Do not use
RGB565 alone for Live2D textures unless the model is known to have no
transparent edges.

The current LVGL X11 example loads RGB565+A8 first when these raw files exist
and falls back to PNG/RGBA8888 otherwise. Core does not know about this format;
it remains a renderer and asset-pipeline concern.

For the current lightweight LVGL profile:

```bash
python -m openlive2d_model_distill \
  --source ../../assets/resources/ATRI \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 512 \
  --texture-format both

python -m openlive2d_model_distill \
  --source ../../assets/resources/lian \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 512 \
  --texture-format both
```

For the larger LVGL baseline:

```bash
python -m openlive2d_model_distill \
  --source ../../assets/resources/ATRI \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 1024 \
  --texture-format both

python -m openlive2d_model_distill \
  --source ../../assets/resources/lian \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 1024 \
  --texture-format both
```

## Manifest Fields

The generated `openlive2d_distill_manifest.json` records both compatibility
PNG textures and renderer-ready raw textures:

```json
{
  "texture_format": "both",
  "runtime_textures": [
    {
      "width": 512,
      "height": 512,
      "png": "textures_512/texture_00.png",
      "rgb565": "textures_512_rgb565a8/texture_00.rgb565",
      "a8": "textures_512_rgb565a8/texture_00.a8"
    }
  ]
}
```

Board ports should prefer `rgb565` + `a8` when PSRAM bandwidth or runtime RAM
is constrained. Desktop/debug tools may keep using `png`.

## LVGL Profile Estimate

On the current development machine (`Intel Core i5-10310U`, 4 cores / 8
threads), 1024 textures are conservative. The LVGL target pressure is memory
bandwidth and framebuffer/texture RAM, not Core update cost.

Initial profile guidance:

```text
desktop/lvgl_sdl       1024 or 2048
linux_fbdev            1024
esp32p4/PSRAM          512 first, then 1024 if RAM and bandwidth allow
esp32s3/PSRAM          512 with full 240x320 canvas on ESP32-S3R8/8MB PSRAM
stm32h743/external RAM 512 or 1024, depending on framebuffer count
internal SRAM only     not recommended for textured Live2D
```

## ESP32-S3 Touch LCD 2 Profile

The accepted Waveshare ESP32-S3-Touch-LCD-2 1.0 build uses the 512 profile:

```text
board: Waveshare ESP32-S3-Touch-LCD-2
MCU: ESP32-S3R8
PSRAM: 8MB
LCD: 240x320 RGB565
model: ATRI_lvgl_512
texture format: RGB565 + A8
runtime texture bytes: 786432
render canvas: 240x320 RGB565, 153600 bytes per canvas
scratch: 240x320 RGB565, 153600 bytes
quality: bilinear + edge-smooth
```

The rejected low-resource profile was `ATRI_lvgl_256` plus a lower-resolution
canvas scaled to the LCD. It was faster, but visibly too blurry on the real
2.0-inch screen. For this board, prefer `512` texture edge and full LCD
resolution first; optimize the renderer hot path before reducing visual
resolution.

Regenerate the accepted ATRI package:

```bash
cd openlive2dsdk/tools/model_distill
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python -m openlive2d_model_distill \
  --source ../../assets/resources/ATRI \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 512 \
  --texture-format both \
  --overwrite
```

The ESP32-S3 example embeds the raw runtime files directly:

```bash
cp ../../assets/resources/ATRI_lvgl_512/ATRI.moc3 \
  ../../examples/esp32s3_touch_lcd_2_atri/main/assets/ATRI.moc3
cp ../../assets/resources/ATRI_lvgl_512/textures_512_rgb565a8/texture_00.rgb565 \
  ../../examples/esp32s3_touch_lcd_2_atri/main/assets/texture_00.rgb565
cp ../../assets/resources/ATRI_lvgl_512/textures_512_rgb565a8/texture_00.a8 \
  ../../examples/esp32s3_touch_lcd_2_atri/main/assets/texture_00.a8
```

Expected embedded asset sizes:

```text
ATRI.moc3          492928 bytes
texture_00.rgb565 524288 bytes
texture_00.a8     262144 bytes
```
