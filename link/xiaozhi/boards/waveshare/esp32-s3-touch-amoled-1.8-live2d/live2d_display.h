#pragma once

#include "display/lcd_display.h"
#include "live2d_input.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <atomic>

class Live2DDisplay : public LcdDisplay {
public:
    Live2DDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel);
    ~Live2DDisplay() override;
    void SetupUI() override;
    void SetInput(Live2DInput* input) { input_ = input; }
    void NotifyAudioReady() { audio_ready_.store(true, std::memory_order_release); }
    void SetDialogueMode(bool enabled) override;
    void SetMouthLevel(float level) override;
    void SetEmotion(const char* emotion) override;
    void SetStatus(const char* status) override;
    void ShowNotification(const char* notification, int duration_ms = 3000) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;
    void SetTheme(Theme* theme) override;
    void SetPowerSaveMode(bool on) override {}
    void SetPreviewImage(std::unique_ptr<LvglImage> image) override {}

private:
    static void RenderTask(void* arg);
    static void Flush(lv_display_t* display, const lv_area_t* area, uint8_t* pixels);
    static bool TransferDone(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t* event,
                             void* context);
    void RenderLoop();
    float CurrentMouth();
    void UpdateOverlayVisibility(bool dialogue);

    Live2DInput* input_ = nullptr;
    lv_obj_t* character_ = nullptr;
    lv_obj_t* message_box_ = nullptr;
    lv_obj_t* message_ = nullptr;
    lv_image_dsc_t frames_[2]{};
    uint16_t* draw_strip_ = nullptr;
    uint16_t* transfer_strip_ = nullptr;
    SemaphoreHandle_t transfer_done_ = nullptr;
    TaskHandle_t worker_ = nullptr;
    std::atomic<bool> running_{true};
    std::atomic<bool> stopped_{false};
    std::atomic<bool> audio_ready_{false};
    std::atomic<bool> dialogue_{false};
    portMUX_TYPE mouth_mux_ = portMUX_INITIALIZER_UNLOCKED;
    float mouth_ = 0.0f;
    TickType_t mouth_tick_ = 0;
    bool panel_failed_ = false;
};
