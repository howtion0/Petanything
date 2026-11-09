#include "live2d_display.h"

#include "application.h"
#include "assets/lang_config.h"
#include "lvgl_theme.h"

#include <esp_heap_caps.h>
#include <esp_lcd_panel_ops.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <esp_timer.h>
#include <src/misc/cache/lv_cache.h>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
constexpr char kTag[] = "Live2DDisplay";
constexpr size_t kStripPixels = ATRI_DISPLAY_WIDTH * 16;
constexpr size_t kFrameBytes = ATRI_FRAME_PIXELS * sizeof(uint16_t);

class LvglLock {
public:
    explicit LvglLock(uint32_t timeout_ms = 1000) : locked_(lvgl_port_lock(timeout_ms)) {}
    ~LvglLock() {
        if (locked_)
            lvgl_port_unlock();
    }
    explicit operator bool() const { return locked_; }
    LvglLock(const LvglLock&) = delete;
    LvglLock& operator=(const LvglLock&) = delete;

private:
    bool locked_;
};

void StyleOverlay(lv_obj_t* object) {
    lv_obj_set_style_bg_color(object, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_70, 0);
    lv_obj_set_style_text_color(object, lv_color_white(), 0);
    lv_obj_set_style_border_width(object, 0, 0);
    lv_obj_set_style_radius(object, 0, 0);
    lv_obj_set_style_pad_all(object, 6, 0);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
}
}  // namespace

Live2DDisplay::Live2DDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel)
    : LcdDisplay(io, panel, ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT) {
    lv_init();
    // Raw RGB565 character frames do not need the stock 2 MiB PNG cache.
    lv_image_cache_resize(64 * 1024, true);
    lvgl_port_cfg_t cfg = ESP_LVGL_PORT_INIT_CONFIG();
    cfg.task_priority = 1;
    // Match the original V1 split: render on core 1, low-priority display on 0.
    // Audio input has priority 8 and can preempt this display task immediately.
    cfg.task_affinity = 0;
    ESP_ERROR_CHECK(lvgl_port_init(&cfg));

    transfer_done_ = xSemaphoreCreateBinary();
    draw_strip_ = static_cast<uint16_t*>(
        heap_caps_malloc(kStripPixels * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    transfer_strip_ = static_cast<uint16_t*>(
        heap_caps_malloc(kStripPixels * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
    ESP_ERROR_CHECK(transfer_done_ && draw_strip_ && transfer_strip_ ? ESP_OK : ESP_ERR_NO_MEM);

    LvglLock lock;
    ESP_ERROR_CHECK(lock ? ESP_OK : ESP_ERR_TIMEOUT);
    display_ = lv_display_create(ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT);
    ESP_ERROR_CHECK(display_ ? ESP_OK : ESP_ERR_NO_MEM);
    lv_display_set_color_format(display_, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display_, draw_strip_, nullptr, kStripPixels * sizeof(uint16_t),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(display_, this);
    lv_display_set_flush_cb(display_, Flush);
    // This display owns its rotation/flush instead of lvgl_port_add_disp, so it
    // must also register the port's normal wake-up path for invalidated areas.
    const auto wake = [](lv_event_t*) { lvgl_port_task_wake(LVGL_PORT_EVENT_DISPLAY, nullptr); };
    lv_display_add_event_cb(display_, wake, LV_EVENT_INVALIDATE_AREA, nullptr);
    lv_display_add_event_cb(display_, wake, LV_EVENT_REFR_REQUEST, nullptr);
    esp_lcd_panel_io_callbacks_t callbacks{};
    callbacks.on_color_trans_done = TransferDone;
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(panel_io_, &callbacks, this));
}

bool Live2DDisplay::TransferDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*,
                                 void* context) {
    auto* self = static_cast<Live2DDisplay*>(context);
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(self->transfer_done_, &wake);
    return wake == pdTRUE;
}

void Live2DDisplay::Flush(lv_display_t* display, const lv_area_t* area, uint8_t* pixels) {
    auto* self = static_cast<Live2DDisplay*>(lv_display_get_user_data(display));
    const int width = area->x2 - area->x1 + 1;
    const int height = area->y2 - area->y1 + 1;
    if (self->panel_failed_ || width <= 0 || height <= 0 ||
        static_cast<size_t>(width * height) > kStripPixels) {
        lv_display_flush_ready(display);
        return;
    }

    const auto* source = reinterpret_cast<const uint16_t*>(pixels);
    const size_t source_stride = lv_draw_buf_width_to_stride(width, LV_COLOR_FORMAT_RGB565) / 2;
    // Keep the original V1 landscape orientation exactly:
    // physical[py][px] = logical[px][447 - py].
    // The SH8601 remains in native 368x448 mode; no unsupported swap_xy call.
    for (int py = 0; py < width; ++py) {
        for (int px = 0; px < height; ++px) {
            const uint16_t color = source[px * source_stride + width - 1 - py];
            self->transfer_strip_[py * height + px] = (color >> 8) | (color << 8);
        }
    }
    const esp_err_t result = esp_lcd_panel_draw_bitmap(
        self->panel_, area->y1, ATRI_DISPLAY_WIDTH - 1 - area->x2, area->y2 + 1,
        ATRI_DISPLAY_WIDTH - area->x1, self->transfer_strip_);
    if (result != ESP_OK || xSemaphoreTake(self->transfer_done_, pdMS_TO_TICKS(1000)) != pdTRUE) {
        // Keep voice alive after a panel fault. Do not reuse an in-flight DMA buffer.
        self->panel_failed_ = true;
        ESP_LOGE(kTag, "Panel transfer failed (%s); display disabled", esp_err_to_name(result));
    }
    lv_display_flush_ready(display);
}

void Live2DDisplay::SetupUI() {
    if (setup_ui_called_)
        return;
    LvglLock lock;
    if (!lock)
        return;
    Display::SetupUI();
    auto* theme = static_cast<LvglTheme*>(current_theme_);
    auto* screen = lv_display_get_screen_active(display_);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_text_font(screen, theme->text_font()->font(), 0);
    lv_obj_set_style_text_color(screen, lv_color_white(), 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    character_ = lv_image_create(screen);
    lv_obj_set_pos(character_, 0, 0);
    lv_obj_set_size(character_, ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT);

    top_bar_ = lv_obj_create(screen);
    lv_obj_set_size(top_bar_, ATRI_DISPLAY_WIDTH, 32);
    StyleOverlay(top_bar_);
    status_label_ = lv_label_create(top_bar_);
    lv_obj_set_width(status_label_, 316);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_label_set_text(status_label_, "ATRI");
    notification_label_ = lv_label_create(top_bar_);
    lv_obj_set_width(notification_label_, 316);
    lv_label_set_long_mode(notification_label_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_add_flag(notification_label_, LV_OBJ_FLAG_HIDDEN);
    network_label_ = lv_label_create(top_bar_);
    mute_label_ = lv_label_create(top_bar_);
    battery_label_ = lv_label_create(top_bar_);
    lv_obj_t* icons[] = {network_label_, mute_label_, battery_label_};
    for (int i = 0; i < 3; ++i) {
        lv_obj_set_style_text_font(icons[i], theme->icon_font()->font(), 0);
        lv_label_set_text(icons[i], "");
        lv_obj_set_pos(icons[i], 330 + i * 32, 0);
    }

    message_box_ = lv_obj_create(screen);
    lv_obj_set_width(message_box_, ATRI_DISPLAY_WIDTH - 16);
    lv_obj_set_height(message_box_, LV_SIZE_CONTENT);
    lv_obj_align(message_box_, LV_ALIGN_BOTTOM_MID, 0, -8);
    StyleOverlay(message_box_);
    message_ = lv_label_create(message_box_);
    lv_obj_set_width(message_, ATRI_DISPLAY_WIDTH - 32);
    lv_label_set_long_mode(message_, LV_LABEL_LONG_WRAP);
    lv_label_set_text(message_, "");
    lv_obj_add_flag(message_box_, LV_OBJ_FLAG_HIDDEN);

    low_battery_popup_ = lv_obj_create(screen);
    lv_obj_set_size(low_battery_popup_, 320, LV_SIZE_CONTENT);
    lv_obj_center(low_battery_popup_);
    StyleOverlay(low_battery_popup_);
    low_battery_label_ = lv_label_create(low_battery_popup_);
    lv_label_set_text(low_battery_label_, Lang::Strings::BATTERY_NEED_CHARGE);
    lv_obj_add_flag(low_battery_popup_, LV_OBJ_FLAG_HIDDEN);

    if (xTaskCreatePinnedToCore(RenderTask, "atri_render", 20 * 1024, this, 1, &worker_, 1) !=
        pdPASS) {
        worker_ = nullptr;
        stopped_ = true;
        SetChatMessage("system",
                       "Live2D unavailable: insufficient memory. Voice remains available.");
    }
}

void Live2DDisplay::SetDialogueMode(bool enabled) {
    portENTER_CRITICAL(&mouth_mux_);
    mouth_ = 0.0f;
    mouth_tick_ = xTaskGetTickCount();
    portEXIT_CRITICAL(&mouth_mux_);
    dialogue_.store(enabled, std::memory_order_release);
}

void Live2DDisplay::SetMouthLevel(float level) {
    portENTER_CRITICAL(&mouth_mux_);
    mouth_ = std::isfinite(level) ? std::clamp(level, 0.0f, 1.0f) : 0.0f;
    mouth_tick_ = xTaskGetTickCount();
    portEXIT_CRITICAL(&mouth_mux_);
}

float Live2DDisplay::CurrentMouth() {
    portENTER_CRITICAL(&mouth_mux_);
    const float mouth = mouth_;
    const TickType_t updated = mouth_tick_;
    portEXIT_CRITICAL(&mouth_mux_);
    return xTaskGetTickCount() - updated > pdMS_TO_TICKS(200) ? 0.0f : mouth;
}

void Live2DDisplay::SetEmotion(const char*) {
    // Keep original idle actions; dialogue intentionally animates only the mouth.
}

void Live2DDisplay::UpdateOverlayVisibility(bool dialogue) {
    if (!top_bar_ || !message_box_)
        return;
    const bool show = dialogue || Application::GetInstance().GetDeviceState() != kDeviceStateIdle ||
                      !lv_obj_has_flag(notification_label_, LV_OBJ_FLAG_HIDDEN) ||
                      !lv_obj_has_flag(message_box_, LV_OBJ_FLAG_HIDDEN);
    if (show) {
        lv_obj_remove_flag(top_bar_, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(top_bar_, LV_OBJ_FLAG_HIDDEN);
    }
}

void Live2DDisplay::SetStatus(const char* status) {
    LvglDisplay::SetStatus(status);
    LvglLock lock;
    if (lock)
        UpdateOverlayVisibility(dialogue_.load());
}

void Live2DDisplay::ShowNotification(const char* notification, int duration_ms) {
    LvglDisplay::ShowNotification(notification, duration_ms);
    LvglLock lock;
    if (lock)
        UpdateOverlayVisibility(dialogue_.load());
}

void Live2DDisplay::SetChatMessage(const char* role, const char* content) {
    LvglLock lock;
    if (!lock || !message_)
        return;
    // System messages include the Wi-Fi AP/URL, activation code and failures.
    // Idle chat text must not cover the character after leaving dialogue.
    const bool system = role && std::strcmp(role, "system") == 0;
    const bool show = content && *content && (system || dialogue_.load());
    lv_label_set_text(message_, show ? content : "");
    if (show) {
        lv_obj_remove_flag(message_box_, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(message_box_, LV_OBJ_FLAG_HIDDEN);
    }
    UpdateOverlayVisibility(dialogue_.load());
}

void Live2DDisplay::ClearChatMessages() { SetChatMessage("system", ""); }

void Live2DDisplay::SetTheme(Theme* theme) {
    LvglLock lock;
    if (!lock)
        return;
    Display::SetTheme(theme);
    if (setup_ui_called_) {
        auto* lv_theme = static_cast<LvglTheme*>(theme);
        lv_obj_set_style_text_font(lv_display_get_screen_active(display_),
                                   lv_theme->text_font()->font(), 0);
    }
}

void Live2DDisplay::RenderTask(void* arg) {
    auto* self = static_cast<Live2DDisplay*>(arg);
    self->RenderLoop();
    self->stopped_.store(true, std::memory_order_release);
    vTaskDelete(nullptr);
}

void Live2DDisplay::RenderLoop() {
    // The board signals after Application has initialized and started audio.
    // Let audio claim its buffers first without waiting for Wi-Fi to connect.
    while (running_.load() && !audio_ready_.load(std::memory_order_acquire)) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    if (!running_.load())
        return;
    AtriRuntime* runtime = atri_runtime_create();
    if (!runtime) {
        ESP_LOGE(kTag, "Model load failed; system UI and voice remain available");
        ShowNotification("Live2D load failed", 10000);
        return;
    }
    uint16_t* buffers[2]{};
    for (int i = 0; i < 2; ++i) {
        buffers[i] = static_cast<uint16_t*>(heap_caps_calloc(ATRI_FRAME_PIXELS, sizeof(uint16_t),
                                                             MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!buffers[i]) {
            heap_caps_free(buffers[0]);
            atri_runtime_destroy(runtime);
            ShowNotification("Live2D frame allocation failed", 10000);
            return;
        }
        frames_[i].header.magic = LV_IMAGE_HEADER_MAGIC;
        frames_[i].header.cf = LV_COLOR_FORMAT_RGB565;
        frames_[i].header.w = ATRI_DISPLAY_WIDTH;
        frames_[i].header.h = ATRI_DISPLAY_HEIGHT;
        frames_[i].header.stride = ATRI_DISPLAY_WIDTH * sizeof(uint16_t);
        frames_[i].data_size = kFrameBytes;
        frames_[i].data = reinterpret_cast<uint8_t*>(buffers[i]);
    }

    int back = 0;
    uint32_t frame_count = 0;
    int64_t render_time = 0;
    while (running_.load(std::memory_order_acquire)) {
        const TickType_t started = xTaskGetTickCount();
        const int64_t render_started = esp_timer_get_time();
        const bool dialogue = dialogue_.load(std::memory_order_acquire);
        const AtriInput input = input_ ? input_->Snapshot() : AtriInput{};
        if (!atri_runtime_render(runtime, buffers[back], &input, dialogue, CurrentMouth())) {
            ESP_LOGE(kTag, "Character render failed");
            ShowNotification("Live2D renderer stopped", 10000);
            break;
        }
        {
            // The stock LVGL configuration has one synchronous software draw task.
            // Its lock waits for any previous refresh to finish. Once src changes,
            // LVGL cannot read the old buffer again; only that old buffer is reused.
            // DMA reads the separate transfer strip, never either character frame.
            LvglLock lock;
            if (lock && dialogue == dialogue_.load(std::memory_order_acquire)) {
                lv_image_set_src(character_, &frames_[back]);
                lv_obj_invalidate(character_);
                UpdateOverlayVisibility(dialogue);
                back ^= 1;
            }
        }
        render_time += esp_timer_get_time() - render_started;
        if (++frame_count % 30 == 0) {
            ESP_LOGI(kTag, "frames=%lu render_avg=%lums internal=%u psram=%u stack_hwm=%u",
                     static_cast<unsigned long>(frame_count),
                     static_cast<unsigned long>(render_time / 30000),
                     static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
                     static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
                     static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
            render_time = 0;
        }
        // Preserve the original idle cadence; always yield to audio/Wi-Fi.
        const TickType_t elapsed = xTaskGetTickCount() - started;
        const TickType_t interval = pdMS_TO_TICKS(dialogue ? 100 : 180);
        vTaskDelay(std::max(pdMS_TO_TICKS(12), elapsed < interval ? interval - elapsed : 0));
    }
    {
        LvglLock lock(0);
        lv_image_set_src(character_, nullptr);
    }
    heap_caps_free(buffers[0]);
    heap_caps_free(buffers[1]);
    atri_runtime_destroy(runtime);
}

Live2DDisplay::~Live2DDisplay() {
    running_.store(false, std::memory_order_release);
    while (worker_ && !stopped_.load(std::memory_order_acquire)) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (notification_timer_) {
        esp_timer_stop(notification_timer_);
        esp_timer_delete(notification_timer_);
        notification_timer_ = nullptr;
    }
    if (preview_timer_) {
        esp_timer_stop(preview_timer_);
        esp_timer_delete(preview_timer_);
        preview_timer_ = nullptr;
    }
    LvglLock lock(0);
    if (display_) {
        lv_display_delete(display_);
        display_ = nullptr;
    }
    // LVGL deleted the complete custom screen tree; base destructors must not
    // delete those children again.
    top_bar_ = nullptr;
    network_label_ = nullptr;
    notification_label_ = nullptr;
    status_label_ = nullptr;
    mute_label_ = nullptr;
    battery_label_ = nullptr;
    low_battery_popup_ = nullptr;
    low_battery_label_ = nullptr;
    if (panel_) {
        esp_lcd_panel_del(panel_);
        panel_ = nullptr;
    }
    if (panel_io_) {
        esp_lcd_panel_io_del(panel_io_);
        panel_io_ = nullptr;
    }
    heap_caps_free(draw_strip_);
    heap_caps_free(transfer_strip_);
    vSemaphoreDelete(transfer_done_);
}
