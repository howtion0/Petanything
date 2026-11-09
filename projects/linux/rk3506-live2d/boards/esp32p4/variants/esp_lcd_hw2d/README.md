# esp_lcd_hw2d

Reserved ESP32-P4 variant for future hardware-assisted drawing.

```text
board: esp32p4
core: purism
renderer: hw2d or lvgl_soft with accelerated helpers
display: esp_lcd
port: esp-idf
```

Status: placeholder. Do not put hardware register or HAL logic in this board
variant; concrete access belongs under `drivers/` and reusable operations under
`lib/hwaccel`.
