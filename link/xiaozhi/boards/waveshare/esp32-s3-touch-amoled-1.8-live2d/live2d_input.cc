#include "live2d_input.h"

#include <esp_log.h>
#include <algorithm>
#include <cmath>

namespace {
constexpr char kTag[] = "Live2DInput";
constexpr float kAccScale = 4.0f / 32768.0f;
constexpr float kGyroScale = 512.0f / 32768.0f;

int16_t ReadSigned16(const uint8_t* bytes) {
    return static_cast<int16_t>(static_cast<uint16_t>(bytes[0]) |
                                (static_cast<uint16_t>(bytes[1]) << 8));
}
}  // namespace

bool Live2DInput::Read(i2c_master_dev_handle_t dev, uint8_t reg, void* data, size_t size) {
    return dev && i2c_master_transmit_receive(dev, &reg, 1, static_cast<uint8_t*>(data), size,
                                              20) == ESP_OK;
}

bool Live2DInput::Write(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t value) {
    const uint8_t data[] = {reg, value};
    return dev && i2c_master_transmit(dev, data, sizeof(data), 20) == ESP_OK;
}

bool Live2DInput::Start() {
    i2c_device_config_t cfg{};
    cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    cfg.scl_speed_hz = 400000;
    cfg.device_address = 0x38;
    if (i2c_master_bus_add_device(bus_, &cfg, &touch_) != ESP_OK) {
        ESP_LOGW(kTag, "FT3168 unavailable; character still renders");
    }
    cfg.device_address = 0x6B;
    if (i2c_master_bus_add_device(bus_, &cfg, &imu_) != ESP_OK) {
        ESP_LOGW(kTag, "QMI8658 unavailable; touch remains enabled");
    }
    if (xTaskCreate(Task, "atri_input", 3072, this, 2, nullptr) != pdPASS) {
        ESP_LOGE(kTag, "Could not create input task");
        return false;
    }
    return true;
}

AtriInput Live2DInput::Snapshot() {
    portENTER_CRITICAL(&mux_);
    const AtriInput snapshot = input_;
    portEXIT_CRITICAL(&mux_);
    return snapshot;
}

bool Live2DInput::InitializeImu() {
    uint8_t id = 0;
    if (!Read(imu_, 0x00, &id, 1) || id != 0x05) {
        ESP_LOGW(kTag, "QMI8658 probe failed, id=0x%02x", id);
        return false;
    }
    if (!Write(imu_, 0x60, 0xB0))
        return false;
    vTaskDelay(pdMS_TO_TICKS(10));
    // Preserve the original V1 demo's accelerometer/gyro ranges and ODR.
    return Write(imu_, 0x02, 0x40) && Write(imu_, 0x08, 0x03) && Write(imu_, 0x03, 0x95) &&
           Write(imu_, 0x04, 0xD5);
}

void Live2DInput::Task(void* arg) {
    static_cast<Live2DInput*>(arg)->Poll();
    vTaskDelete(nullptr);
}

void Live2DInput::Poll() {
    Write(touch_, 0xA5, 0x01);
    const bool imu_ready = InitializeImu();
    AtriInput state{};
    TickType_t next = xTaskGetTickCount();
    while (true) {
        uint8_t touch[5]{};
        state.touch.pressed = false;
        if (Read(touch_, 0x02, touch, sizeof(touch)) && touch[0] > 0 && touch[0] <= 2) {
            const int x = std::min(((touch[1] & 0x0F) << 8) | touch[2], 367);
            const int y = std::min(((touch[3] & 0x0F) << 8) | touch[4], 447);
            state.touch = {true, static_cast<uint16_t>(447 - y), static_cast<uint16_t>(x)};
        }
        if (imu_ready) {
            uint8_t status = 0;
            uint8_t raw[12]{};
            if (!Read(imu_, 0x2E, &status, 1)) {
                state.imu.available = false;
            } else if ((status & 0x03) != 0 && Read(imu_, 0x35, raw, sizeof(raw))) {
                auto& imu = state.imu;
                imu.available = true;
                ++imu.sample_count;
                imu.acc_x_g = ReadSigned16(raw) * kAccScale;
                imu.acc_y_g = ReadSigned16(raw + 2) * kAccScale;
                imu.acc_z_g = ReadSigned16(raw + 4) * kAccScale;
                imu.gyro_x_dps = ReadSigned16(raw + 6) * kGyroScale;
                imu.gyro_y_dps = ReadSigned16(raw + 8) * kGyroScale;
                imu.gyro_z_dps = ReadSigned16(raw + 10) * kGyroScale;
                const float xx = imu.acc_x_g * imu.acc_x_g;
                const float yy = imu.acc_y_g * imu.acc_y_g;
                const float zz = imu.acc_z_g * imu.acc_z_g;
                imu.angle_x_deg = atan2f(imu.acc_x_g, sqrtf(yy + zz)) * 57.29578f;
                imu.angle_y_deg = atan2f(imu.acc_y_g, sqrtf(xx + zz)) * 57.29578f;
                imu.angle_z_deg = atan2f(sqrtf(xx + yy), imu.acc_z_g) * 57.29578f;
            }
        }
        portENTER_CRITICAL(&mux_);
        input_ = state;
        portEXIT_CRITICAL(&mux_);
        vTaskDelayUntil(&next, pdMS_TO_TICKS(20));
    }
}
