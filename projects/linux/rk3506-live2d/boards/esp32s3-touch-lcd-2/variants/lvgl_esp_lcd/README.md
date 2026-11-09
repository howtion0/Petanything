# lvgl_esp_lcd

ESP-IDF LVGL plus `esp_lcd` variant for Waveshare ESP32-S3-Touch-LCD-2.

Planned stack:

```text
ESP-IDF 5.5.x
ESP32-S3R8, 8 MB PSRAM, 16 MB Flash
esp_lcd SPI panel IO
ST7789T3 panel init
CST816D I2C touch input
LVGL draw buffers in PSRAM or DMA-capable internal memory as required by flush path
OpenLive2D LVGL display bridge
OpenLive2D LVGL software renderer
```

Bring-up order:

1. Build and run a plain ST7789T3 color fill.
2. Add LVGL tick, display flush, and touch input.
3. Validate SD card mount for asset delivery.
4. Validate QMI8658 and battery ADC as board services.
5. Add OpenLive2D LVGL renderer with `ATRI_lvgl_512`.
6. Increase asset tier only after frame time and heap reports are known.

The Waveshare ESP-IDF documentation lists examples for SD, QMI8658, brightness, battery, camera, and LVGL demo. Use those as hardware probes, not as SDK layering examples.
