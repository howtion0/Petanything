#pragma once

#include "atri_runtime.h"
#include "display/lcd_display.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <atomic>

class Live2DDisplay final : public SpiLcdDisplay {
public:
    Live2DDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                  int width, int height);
    ~Live2DDisplay() override;

    void SetupUI() override;
    void SetDialogueMode(bool enabled) override { dialogue_.store(enabled); }
    void SetMouthLevel(float level) override;
    void SetEmotion(const char* emotion) override { (void)emotion; }

private:
    static void RenderTask(void* arg);
    void RenderLoop();

    lv_obj_t* character_ = nullptr;
    lv_obj_t* screen_test_ = nullptr;
    lv_image_dsc_t frames_[2]{};
    uint16_t* buffers_[2]{};
    TaskHandle_t worker_ = nullptr;
    std::atomic<bool> running_{true};
    std::atomic<bool> dialogue_{false};
    std::atomic<float> mouth_{0.0f};
};
