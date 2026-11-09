# esp32p4 lvgl_soft config

```text
OPENLIVE2D_BOARD=esp32p4
OPENLIVE2D_BOARD_VARIANT=lvgl_soft
OPENLIVE2D_CORE=purism
OPENLIVE2D_RENDERER=lvgl_soft
OPENLIVE2D_DISPLAY=esp_lcd
OPENLIVE2D_PORT=esp-idf
OPENLIVE2D_PIXEL_FORMAT=rgb565
OPENLIVE2D_TEXTURE_FORMAT=rgb565a8
OPENLIVE2D_TEXTURE_FILTER=bilinear
OPENLIVE2D_EDGE_AA=edge-smooth
OPENLIVE2D_UPDATE_MS=33
OPENLIVE2D_ENABLE_ASSET_PACK=ON
```

Board-specific panel resolution, draw-buffer height, and default model are not
fixed until a concrete ESP32-P4 LCD module is selected.
