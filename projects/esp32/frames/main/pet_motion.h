#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool calibrated;
    bool moving;
    bool stationary;
    bool park_at_current;
    int8_t direction;
    int16_t offset_x;
    float accel_deviation_g;
    float gyro_dps;
    float tilt_degrees;
    float horizontal_tilt_degrees;
    float screen_accel_mps2;
    uint32_t sequence;
} pet_motion_sample_t;

esp_err_t pet_motion_start(i2c_master_bus_handle_t i2c_bus, QueueHandle_t output_queue);

#ifdef __cplusplus
}
#endif
