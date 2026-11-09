#include "live2d_display.h"

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <esp_timer.h>

#include <algorithm>
#include <cmath>

namespace {
constexpr char kTag[] = "Live2DDisplay";
constexpr int kImageX = (480 - ATRI_DISPLAY_WIDTH) / 2;
constexpr int kImageY = (320 - ATRI_DISPLAY_HEIGHT) / 2;
constexpr size_t kFrameBytes = ATRI_FRAME_PIXELS * sizeof(uint16_t);
}

Live2DDisplay::Live2DDisplay(esp_lcd_panel_io_handle_t panel_io,
                             esp_lcd_panel_handle_t panel, int width, int height)
    : SpiLcdDisplay(panel_io, panel, width, height, 0, 0, false, false, false) {}

void Live2DDisplay::SetupUI() {
    if (setup_ui_called_) {
        return;
    }
    LcdDisplay::SetupUI();
    if (!lvgl_port_lock(1000)) {
        ESP_LOGE(kTag, "LVGL lock failed while creating Live2D image");
        return;
    }
    character_ = lv_image_create(lv_screen_active());
    lv_obj_set_size(character_, ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT);
    lv_obj_set_pos(character_, kImageX, kImageY);
    lv_obj_set_style_bg_opa(character_, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(character_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_move_to_index(character_, 1);
    // Keep a deliberately bright test frame on top for a few seconds after
    // boot. This separates a dead backlight/panel from a black UI background.
    screen_test_ = lv_obj_create(lv_screen_active());
    lv_obj_set_size(screen_test_, width_, height_);
    lv_obj_set_pos(screen_test_, 0, 0);
    lv_obj_set_style_bg_color(screen_test_, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(screen_test_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(screen_test_, 0, 0);
    lv_obj_set_style_pad_all(screen_test_, 0, 0);
    lvgl_port_unlock();

    if (xTaskCreatePinnedToCore(RenderTask, "atri_render", 16 * 1024, this, 2, &worker_, 1) !=
        pdPASS) {
        ESP_LOGE(kTag, "Could not create ATRI render task");
        return;
    }
    ESP_LOGI(kTag, "ATRI Live2D renderer started at %dx%d centered on %dx%d SPI LCD",
             ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT, width_, height_);
}

void Live2DDisplay::SetMouthLevel(float level) {
    mouth_.store(std::isfinite(level) ? std::clamp(level, 0.0f, 1.0f) : 0.0f,
                 std::memory_order_release);
}

void Live2DDisplay::RenderTask(void* arg) {
    static_cast<Live2DDisplay*>(arg)->RenderLoop();
    vTaskDelete(nullptr);
}

void Live2DDisplay::RenderLoop() {
    AtriRuntime* runtime = atri_runtime_create();
    if (!runtime) {
        ESP_LOGE(kTag, "ATRI runtime creation failed");
        return;
    }

    for (int i = 0; i < 2; ++i) {
        buffers_[i] = static_cast<uint16_t*>(
            heap_caps_malloc(kFrameBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!buffers_[i]) {
            ESP_LOGE(kTag, "ATRI frame buffer allocation failed (%d)", i);
            heap_caps_free(buffers_[0]);
            atri_runtime_destroy(runtime);
            return;
        }
        frames_[i].header.magic = LV_IMAGE_HEADER_MAGIC;
        frames_[i].header.cf = LV_COLOR_FORMAT_RGB565;
        frames_[i].header.w = ATRI_DISPLAY_WIDTH;
        frames_[i].header.h = ATRI_DISPLAY_HEIGHT;
        frames_[i].header.stride = ATRI_DISPLAY_WIDTH * sizeof(uint16_t);
        frames_[i].data_size = kFrameBytes;
        frames_[i].data = reinterpret_cast<const uint8_t*>(buffers_[i]);
    }

    AtriInput input{};
    int back = 0;
    uint32_t frame_count = 0;
    int64_t render_us = 0;
    const int64_t test_until = esp_timer_get_time() + 5000000;
    while (running_.load(std::memory_order_acquire)) {
        if (screen_test_ && esp_timer_get_time() >= test_until) {
            if (lvgl_port_lock(1000)) {
                if (screen_test_) {
                    lv_obj_del(screen_test_);
                    screen_test_ = nullptr;
                }
                lvgl_port_unlock();
            }
        }
        const int64_t start = esp_timer_get_time();
        if (!atri_runtime_render(runtime, buffers_[back], &input,
                                 dialogue_.load(std::memory_order_acquire),
                                 mouth_.load(std::memory_order_acquire))) {
            ESP_LOGE(kTag, "ATRI frame render failed");
            break;
        }
        if (lvgl_port_lock(1000)) {
            if (character_) {
                lv_image_set_src(character_, &frames_[back]);
                lv_obj_invalidate(character_);
            }
            lvgl_port_unlock();
        }
        back ^= 1;
        render_us += esp_timer_get_time() - start;
        if (++frame_count % 30 == 0) {
            ESP_LOGI(kTag, "frames=%lu render_avg=%lums psram=%u",
                     static_cast<unsigned long>(frame_count),
                     static_cast<unsigned long>(render_us / 30000),
                     static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
            render_us = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(33));
    }

    if (lvgl_port_lock(100)) {
        if (character_) {
            lv_image_set_src(character_, nullptr);
        }
        lvgl_port_unlock();
    }
    heap_caps_free(buffers_[0]);
    heap_caps_free(buffers_[1]);
    buffers_[0] = buffers_[1] = nullptr;
    atri_runtime_destroy(runtime);
}

Live2DDisplay::~Live2DDisplay() {
    running_.store(false, std::memory_order_release);
    if (worker_) {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
