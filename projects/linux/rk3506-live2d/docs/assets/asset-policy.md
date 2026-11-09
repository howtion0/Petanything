# Asset Policy

Model assets often have separate licenses from code. Keep asset licensing explicit.

## Asset Categories

```text
assets/models/     Example model directories.
assets/textures/   Shared test textures when allowed.
assets/motions/    Motion and expression test assets.
assets/resources/  Runtime resource directories used by current examples.
```

## Rules

- Do not mix unknown-license models into default distributable assets.
- Keep third-party model licenses beside the model.
- Keep heavy sample assets optional.
- Provide a tiny synthetic test asset when possible.
- Asset pack tools should preserve original metadata.
- Distilled runtime packages must use `<source>_<profile>_<texture_max>` naming.
- Distilled `model3.json` file names must match their directory names while
  keeping referenced runtime files unchanged when possible.
- Do not edit files under `build/Resources`; edit `assets/resources` and rebuild
  so the asset sync target copies them.

## Packaging Goals

Embedded targets may need packed assets:

- read-only flash blob
- filesystem directory
- compressed resource archive
- memory-mapped resource table

The framework should not assume POSIX file paths internally.

## Current Distilled Resources

```text
assets/resources/ATRI_lvgl_1024/
assets/resources/lian_lvgl_1024/
assets/resources/ATRI_lvgl_2048/
assets/resources/lian_lvgl_2048/
```

These packages keep `*.moc3` unchanged and downscale textures for LVGL-oriented
profiles. Editor/source files such as `*.psd` and `*.cmo3` are excluded.

Validation results:

```text
ATRI 1024: 37.25 MB -> 0.82 MB, moc hash unchanged, visible texture PSNR 24.09 dB
ATRI 2048: 37.25 MB -> 1.33 MB, moc hash unchanged, visible texture PSNR 29.00 dB
lian 1024: 31.92 MB -> 1.18 MB, moc hash unchanged, visible texture PSNR 22.65 dB
lian 2048: 31.92 MB -> 1.63 MB, moc hash unchanged, visible texture PSNR 25.84 dB
```

Recommended default:

```text
Small MCU / PSRAM pressure: 1024
Linux/fbdev or external RAM: 2048
lian on larger panels: prefer 2048 when memory allows
```
