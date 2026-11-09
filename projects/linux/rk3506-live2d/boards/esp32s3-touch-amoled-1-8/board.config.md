# Board Config: esp32s3-touch-amoled-1-8

```text
OPENLIVE2D_BOARD=esp32s3-touch-amoled-1-8
OPENLIVE2D_BOARD_VARIANT=lvgl_esp_lcd
OPENLIVE2D_PORT=esp-idf
OPENLIVE2D_CORE=purism
OPENLIVE2D_RENDERER=lvgl
OPENLIVE2D_DISPLAY=esp_lcd
```

## Memory Budget

Initial target for the first visible ATRI build:

```text
CPU frequency: 240 MHz
PSRAM: 8 MB, 80 MHz
Flash: 16 MB
Render canvas: 368 x 448 RGB565
Texture tier: ATRI_lvgl_512, RGB565 + A8
Frame period: 300 ms initial target
```

The physical display is `368 x 448`; the first AMOLED example uses that full
canvas while preserving the SDK's optimized ESP32 `RGB565 + A8` texture path.

## Pixel Policy

OpenLive2D renderer output:

```text
RGB565 canvas
```

AMOLED panel submit path for the first port:

```text
RGB565 input -> SH8601 16bpp panel mode -> esp_lcd_panel_draw_bitmap()
```

Do not convert the Live2D renderer or textures to RGBA8888.

## Asset Policy

First example:

```text
EMBED_FILES:
  ATRI.moc3
  texture_00.rgb565
  texture_00.a8
  room_window_240x320.rgb565
```

Later variants may load models from SDMMC or a packed asset partition.

## Driver Choices

```text
panel: board-local SH8601 QSPI esp_lcd binding
touch: FT3168 I2C, board-local or esp_lcd_touch_ft5x06-compatible binding
imu: QMI8658 cached poller
io expander: TCA/TCAL9534-compatible output/config register writes
storage: SDMMC 1-bit after display/touch validation
audio: ES8311/I2S after visual validation
```
