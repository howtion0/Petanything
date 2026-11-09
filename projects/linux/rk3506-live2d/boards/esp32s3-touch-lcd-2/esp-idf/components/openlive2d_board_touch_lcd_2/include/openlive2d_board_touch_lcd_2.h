#ifndef OPENLIVE2D_BOARD_TOUCH_LCD_2_H
#define OPENLIVE2D_BOARD_TOUCH_LCD_2_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLIVE2D_BOARD_LCD_H_RES 240
#define OPENLIVE2D_BOARD_LCD_V_RES 320

typedef struct OpenLive2DBoardTouchState {
    bool pressed;
    uint16_t x;
    uint16_t y;
} OpenLive2DBoardTouchState;

typedef struct OpenLive2DBoardImuState {
    bool available;
    uint32_t sample_count;
    float acc_x_g;
    float acc_y_g;
    float acc_z_g;
    float gyro_x_dps;
    float gyro_y_dps;
    float gyro_z_dps;
    float angle_x_deg;
    float angle_y_deg;
    float angle_z_deg;
} OpenLive2DBoardImuState;

esp_err_t openlive2d_board_touch_lcd_2_init(void);
bool openlive2d_board_lvgl_lock(int timeout_ms);
void openlive2d_board_lvgl_unlock(void);
OpenLive2DBoardTouchState openlive2d_board_touch_lcd_2_get_touch(void);
OpenLive2DBoardImuState openlive2d_board_touch_lcd_2_get_imu(void);
void openlive2d_board_touch_lcd_2_set_brightness(uint8_t level);
esp_err_t openlive2d_board_touch_lcd_2_draw_rgb565(
    int x_start,
    int y_start,
    int x_end,
    int y_end,
    const uint16_t* pixels);

#ifdef __cplusplus
}
#endif

#endif
