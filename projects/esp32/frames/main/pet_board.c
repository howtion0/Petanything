#include "pet_board.h"

#include <string.h>

#include "bsp/display.h"
#include "bsp/esp-bsp.h"
#include "bsp/touch.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mmap_generate_pet_assets.h"
#include "pet_model.h"

static const char *TAG = "pet_board";

#define PET_TOUCH_INIT_ATTEMPTS 8
#define PET_TOUCH_INIT_RETRY_MS 100
#define PET_BUTTON_GPIO GPIO_NUM_0

static bool panel_flush_ready(
    esp_lcd_panel_io_handle_t panel_io,
    esp_lcd_panel_io_event_data_t *edata,
    void *user_ctx)
{
    (void)panel_io;
    (void)edata;
    gfx_disp_t *display = (gfx_disp_t *)user_ctx;
    if (display != NULL) {
        gfx_disp_flush_ready(display, true);
    }
    /* Match esp_emote_gfx's ESP32-S3 reference integration: the color
     * transfer callback wakes the renderer waiting for this DMA buffer. */
    return true;
}

static void display_flush(
    gfx_disp_t *display,
    int x1,
    int y1,
    int x2,
    int y2,
    const void *data)
{
    esp_lcd_panel_handle_t panel =
        (esp_lcd_panel_handle_t)gfx_disp_get_user_data(display);
    esp_err_t err = esp_lcd_panel_draw_bitmap(panel, x1, y1, x2, y2, data);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "panel flush failed: %s", esp_err_to_name(err));
        gfx_disp_flush_ready(display, true);
    }
}

static esp_err_t init_assets(pet_board_t *board)
{
    const mmap_assets_config_t config = {
        .partition_label = "pet_assets",
        .max_files = MMAP_PET_ASSETS_FILES,
        .checksum = MMAP_PET_ASSETS_CHECKSUM,
        .flags = {
            .mmap_enable = true,
            .full_check = true,
        },
    };
    ESP_RETURN_ON_ERROR(mmap_assets_new(&config, &board->assets), TAG, "asset map failed");

    board->animation_data = mmap_assets_get_mem(
        board->assets,
        MMAP_PET_ASSETS_BIGEDUODONG_EAF);
    int asset_size = mmap_assets_get_size(
        board->assets,
        MMAP_PET_ASSETS_BIGEDUODONG_EAF);
    ESP_RETURN_ON_FALSE(board->animation_data != NULL && asset_size > 0,
                        ESP_ERR_NOT_FOUND, TAG, "bigeduodong.eaf missing");
    board->animation_size = (size_t)asset_size;

    ESP_LOGI(TAG, "asset mapped: %s, %u bytes, checksum=0x%04X",
             mmap_assets_get_name(board->assets, MMAP_PET_ASSETS_BIGEDUODONG_EAF),
             (unsigned)board->animation_size,
             MMAP_PET_ASSETS_CHECKSUM);
    return ESP_OK;
}

static esp_err_t init_panel(pet_board_t *board)
{
    const bsp_display_config_t display_config = {
        .max_transfer_sz = BSP_LCD_H_RES * 32 * sizeof(uint16_t),
    };
    ESP_RETURN_ON_ERROR(
        bsp_display_new(&display_config, &board->panel, &board->panel_io),
        TAG,
        "CO5300 init failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(board->panel, true), TAG, "display on failed");
    ESP_RETURN_ON_ERROR(bsp_display_brightness_init(), TAG, "brightness init failed");
    ESP_RETURN_ON_ERROR(bsp_display_brightness_set(50), TAG, "brightness set failed");
    board->display_on = true;
    board->brightness_percent = 50;

    ESP_LOGI(TAG, "CO5300 panel ready: %dx%d RGB565, brightness=50%%",
             BSP_LCD_H_RES, BSP_LCD_V_RES);
    return ESP_OK;
}

static esp_err_t init_graphics(pet_board_t *board)
{

    gfx_core_config_t gfx_config = {
        .fps = 30,
        .task = GFX_EMOTE_INIT_CONFIG(),
    };
    gfx_config.task.task_stack_caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    gfx_config.task.task_stack = 20 * 1024;
    gfx_config.task.task_priority = 7;
    gfx_config.task.task_affinity = 0;
    board->gfx = gfx_emote_init(&gfx_config);
    ESP_RETURN_ON_FALSE(board->gfx != NULL, ESP_ERR_NO_MEM, TAG, "gfx init failed");

    /* Keep the render task out until the flush callback and initial style are
     * both ready.  gfx_disp_add() queues a full-screen refresh immediately. */
    ESP_RETURN_ON_ERROR(gfx_emote_lock(board->gfx), TAG, "gfx setup lock failed");

    const gfx_disp_config_t gfx_display_config = {
        .h_res = BSP_LCD_H_RES,
        .v_res = BSP_LCD_V_RES,
        .flush_cb = display_flush,
        .update_cb = NULL,
        .user_data = board->panel,
        .flags = {
            .swap = true,
            .buff_dma = true,
            .buff_spiram = false,
            /* The renderer waits for every QSPI transfer to complete.  A
             * single DMA buffer removes needless buffer ownership changes
             * while the object and its animation frame update together. */
            .double_buffer = false,
        },
        .buffers = {
            .buf1 = NULL,
            .buf2 = NULL,
            .buf_pixels = BSP_LCD_H_RES * 16,
        },
    };
    board->display = gfx_disp_add(board->gfx, &gfx_display_config);
    if (board->display == NULL) {
        gfx_emote_unlock(board->gfx);
        return ESP_ERR_NO_MEM;
    }

    const esp_lcd_panel_io_callbacks_t callbacks = {
        .on_color_trans_done = panel_flush_ready,
    };
    esp_err_t err = esp_lcd_panel_io_register_event_callbacks(
        board->panel_io, &callbacks, board->display);

    /* At this point CST820 has already selected the final CO5300 X gap. */
    if (err == ESP_OK) {
        err = gfx_disp_set_bg_color(board->display, GFX_COLOR_HEX(0x000000));
    }
    if (err == ESP_OK) {
        err = gfx_disp_set_bg_enable(board->display, true);
    }
    if (err == ESP_OK) {
        gfx_disp_refresh_all(board->display);
    }
    gfx_emote_unlock(board->gfx);
    ESP_RETURN_ON_ERROR(err, TAG, "gfx display setup failed");
    ESP_LOGI(TAG, "GFX ready after final CST820/CO5300 X-gap selection");
    return ESP_OK;
}

static esp_err_t init_touch(pet_board_t *board)
{
    esp_err_t err = ESP_ERR_NOT_FOUND;
    /* CST820 reset is shared with the display.  A real-board cold/restart
     * test caught one transient NACK on the first probe, followed by a clean
     * detection after reboot.  Give the controller a bounded settling/retry
     * window instead of aborting the whole application on that first NACK. */
    vTaskDelay(pdMS_TO_TICKS(PET_TOUCH_INIT_RETRY_MS));
    for (int attempt = 1; attempt <= PET_TOUCH_INIT_ATTEMPTS; ++attempt) {
        board->touch_panel = NULL;
        err = bsp_touch_new(NULL, &board->touch_panel);
        if (err == ESP_OK && board->touch_panel != NULL) {
            if (attempt > 1) {
                ESP_LOGI(TAG, "CST820 recovered on init attempt %d/%d",
                         attempt, PET_TOUCH_INIT_ATTEMPTS);
            }
            break;
        }
        if (err != ESP_ERR_NOT_FOUND) {
            return err;
        }
        ESP_LOGW(TAG, "CST820 not ready, init attempt %d/%d",
                 attempt, PET_TOUCH_INIT_ATTEMPTS);
        if (attempt < PET_TOUCH_INIT_ATTEMPTS) {
            vTaskDelay(pdMS_TO_TICKS(PET_TOUCH_INIT_RETRY_MS));
        }
    }
    ESP_RETURN_ON_ERROR(err, TAG, "CST820 init failed after retries");
    ESP_RETURN_ON_FALSE(board->touch_panel != NULL, ESP_ERR_NOT_FOUND, TAG,
                        "CST820 handle missing after retries");
    ESP_LOGI(TAG, "CST820 ready: %dx%d, native BSP coordinate transform", PET_SCREEN_WIDTH, PET_SCREEN_HEIGHT);
    return ESP_OK;
}

static esp_err_t init_button(void)
{
    /* The V2 BSP does not expose an application-button service, but the
     * board's BOOT key is the standard active-low GPIO0 strap.  GPIO0 is not
     * used by the CO5300, CST820, QMI8658, audio, or SD pin maps after boot,
     * so it can safely be sampled as an input while the application runs. */
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << PET_BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&config), TAG, "BOOT button GPIO init failed");
    ESP_LOGI(TAG, "BOOT button ready: GPIO%d active-low", PET_BUTTON_GPIO);
    return ESP_OK;
}

static esp_err_t init_animation(pet_board_t *board)
{
    ESP_RETURN_ON_ERROR(gfx_emote_lock(board->gfx), TAG, "gfx lock failed");

    board->animation = gfx_anim_create(board->display);
    if (board->animation == NULL) {
        gfx_emote_unlock(board->gfx);
        return ESP_ERR_NO_MEM;
    }

    const gfx_anim_src_t source = {
        .type = GFX_ANIM_SRC_TYPE_MEMORY,
        .data = board->animation_data,
        .data_len = board->animation_size,
    };
    esp_err_t err = gfx_anim_set_src_desc(board->animation, &source);
    if (err == ESP_OK) {
        err = gfx_obj_set_pos(board->animation, PET_DEFAULT_X, PET_DEFAULT_Y);
    }
    if (err == ESP_OK) {
        err = gfx_anim_set_segment(board->animation, 0, 0, 30, false);
    }
    if (err == ESP_OK) {
        err = gfx_anim_start(board->animation);
    }
    gfx_emote_unlock(board->gfx);
    ESP_RETURN_ON_ERROR(err, TAG, "EAF decoder init failed");
    ESP_LOGI(TAG, "EAF decoder ready: %u frames, canvas=%dx%d, pos=(%d,%d)",
             PET_TOTAL_FRAMES, PET_FRAME_WIDTH, PET_FRAME_HEIGHT,
             PET_DEFAULT_X, PET_DEFAULT_Y);
    return ESP_OK;
}

esp_err_t pet_board_init(pet_board_t *board)
{
    ESP_RETURN_ON_FALSE(board != NULL, ESP_ERR_INVALID_ARG, TAG, "board is NULL");
    memset(board, 0, sizeof(*board));
    ESP_RETURN_ON_ERROR(init_assets(board), TAG, "assets");
    ESP_RETURN_ON_ERROR(init_panel(board), TAG, "panel");
    ESP_RETURN_ON_ERROR(init_touch(board), TAG, "touch");
    ESP_RETURN_ON_ERROR(init_button(), TAG, "button");
    ESP_RETURN_ON_ERROR(init_graphics(board), TAG, "graphics");
    ESP_RETURN_ON_ERROR(init_animation(board), TAG, "animation");
    return ESP_OK;
}

esp_err_t pet_board_show_frame(pet_board_t *board, int frame_index, int x, int y)
{
    ESP_RETURN_ON_FALSE(board != NULL && board->gfx != NULL && board->animation != NULL,
                        ESP_ERR_INVALID_STATE, TAG, "board not ready");
    ESP_RETURN_ON_FALSE(frame_index >= 0 && frame_index < PET_TOTAL_FRAMES,
                        ESP_ERR_INVALID_ARG, TAG, "frame out of range");

    x = x < 0 ? 0 : x;
    y = y < 0 ? 0 : y;
    x = x > PET_SCREEN_WIDTH - PET_FRAME_WIDTH ? PET_SCREEN_WIDTH - PET_FRAME_WIDTH : x;
    y = y > PET_SCREEN_HEIGHT - PET_FRAME_HEIGHT ? PET_SCREEN_HEIGHT - PET_FRAME_HEIGHT : y;

    ESP_RETURN_ON_ERROR(gfx_emote_lock(board->gfx), TAG, "gfx lock failed");
    /* Redraw from screen origin using a fixed 368x16 DMA strip.  The former
     * y=118 motion band straddled every y=120 EAF 16-line block and was the
     * only display path added between the clean early build and the persistent
     * upper-right green wedge.  Full-screen invalidation also clears both the
     * old and new object positions without a drawable helper object. */
    gfx_disp_refresh_all(board->display);
    esp_err_t err = gfx_anim_stop(board->animation);
    if (err == ESP_OK) {
        err = gfx_obj_set_pos(board->animation, x, y);
    }
    if (err == ESP_OK) {
        err = gfx_anim_set_segment(board->animation, frame_index, frame_index, 30, false);
    }
    if (err == ESP_OK) {
        err = gfx_anim_start(board->animation);
    }
    gfx_emote_unlock(board->gfx);
    return err;
}

esp_err_t pet_board_set_position(pet_board_t *board, int x, int y)
{
    ESP_RETURN_ON_FALSE(board != NULL && board->gfx != NULL &&
                        board->display != NULL && board->animation != NULL,
                        ESP_ERR_INVALID_STATE, TAG, "board not ready");
    x = x < 0 ? 0 : x;
    y = y < 0 ? 0 : y;
    x = x > PET_SCREEN_WIDTH - PET_FRAME_WIDTH ? PET_SCREEN_WIDTH - PET_FRAME_WIDTH : x;
    y = y > PET_SCREEN_HEIGHT - PET_FRAME_HEIGHT ? PET_SCREEN_HEIGHT - PET_FRAME_HEIGHT : y;

    ESP_RETURN_ON_ERROR(gfx_emote_lock(board->gfx), TAG, "gfx lock failed");
    /* Keep motion redraws on the same origin-aligned full-screen strip path as
     * frame changes.  Movement only changes geometry, never frame buffers. */
    gfx_disp_refresh_all(board->display);
    esp_err_t err = gfx_obj_set_pos(board->animation, x, y);
    gfx_emote_unlock(board->gfx);
    return err;
}

esp_err_t pet_board_read_touch(pet_board_t *board, bool *pressed, uint16_t *x, uint16_t *y)
{
    ESP_RETURN_ON_FALSE(board != NULL && board->touch_panel != NULL && pressed != NULL,
                        ESP_ERR_INVALID_ARG, TAG, "touch arguments invalid");
    ESP_RETURN_ON_ERROR(esp_lcd_touch_read_data(board->touch_panel), TAG, "touch read failed");

    esp_lcd_touch_point_data_t point = {0};
    uint8_t point_count = 0;
    ESP_RETURN_ON_ERROR(
        esp_lcd_touch_get_data(board->touch_panel, &point, &point_count, 1),
        TAG,
        "touch coordinate read failed");
    *pressed = point_count > 0;
    if (*pressed) {
        uint16_t point_x = point.x;
        uint16_t point_y = point.y;
        point_x = point_x >= PET_SCREEN_WIDTH ? PET_SCREEN_WIDTH - 1 : point_x;
        point_y = point_y >= PET_SCREEN_HEIGHT ? PET_SCREEN_HEIGHT - 1 : point_y;
        if (x != NULL) {
            *x = point_x;
        }
        if (y != NULL) {
            *y = point_y;
        }
    }
    return ESP_OK;
}

esp_err_t pet_board_read_button(pet_board_t *board, bool *pressed)
{
    ESP_RETURN_ON_FALSE(board != NULL && pressed != NULL,
                        ESP_ERR_INVALID_ARG, TAG, "button arguments invalid");
    *pressed = gpio_get_level(PET_BUTTON_GPIO) == 0;
    return ESP_OK;
}

esp_err_t pet_board_set_brightness(pet_board_t *board, uint8_t percent)
{
    ESP_RETURN_ON_FALSE(board != NULL, ESP_ERR_INVALID_ARG, TAG, "board is NULL");
    percent = percent > 100 ? 100 : percent;
    ESP_RETURN_ON_ERROR(bsp_display_brightness_set(percent), TAG, "brightness set failed");
    board->brightness_percent = percent;
    return ESP_OK;
}

esp_err_t pet_board_set_display_on(pet_board_t *board, bool on)
{
    ESP_RETURN_ON_FALSE(board != NULL && board->panel != NULL,
                        ESP_ERR_INVALID_ARG, TAG, "board is not ready");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(board->panel, on), TAG, "display power failed");
    board->display_on = on;
    return ESP_OK;
}

uint32_t pet_board_width(const pet_board_t *board)
{
    return board && board->display ? gfx_disp_get_hor_res(board->display) : 0;
}

uint32_t pet_board_height(const pet_board_t *board)
{
    return board && board->display ? gfx_disp_get_ver_res(board->display) : 0;
}

size_t pet_board_asset_size(const pet_board_t *board)
{
    return board ? board->animation_size : 0;
}
