#include "sdkconfig.h"
#ifdef CONFIG_PET_RESOURCE_OTA
#include "pet_resources.h"
#endif
#include "config.h"
#include "box3_input.h"
#ifdef CONFIG_PET_AIRPODS_DEMO
#include "airpods_demo.h"
#endif
#include "wifi_board.h"
#include "button.h"
#include "application.h"
#include "audio/codecs/box_audio_codec.h"
#include "display/pet_live2d_display.h"
#include <driver/i2c_master.h>
#include <driver/spi_master.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_log.h>
#include <mutex>
#include <algorithm>

namespace {
constexpr char kTag[] = "PetBox3";

// AW9523B has direction at 0x04, unlike TCA95xx (0x06).
class Aw9523 {
    i2c_master_dev_handle_t device_ = nullptr;
    std::mutex mutex_;
    uint16_t output_ = kPowerOutputs | kTouchReset | kBacklight;
    void Write(uint8_t reg, uint16_t value) {
        const uint8_t bytes[] = {reg, uint8_t(value), uint8_t(value >> 8)};
        ESP_ERROR_CHECK(i2c_master_transmit(device_, bytes, sizeof(bytes), 100));
    }
public:
    void Init(i2c_master_bus_handle_t bus) {
        i2c_device_config_t config{};
        config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        config.device_address = 0x59;
        config.scl_speed_hz = 400000;
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &config, &device_));
        uint8_t reg = 0x10, id = 0;
        ESP_ERROR_CHECK(i2c_master_transmit_receive(device_, &reg, 1, &id, 1, 100));
        ESP_LOGI(kTag, "AW9523B ID=0x%02x", id);
        ESP_ERROR_CHECK(id == 0x23 ? ESP_OK : ESP_ERR_NOT_SUPPORTED);
        Write(0x12, 0xffff);  // GPIO, not constant-current LED mode.
        const uint8_t push_pull[] = {0x11, 0x10};
        ESP_ERROR_CHECK(i2c_master_transmit(device_, push_pull, sizeof(push_pull), 100));
        Write(0x02, output_); // Output values before enabling directions.
        Write(0x04, uint16_t(~kOutputMask));
        Write(0x06, 0xffff); // Polled inputs; disable interrupts.
        uint8_t direction[2]{};
        reg = 0x04;
        ESP_ERROR_CHECK(i2c_master_transmit_receive(device_, &reg, 1, direction, 2, 100));
        ESP_ERROR_CHECK((direction[0] | (direction[1] << 8)) == uint16_t(~kOutputMask)
                            ? ESP_OK : ESP_ERR_INVALID_RESPONSE);
        ESP_LOGI(kTag, "AW9523B directions verified; charge/external pins remain inputs");
    }
    void Set(uint16_t mask, bool high) {
        std::lock_guard<std::mutex> lock(mutex_);
        const uint16_t next = high ? output_ | mask : output_ & ~mask;
        if (next != output_) { Write(0x02, next); output_ = next; }
    }
    bool Read(uint16_t& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        const uint8_t reg = 0;
        uint8_t bytes[2]{};
        if (i2c_master_transmit_receive(device_, &reg, 1, bytes, 2, 30) != ESP_OK)
            return false;
        value = bytes[0] | (bytes[1] << 8);
        return true;
    }
};

class BoxBacklight : public Backlight {
    Aw9523& io_;
    void SetBrightnessImpl(uint8_t brightness) override { io_.Set(kBacklight, brightness == 0); }
public:
    explicit BoxBacklight(Aw9523& io) : io_(io) {}
};
} // namespace

class PetBox3 : public WifiBoard {
    i2c_master_bus_handle_t bus_ = nullptr;
    i2c_master_dev_handle_t touch_ = nullptr;
#ifdef CONFIG_PET_RESOURCE_OTA
    i2c_master_dev_handle_t accel_ = nullptr;
    void InitAcceleration() {
        // Alientek SC7A20H example: WHO_AM_I 0x11, 100Hz, +/-2g, BDU/HR.
        // Reuse this board's I2C bus; do not create a second BSP or fake gyro.
        for(uint8_t address: {uint8_t(0x19),uint8_t(0x18)}) {
            if(i2c_master_probe(bus_,address,30)!=ESP_OK)continue;
            i2c_device_config_t cfg{};cfg.dev_addr_length=I2C_ADDR_BIT_LEN_7;
            cfg.device_address=address;cfg.scl_speed_hz=400000;
            if(i2c_master_bus_add_device(bus_,&cfg,&accel_)!=ESP_OK)continue;
            uint8_t reg=0x0f,id=0;
            bool ok=i2c_master_transmit_receive(accel_,&reg,1,&id,1,30)==ESP_OK && id==0x11;
            const uint8_t settings[][2]={{0x20,0x57},{0x23,0x88},{0x24,0x00},{0x2e,0x00}};
            for(const auto& setting:settings)if(ok)ok=i2c_master_transmit(accel_,setting,2,30)==ESP_OK;
            for(const auto& setting:settings)if(ok){uint8_t value=0;ok=i2c_master_transmit_receive(accel_,setting,1,&value,1,30)==ESP_OK && value==setting[1];}
            if(ok){ESP_LOGI(kTag,"SC7A20H ID=0x%02x addr=0x%02x: accelerometer only, keep still for calibration",id,address);return;}
            i2c_master_bus_rm_device(accel_);accel_=nullptr;
        }
        ESP_LOGW(kTag,"SC7A20H unavailable; picture tilt disabled");
    }
    void PollAcceleration() {
        if(!accel_)return;
        uint8_t reg=0x27,status=0;
        if(i2c_master_transmit_receive(accel_,&reg,1,&status,1,30)!=ESP_OK){pet::SetAcceleration(0,0,0,false);return;}
        if(!(status&0x08))return;
        reg=0xa8;uint8_t bytes[6]{};
        if(i2c_master_transmit_receive(accel_,&reg,1,bytes,6,30)!=ESP_OK){pet::SetAcceleration(0,0,0,false);return;}
        float raw[3];
        for(int i=0;i<3;++i)raw[i]=float(int16_t(uint16_t(bytes[i*2])|(uint16_t(bytes[i*2+1])<<8)))/16384.f;
        // Board axes from the manufacturer's example; screen direction still
        // requires paired left/right physical acceptance, not a V1 assumption.
        pet::SetAcceleration(raw[1],-raw[0],-raw[2],true);
    }
#endif
    Aw9523 io_;
    BoxBacklight backlight_{io_};
    Button boot_{BOOT_BUTTON_GPIO};
    PetLive2DDisplay* display_ = nullptr;
    portMUX_TYPE input_mux_ = portMUX_INITIALIZER_UNLOCKED;
    AtriInput input_{};

    AtriInput Snapshot() {
        portENTER_CRITICAL(&input_mux_);
        AtriInput result = input_;
        portEXIT_CRITICAL(&input_mux_);
        return result;
    }
    esp_err_t ReadTouch(uint8_t offset, uint8_t* data, size_t size) {
        const uint8_t address[] = {0x20, 0, 0, offset};
        return i2c_master_transmit_receive(touch_, address, sizeof(address), data, size, 30);
    }
    void InitTouch() {
        io_.Set(kTouchReset, false);
        vTaskDelay(pdMS_TO_TICKS(10));
        io_.Set(kTouchReset, true);
        vTaskDelay(pdMS_TO_TICKS(120));
        i2c_device_config_t config{};
        config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        config.device_address = 0x2e;
        config.scl_speed_hz = 400000;
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_, &config, &touch_));
        uint8_t id[4]{};
        ESP_ERROR_CHECK(ReadTouch(0x80, id, sizeof(id)));
        ESP_LOGI(kTag, "CHSC type=%02x info=%02x%02x%02x", id[0], id[1], id[2], id[3]);
        ESP_ERROR_CHECK(id[0] == 0x05 ? ESP_OK : ESP_ERR_NOT_SUPPORTED);
        ESP_ERROR_CHECK(xTaskCreate([](void* arg) {
            static_cast<PetBox3*>(arg)->PollInput();
        }, "box3_input", 4096, this, 2, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    }
    void PollInput() {
        uint8_t previous_keys = 3, candidate_keys = 3;
        int stable = 0;
        bool previous_pressed = false;
        unsigned errors = 0;
        while (true) {
#ifdef CONFIG_PET_RESOURCE_OTA
            PollAcceleration();
#endif
            uint8_t packet[28]{};
            Box3Touch touch{};
            if (ReadTouch(0x2c, packet, sizeof(packet)) == ESP_OK) {
                touch = DecodeBox3Touch(packet, sizeof(packet));
                errors = 0;
            } else if (++errors == 1 || errors % 100 == 0) {
                ESP_LOGW(kTag, "Touch read failures=%u; release stale input", errors);
            }
            portENTER_CRITICAL(&input_mux_);
            input_.touch = {touch.pressed, touch.x, touch.y};
            portEXIT_CRITICAL(&input_mux_);
            if (touch.pressed != previous_pressed) {
                ESP_LOGI(kTag, "touch %s x=%u y=%u", touch.pressed ? "down" : "up", touch.x, touch.y);
                previous_pressed = touch.pressed;
            }
            uint16_t pins;
            if (io_.Read(pins)) {
                const uint8_t keys = pins & 3;
                if (keys != candidate_keys) { candidate_keys = keys; stable = 0; }
                if (stable < 3) ++stable;
                if (stable == 3 && keys != previous_keys) {
                    uint8_t pressed = previous_keys & ~keys;
                    previous_keys = keys;
                    if (pressed) Application::GetInstance().Schedule([this, pressed] {
                        auto* codec = GetAudioCodec();
                        int volume = std::clamp(codec->output_volume() + ((pressed & 1) ? -10 : 10), 0, 100);
                        codec->SetOutputVolume(volume);
                        const auto text = "Volume " + std::to_string(volume);
                        display_->ShowNotification(text.c_str());
                    });
                }
            }
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
    void InitDisplay() {
        spi_bus_config_t spi{};
        spi.mosi_io_num = LCD_MOSI_PIN;
        spi.miso_io_num = LCD_MISO_PIN;
        spi.sclk_io_num = LCD_SCLK_PIN;
        spi.quadwp_io_num = -1;
        spi.quadhd_io_num = -1;
        spi.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * 2;
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &spi, SPI_DMA_CH_AUTO));
        esp_lcd_panel_io_spi_config_t config{};
        config.cs_gpio_num = LCD_CS_PIN;
        config.dc_gpio_num = LCD_DC_PIN;
        config.pclk_hz = 40000000;
        config.trans_queue_depth = 7;
        config.lcd_cmd_bits = 8;
        config.lcd_param_bits = 8;
        esp_lcd_panel_io_handle_t io;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &config, &io));
        esp_lcd_panel_dev_config_t panel_config{};
        panel_config.reset_gpio_num = -1;
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.data_endian = LCD_RGB_DATA_ENDIAN_BIG;
        panel_config.bits_per_pixel = 16;
        esp_lcd_panel_handle_t panel;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_config, &panel));
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
        display_ = new PetLive2DDisplay(io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
            DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
        display_->SetInput([this] { return Snapshot(); });
    }
public:
    PetBox3() {
        i2c_master_bus_config_t config{};
        config.i2c_port = I2C_NUM_0;
        config.sda_io_num = BOARD_I2C_SDA;
        config.scl_io_num = BOARD_I2C_SCL;
        config.clk_source = I2C_CLK_SRC_DEFAULT;
        config.glitch_ignore_cnt = 7;
        config.flags.enable_internal_pullup = true;
        ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus_));
        io_.Init(bus_);
        InitDisplay();
#ifdef CONFIG_PET_RESOURCE_OTA
        InitAcceleration();
#endif
        InitTouch();
        // The pet session owns capture/output tokens and cancellation. The
        // legacy chat toggle enters Connecting without creating that token.
        boot_.OnClick([] { Application::GetInstance().ToggleDialogueMode(); });
#ifdef CONFIG_PET_AIRPODS_DEMO
        boot_.OnDoubleClick([] { RequestAirpodsDemo(); });
#elif defined(CONFIG_PET_RESOURCE_OTA)
        boot_.OnDoubleClick([this] {
            if (!pet::RequestNextModel())
                Application::GetInstance().Schedule([this] {
                    display_->ShowNotification("Pet busy; try again");
                });
        });
#endif
        boot_.OnLongPress([this] { EnterWifiConfigMode(); });
        backlight_.SetBrightness(100);
        ESP_LOGI(kTag, "PetAnything BOX3: ST7789 320x240, CHSC5432, ES8311/ES7210");
    }
    AudioCodec* GetAudioCodec() override {
        static BoxAudioCodec codec(bus_, 24000, 24000, AUDIO_I2S_MCLK, AUDIO_I2S_BCLK,
            AUDIO_I2S_WS, AUDIO_I2S_DOUT, AUDIO_I2S_DIN, GPIO_NUM_NC,
            ES8311_CODEC_DEFAULT_ADDR, ES7210_CODEC_DEFAULT_ADDR, true);
        return &codec;
    }
    Display* GetDisplay() override { return display_; }
    Backlight* GetBacklight() override { return &backlight_; }
    void StartNetwork() override {
#ifdef CONFIG_PET_RESOURCE_OTA
        pet::SeedBackupWifi();
#endif
        display_->NotifyAudioReady();
        WifiBoard::StartNetwork();
    }
};

DECLARE_BOARD(PetBox3);
