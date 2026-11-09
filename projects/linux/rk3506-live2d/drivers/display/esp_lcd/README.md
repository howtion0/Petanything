# esp_lcd

ESP-IDF `esp_lcd` display driver integration placeholder.

Responsibilities:

- create and configure `esp_lcd` panel handles
- expose RGB565 flush constraints to the display layer
- document DMA-capable buffer requirements
- keep panel reset, power, and bus setup separate from renderer code

Non-responsibilities:

- parsing Live2D model files
- selecting model assets
- running motion or physics
- implementing software textured triangle rasterization

The LVGL renderer should consume board-selected canvas and texture settings,
then hand final pixels to the display path. This driver should not depend on
Core or Framework internals.
