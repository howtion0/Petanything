#include "application.h"
#include "button.h"
#include "codecs/no_audio_codec.h"
#include "codecs/es8389_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "live2d_display.h"
#include "wifi_board.h"

#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include "esp_lcd_st7796.h"
#include <esp_lcd_touch_ft5x06.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <driver/spi_master.h>

#define TAG "Esp32S31CbV11Live2d"

class Esp32S31CbV11Live2d : public WifiBoard {
private:
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    Display* display_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    Button boot_button_;

    void InitializeI2c() {
        const i2c_master_bus_config_t cfg = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,
            .scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags = {.enable_internal_pullup = 1},
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &i2c_bus_));
    }

    void InitializeButton() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
            } else {
                app.ToggleChatState();
            }
        });
    }

    void InitializeDisplay() {
        const gpio_config_t early_bl_cfg = {
            .pin_bit_mask = 1ULL << LCD_BACKLIGHT_GPIO,
            .mode = GPIO_MODE_OUTPUT,
        };
        ESP_ERROR_CHECK(gpio_config(&early_bl_cfg));
        ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT_GPIO, 1));

        spi_bus_config_t bus = {};
        bus.sclk_io_num = LCD_SPI_SCLK;
        bus.mosi_io_num = LCD_SPI_MOSI;
        bus.miso_io_num = LCD_SPI_MISO;
        bus.quadwp_io_num = GPIO_NUM_NC;
        bus.quadhd_io_num = GPIO_NUM_NC;
        bus.max_transfer_sz = DISPLAY_WIDTH * 50 * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO));

        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_io_spi_config_t io_cfg = {};
        io_cfg.cs_gpio_num = LCD_SPI_CS;
        io_cfg.dc_gpio_num = LCD_SPI_DC;
        io_cfg.spi_mode = 0;
        // Bring-up speed first; raise only after a stable color-bar test.
        io_cfg.pclk_hz = 10 * 1000 * 1000;
        io_cfg.trans_queue_depth = 10;
        io_cfg.lcd_cmd_bits = 8;
        io_cfg.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(LCD_SPI_HOST, &io_cfg, &panel_io));

        esp_lcd_panel_dev_config_t panel_cfg = {};
        panel_cfg.reset_gpio_num = LCD_RESET_GPIO;
        panel_cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
        panel_cfg.bits_per_pixel = 16;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(panel_io, &panel_cfg, &panel_));
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel_));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_, true));
        // The module's glass is mounted 90 degrees from the controller's
        // native address space. Keep the application at 480x320 landscape.
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel_, true));
        // Keep native orientation during first bring-up; rotation is added after
        // a stable color-bar test.

        ESP_LOGI(TAG, "ST7796U SPI LCD initialized: %dx%d, 10MHz, backlight GPIO%d",
                 DISPLAY_WIDTH, DISPLAY_HEIGHT, LCD_BACKLIGHT_GPIO);
    }

    void InitializeTouch() {
        const gpio_config_t reset_cfg = {
            .pin_bit_mask = 1ULL << TOUCH_RESET_GPIO,
            .mode = GPIO_MODE_OUTPUT,
        };
        ESP_ERROR_CHECK(gpio_config(&reset_cfg));
        ESP_ERROR_CHECK(gpio_set_level(TOUCH_RESET_GPIO, 0));
        vTaskDelay(pdMS_TO_TICKS(10));
        ESP_ERROR_CHECK(gpio_set_level(TOUCH_RESET_GPIO, 1));
        vTaskDelay(pdMS_TO_TICKS(100));

        esp_lcd_panel_io_handle_t io = nullptr;
        const esp_lcd_panel_io_i2c_config_t io_cfg = {
            .dev_addr = TOUCH_I2C_ADDR,
            .scl_speed_hz = 400 * 1000,
            .control_phase_bytes = 1,
            .dc_bit_offset = 0,
            .lcd_cmd_bits = 8,
            .flags = {.disable_control_phase = 1},
        };
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(i2c_bus_, &io_cfg, &io));

        esp_lcd_touch_handle_t touch = nullptr;
        const esp_lcd_touch_config_t touch_cfg = {
            .x_max = DISPLAY_WIDTH - 1,
            .y_max = DISPLAY_HEIGHT - 1,
            .rst_gpio_num = TOUCH_RESET_GPIO,
            .int_gpio_num = TOUCH_INT_GPIO,
            .levels = {.reset = 0, .interrupt = 0},
        };
        ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_ft5x06(io, &touch_cfg, &touch));
        const lvgl_port_touch_cfg_t lv_touch_cfg = {
            .disp = lv_display_get_default(),
            .handle = touch,
        };
        lvgl_port_add_touch(&lv_touch_cfg);
        ESP_LOGI(TAG, "FT6336U-compatible touch initialized at 0x%02x", TOUCH_I2C_ADDR);
    }

public:
    Esp32S31CbV11Live2d() : boot_button_(BOOT_BUTTON_GPIO) {
        ESP_LOGI(TAG, "board bring-up: LCD first");
        InitializeDisplay();
        display_ = new Live2DDisplay(nullptr, panel_, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        InitializeButton();
        ESP_LOGI(TAG, "board bring-up: Live2D display ready; touch deferred");
    }

    AudioCodec* GetAudioCodec() override {
#if SCREEN_BRINGUP_ONLY
        static NoAudioCodec codec;
        return &codec;
#else
        static Es8389AudioCodec codec(
            i2c_bus_, I2C_NUM_0, AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS,
            AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN, AUDIO_CODEC_PA_PIN,
            AUDIO_CODEC_ES8389_ADDR, AUDIO_CODEC_USE_MCLK,
            AUDIO_INPUT_CHANNELS, AUDIO_OUTPUT_CHANNELS);
        return &codec;
#endif
    }

    Display* GetDisplay() override { return display_; }
};

DECLARE_BOARD(Esp32S31CbV11Live2d);
