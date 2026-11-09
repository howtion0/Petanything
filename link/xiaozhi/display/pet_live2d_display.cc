#include "sdkconfig.h"
#ifdef CONFIG_PET_RESOURCE_OTA
#include "pet_resources.h"
#endif
#include "pet_live2d_display.h"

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
constexpr char kTag[] = "PetLive2DDisplay";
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

PetLive2DDisplay::PetLive2DDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel,
        int width, int height, bool mirror_x, bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(io, panel, width, height, 0, 0, mirror_x, mirror_y, swap_xy, 0),
      viewport_(PetViewport::Fit(ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT, width, height)) {
    LvglLock lock(0);
    lv_image_cache_resize(64 * 1024, true);
}

void PetLive2DDisplay::SetupUI() {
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
    lv_image_set_pivot(character_, 0, 0);
    lv_image_set_scale(character_, viewport_.scale);
    lv_obj_set_pos(character_, viewport_.x, viewport_.y);
    lv_obj_set_size(character_, ATRI_DISPLAY_WIDTH, ATRI_DISPLAY_HEIGHT);

    top_bar_ = lv_obj_create(screen);
    lv_obj_set_size(top_bar_, width_, 28);
    StyleOverlay(top_bar_);
    status_label_ = lv_label_create(top_bar_);
    lv_obj_set_width(status_label_, width_ - 100);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_label_set_text(status_label_, "PetAnything");
    notification_label_ = lv_label_create(top_bar_);
    lv_obj_set_width(notification_label_, width_ - 100);
    lv_label_set_long_mode(notification_label_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_add_flag(notification_label_, LV_OBJ_FLAG_HIDDEN);
    network_label_ = lv_label_create(top_bar_);
    mute_label_ = lv_label_create(top_bar_);
    battery_label_ = lv_label_create(top_bar_);
    lv_obj_t* icons[] = {network_label_, mute_label_, battery_label_};
    for (int i = 0; i < 3; ++i) {
        lv_obj_set_style_text_font(icons[i], theme->icon_font()->font(), 0);
        lv_label_set_text(icons[i], "");
        lv_obj_set_pos(icons[i], width_ - 90 + i * 26, 0);
    }

    message_box_ = lv_obj_create(screen);
    lv_obj_set_width(message_box_, width_ - 16);
    lv_obj_set_height(message_box_, LV_SIZE_CONTENT);
    lv_obj_align(message_box_, LV_ALIGN_BOTTOM_MID, 0, -8);
    StyleOverlay(message_box_);
    message_ = lv_label_create(message_box_);
    lv_obj_set_width(message_, width_ - 32);
    lv_label_set_long_mode(message_, LV_LABEL_LONG_WRAP);
    lv_label_set_text(message_, "");
    lv_obj_add_flag(message_box_, LV_OBJ_FLAG_HIDDEN);

    low_battery_popup_ = lv_obj_create(screen);
    lv_obj_set_size(low_battery_popup_, width_ - 16, LV_SIZE_CONTENT);
    lv_obj_center(low_battery_popup_);
    StyleOverlay(low_battery_popup_);
    low_battery_label_ = lv_label_create(low_battery_popup_);
    lv_label_set_text(low_battery_label_, Lang::Strings::BATTERY_NEED_CHARGE);
    lv_obj_add_flag(low_battery_popup_, LV_OBJ_FLAG_HIDDEN);

    // Resource builds measured >=14 KiB unused even through Spine loading and
    // Live2D swaps. Keep 12 KiB (over 6 KiB headroom) and return 8 KiB internal
    // RAM to I2S, which reallocates DMA buffers when reopening a voice session.
#ifdef CONFIG_PET_RESOURCE_OTA
    constexpr unsigned render_stack = 12 * 1024;
#else
    constexpr unsigned render_stack = 20 * 1024;
#endif
    if (xTaskCreatePinnedToCore(RenderTask, "atri_render", render_stack, this, 1, &worker_, 1) !=
        pdPASS) {
        worker_ = nullptr;
        stopped_ = true;
        SetChatMessage("system",
                       "Live2D unavailable: insufficient memory. Voice remains available.");
    }
}

void PetLive2DDisplay::SetDialogueMode(bool enabled) {
    portENTER_CRITICAL(&mouth_mux_);
    mouth_ = 0.0f;
    mouth_tick_ = xTaskGetTickCount();
    portEXIT_CRITICAL(&mouth_mux_);
    dialogue_.store(enabled, std::memory_order_release);
}

void PetLive2DDisplay::SetMouthLevel(float level) {
    portENTER_CRITICAL(&mouth_mux_);
    mouth_ = std::isfinite(level) ? std::clamp(level, 0.0f, 1.0f) : 0.0f;
    mouth_tick_ = xTaskGetTickCount();
    portEXIT_CRITICAL(&mouth_mux_);
}

float PetLive2DDisplay::CurrentMouth() {
    portENTER_CRITICAL(&mouth_mux_);
    const float mouth = mouth_;
    const TickType_t updated = mouth_tick_;
    portEXIT_CRITICAL(&mouth_mux_);
    return xTaskGetTickCount() - updated > pdMS_TO_TICKS(200) ? 0.0f : mouth;
}

void PetLive2DDisplay::SetEmotion(const char*) {
    // Keep original idle actions; dialogue intentionally animates only the mouth.
}

void PetLive2DDisplay::UpdateOverlayVisibility(bool dialogue) {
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

void PetLive2DDisplay::SetStatus(const char* status) {
    LvglDisplay::SetStatus(status);
    LvglLock lock;
    if (lock)
        UpdateOverlayVisibility(dialogue_.load());
}

void PetLive2DDisplay::ShowNotification(const char* notification, int duration_ms) {
    LvglDisplay::ShowNotification(notification, duration_ms);
    LvglLock lock;
    if (lock)
        UpdateOverlayVisibility(dialogue_.load());
}

void PetLive2DDisplay::SetChatMessage(const char* role, const char* content) {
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

void PetLive2DDisplay::ClearChatMessages() { SetChatMessage("system", ""); }

void PetLive2DDisplay::SetTheme(Theme* theme) {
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

void PetLive2DDisplay::RenderTask(void* arg) {
    auto* self = static_cast<PetLive2DDisplay*>(arg);
    self->RenderLoop();
    self->stopped_.store(true, std::memory_order_release);
    vTaskDelete(nullptr);
}

void PetLive2DDisplay::RenderLoop() {
    // The board signals after Application has initialized and started audio.
    // Let audio claim its buffers first without waiting for Wi-Fi to connect.
    while (running_.load() && !audio_ready_.load(std::memory_order_acquire)) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    if (!running_.load())
        return;
#ifdef CONFIG_PET_RESOURCE_OTA
    const bool runtime = pet::Initialize();
#else
    AtriRuntime* runtime = atri_runtime_create();
#endif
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
            
#ifdef CONFIG_PET_RESOURCE_OTA
    pet::Shutdown();
#else
    atri_runtime_destroy(runtime);
#endif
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
        AtriInput input = input_ ? input_() : AtriInput{};
        input.touch.pressed = input.touch.pressed &&
            viewport_.ToLogical(input.touch.x, input.touch.y, input.touch.x, input.touch.y);
#ifdef CONFIG_PET_RESOURCE_OTA
        pet::StartHttpServer();
        if (const char* notice = pet::ProcessUpdates()) ShowNotification(notice);
        if (!pet::Render(buffers[back], &input, dialogue, CurrentMouth())) {
#else
        if (!atri_runtime_render(runtime, buffers[back], &input, dialogue, CurrentMouth())) {
#endif
            ESP_LOGE(kTag, "Character render failed");
            ShowNotification("Live2D renderer stopped", 10000);
            break;
        }
        {
            // The stock LVGL configuration has one synchronous software draw task.
            // Its lock waits for any previous refresh to finish. Once src changes,
            // LVGL cannot read the old buffer again; only that old buffer is reused.
            // DMA reads the LVGL port draw buffer, never either character frame.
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
            ESP_LOGI(kTag, "frames=%lu render_avg=%lums internal=%u psram=%u stack_hwm=%u dma_free=%u dma_largest=%u",
                     static_cast<unsigned long>(frame_count),
                     static_cast<unsigned long>(render_time / 30000),
                     static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
                     static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
                     static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),
                     static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)),
                     static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)));
            render_time = 0;
        }
        // Preserve the original idle cadence; always yield to audio/Wi-Fi.
        const TickType_t elapsed = xTaskGetTickCount() - started;
#ifdef CONFIG_PET_RESOURCE_OTA
        const TickType_t interval = pdMS_TO_TICKS(pet::FrameIntervalMs());
#else
        const TickType_t interval = pdMS_TO_TICKS(dialogue ? 100 : 180);
#endif
        vTaskDelay(std::max(pdMS_TO_TICKS(12), elapsed < interval ? interval - elapsed : 0));
    }
    {
        LvglLock lock(0);
        lv_image_set_src(character_, nullptr);
    }
    heap_caps_free(buffers[0]);
    heap_caps_free(buffers[1]);
    
#ifdef CONFIG_PET_RESOURCE_OTA
    pet::Shutdown();
#else
    atri_runtime_destroy(runtime);
#endif
}

PetLive2DDisplay::~PetLive2DDisplay() {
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
        lvgl_port_remove_disp(display_);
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
}
