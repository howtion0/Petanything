# display

Display backends present rendered frames to a window, framebuffer, panel, or hardware layer.

Planned backends:

```text
fbdev/        Linux framebuffer.
drm/          Linux DRM/KMS.
sdl/          Desktop validation window.
lvgl/         LVGL display integration.
stm32_ltdc/   STM32 LTDC-style panel output.
esp_lcd/      ESP-IDF LCD panel output.
custom/       Product-specific display output.
```

Display code must not parse Live2D assets.

