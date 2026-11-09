#pragma once

#include "atri_runtime.h"

#include <driver/i2c_master.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// FT3168 and QMI8658 share the board's ES8311/AXP2101 I2C bus.
class Live2DInput {
public:
    explicit Live2DInput(i2c_master_bus_handle_t bus) : bus_(bus) {}
    bool Start();
    AtriInput Snapshot();

private:
    static void Task(void* arg);
    void Poll();
    bool InitializeImu();
    bool Read(i2c_master_dev_handle_t dev, uint8_t reg, void* data, size_t size);
    bool Write(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t value);

    i2c_master_bus_handle_t bus_;
    i2c_master_dev_handle_t touch_ = nullptr;
    i2c_master_dev_handle_t imu_ = nullptr;
    portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
    AtriInput input_{};
};
