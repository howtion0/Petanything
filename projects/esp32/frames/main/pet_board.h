#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "esp_mmap_assets.h"
#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    mmap_assets_handle_t assets;
    esp_lcd_panel_handle_t panel;
    esp_lcd_panel_io_handle_t panel_io;
    esp_lcd_touch_handle_t touch_panel;
    gfx_handle_t gfx;
    gfx_disp_t *display;
    gfx_touch_t *touch;
    gfx_obj_t *animation;
    const uint8_t *animation_data;
    size_t animation_size;
    bool display_on;
    uint8_t brightness_percent;
} pet_board_t;

esp_err_t pet_board_init(pet_board_t *board);
esp_err_t pet_board_show_frame(pet_board_t *board, int frame_index, int x, int y);
esp_err_t pet_board_set_position(pet_board_t *board, int x, int y);
esp_err_t pet_board_read_touch(pet_board_t *board, bool *pressed, uint16_t *x, uint16_t *y);
esp_err_t pet_board_read_button(pet_board_t *board, bool *pressed);
esp_err_t pet_board_set_brightness(pet_board_t *board, uint8_t percent);
esp_err_t pet_board_set_display_on(pet_board_t *board, bool on);
uint32_t pet_board_width(const pet_board_t *board);
uint32_t pet_board_height(const pet_board_t *board);
size_t pet_board_asset_size(const pet_board_t *board);

#ifdef __cplusplus
}
#endif
