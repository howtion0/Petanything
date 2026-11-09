# openlive2d_board_touch_amoled_1_8

ESP-IDF board component for Waveshare ESP32-S3-Touch-AMOLED-1.8 V2.

Current target hardware is V2: CO5300 QSPI AMOLED plus CST816 touch. V1 used
SH8601 plus FT3168 and is retained only as a reference in docs.

## Responsibilities

- Initialize shared I2C on GPIO14/GPIO15.
- Initialize CO5300 QSPI AMOLED on GPIO12/GPIO11/GPIO4-GPIO7.
- Provide direct RGB565 display submission in CO5300 16bpp mode.
- Poll CST816 touch at `0x15` and cache the latest touch state.
- Poll QMI8658 IMU and cache the latest IMU state.
- Provide a narrow lock API for LVGL/render tasks if the example uses LVGL
  timers.

## Public API Shape

```c
esp_err_t openlive2d_board_touch_amoled_1_8_init(void);
bool openlive2d_board_lvgl_lock(int timeout_ms);
void openlive2d_board_lvgl_unlock(void);
OpenLive2DBoardTouchState openlive2d_board_touch_amoled_1_8_get_touch(void);
OpenLive2DBoardImuState openlive2d_board_touch_amoled_1_8_get_imu(void);
void openlive2d_board_touch_amoled_1_8_set_brightness(uint8_t level);
esp_err_t openlive2d_board_touch_amoled_1_8_draw_rgb565(
    int x_start,
    int y_start,
    int x_end,
    int y_end,
    const uint16_t* pixels);
```

The state structs can initially mirror the Touch LCD 2 component structs to
keep ATRI example code easy to share.

## Boundary Rule

No Live2D model loading, action tables, parameter animation, or asset embedding
belongs here. Keep that in the example.
