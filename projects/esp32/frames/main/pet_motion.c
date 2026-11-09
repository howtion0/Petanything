#include "pet_motion.h"

#include "qmi8658.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_log.h"

#define PET_MOTION_PERIOD_MS 10
#define PET_MOTION_CALIBRATION_SAMPLES 160
#define PET_GYRO_BIAS_MAX_RAD_S 0.18f
#define PET_GRAVITY_MPS2 9.80665f
#define PET_RAD_TO_DEG 57.2957795f
#define PET_PICKUP_MIN_TILT_DEG 10.0f
#define PET_PARK_CONFIRM_SAMPLES 8
#define PET_GRAVITY_LPF_ALPHA 0.08f
#define PET_DIRECTION_TILT_DEG 3.0f
#define PET_TILT_TO_POSITION_PX_PER_DEG 2.0f
#define PET_MAX_MOTION_OFFSET_PX 80.0f
#define PET_POSITION_LPF_ALPHA 0.28f

/* Paired physical tests from one calibration zero:
 * left tilt -> body Y +7.51 m/s2; right tilt -> body Y -3.94 m/s2.
 * Therefore negative relative body-Y inclination is screen-right. */
#define PET_SCREEN_RIGHT_FROM_BODY_Y_SIGN -1.0f

static const char *TAG = "pet_motion";

typedef struct {
    qmi8658_dev_t imu;
    QueueHandle_t output_queue;
    float gravity;
    float accel_bias[3];
    float gyro_bias[3];
    float gravity_lpf[3];
    float tilt_degrees;
    float horizontal_tilt_degrees;
    float filtered_screen_accel;
    float screen_position_px;
    uint16_t motion_candidate_count;
    uint16_t stationary_count;
    uint16_t below_tilt_count;
    uint16_t direction_candidate_count;
    int8_t direction;
    int8_t direction_candidate;
    bool moving;
    bool park_at_current;
    uint32_t sequence;
} pet_motion_context_t;

static float vector_norm(float x, float y, float z)
{
    return sqrtf(x * x + y * y + z * z);
}

static float wrap_degrees(float angle)
{
    while (angle > 180.0f) {
        angle -= 360.0f;
    }
    while (angle < -180.0f) {
        angle += 360.0f;
    }
    return angle;
}

static esp_err_t read_sample(pet_motion_context_t *context, qmi8658_data_t *sample)
{
    bool ready = false;
    ESP_RETURN_ON_ERROR(qmi8658_is_data_ready(&context->imu, &ready), TAG, "data-ready read");
    if (!ready) {
        return ESP_ERR_NOT_FINISHED;
    }
    return qmi8658_read_sensor_data(&context->imu, sample);
}

static bool calibrate(pet_motion_context_t *context)
{
    float accel_sum[3] = {0};
    float gyro_sum[3] = {0};
    int samples = 0;
    int failures = 0;

    ESP_LOGI(TAG, "startup calibration: keep board still for 1.6 seconds");
    while (samples < PET_MOTION_CALIBRATION_SAMPLES && failures < 80) {
        qmi8658_data_t data = {0};
        esp_err_t err = read_sample(context, &data);
        if (err == ESP_OK) {
            accel_sum[0] += data.accelX;
            accel_sum[1] += data.accelY;
            accel_sum[2] += data.accelZ;
            gyro_sum[0] += data.gyroX;
            gyro_sum[1] += data.gyroY;
            gyro_sum[2] += data.gyroZ;
            ++samples;
            failures = 0;
        } else if (err != ESP_ERR_NOT_FINISHED) {
            ++failures;
        }
        vTaskDelay(pdMS_TO_TICKS(PET_MOTION_PERIOD_MS));
    }
    if (samples != PET_MOTION_CALIBRATION_SAMPLES) {
        ESP_LOGE(TAG, "calibration failed: collected %d/%d", samples, PET_MOTION_CALIBRATION_SAMPLES);
        return false;
    }

    for (int axis = 0; axis < 3; ++axis) {
        context->accel_bias[axis] = accel_sum[axis] / samples;
        context->gyro_bias[axis] = gyro_sum[axis] / samples;
        context->gravity_lpf[axis] = context->accel_bias[axis];
    }
    context->gravity = vector_norm(
        context->accel_bias[0], context->accel_bias[1], context->accel_bias[2]);
    float gyro_bias_norm = vector_norm(
        context->gyro_bias[0], context->gyro_bias[1], context->gyro_bias[2]);
    if (context->gravity < 8.0f || context->gravity > 12.0f ||
        gyro_bias_norm > PET_GYRO_BIAS_MAX_RAD_S) {
        ESP_LOGW(TAG, "calibration rejected: gravity=%.3f gyro_bias=%.3f rad/s",
                 context->gravity, gyro_bias_norm);
        return false;
    }

    context->stationary_count = 40;
    ESP_LOGI(TAG,
             "calibration ready: gravity=%.3f m/s2, accel=[%.3f %.3f %.3f], gyro_bias=[%.4f %.4f %.4f]",
             context->gravity,
             context->accel_bias[0], context->accel_bias[1], context->accel_bias[2],
             context->gyro_bias[0], context->gyro_bias[1], context->gyro_bias[2]);
    float horizontal_zero = asinf(fmaxf(-1.0f, fminf(1.0f,
        context->accel_bias[1] / context->gravity))) * PET_RAD_TO_DEG;
    ESP_LOGI(TAG,
             "screen-X mapping: relative body-Y inclination * %.0f, zero=%+.1fdeg; paired A08/A09 axis record",
             PET_SCREEN_RIGHT_FROM_BODY_Y_SIGN,
             horizontal_zero);
    return true;
}

static void publish_sample(pet_motion_context_t *context, const qmi8658_data_t *data)
{
    float accel_norm = vector_norm(data->accelX, data->accelY, data->accelZ);
    float gx = data->gyroX - context->gyro_bias[0];
    float gy = data->gyroY - context->gyro_bias[1];
    float gz = data->gyroZ - context->gyro_bias[2];
    float gyro_dps = vector_norm(gx, gy, gz) * PET_RAD_TO_DEG;
    float accel_deviation_g = fabsf(accel_norm - context->gravity) / PET_GRAVITY_MPS2;

    /* Estimate board tilt from a low-pass gravity vector, relative to the
     * startup pose.  Filtering the three axes before calculating the angle
     * prevents short linear-acceleration spikes from masquerading as tilt. */
    const float accel[3] = {data->accelX, data->accelY, data->accelZ};
    for (int axis = 0; axis < 3; ++axis) {
        context->gravity_lpf[axis] += PET_GRAVITY_LPF_ALPHA *
                                     (accel[axis] - context->gravity_lpf[axis]);
    }
    float filtered_gravity = vector_norm(
        context->gravity_lpf[0], context->gravity_lpf[1], context->gravity_lpf[2]);
    float tilt_cos = 1.0f;
    if (filtered_gravity > 0.1f && context->gravity > 0.1f) {
        tilt_cos = (context->gravity_lpf[0] * context->accel_bias[0] +
                    context->gravity_lpf[1] * context->accel_bias[1] +
                    context->gravity_lpf[2] * context->accel_bias[2]) /
                   (filtered_gravity * context->gravity);
    }
    tilt_cos = fmaxf(-1.0f, fminf(1.0f, tilt_cos));
    context->tilt_degrees = acosf(tilt_cos) * PET_RAD_TO_DEG;

    /* Unlike linear acceleration integration, this relative signed angle
     * cannot accumulate drift and preserves opposite signs on the two sides.
     * Normalizing first keeps it independent of small gravity-scale errors. */
    float horizontal_zero = asinf(fmaxf(-1.0f, fminf(1.0f,
        context->accel_bias[1] / context->gravity))) * PET_RAD_TO_DEG;
    float horizontal_now = asinf(fmaxf(-1.0f, fminf(1.0f,
        context->gravity_lpf[1] / filtered_gravity))) * PET_RAD_TO_DEG;
    context->horizontal_tilt_degrees = PET_SCREEN_RIGHT_FROM_BODY_Y_SIGN *
        wrap_degrees(horizontal_now - horizontal_zero);

    float screen_accel = PET_SCREEN_RIGHT_FROM_BODY_Y_SIGN *
                         (data->accelY - context->gravity_lpf[1]);
    context->filtered_screen_accel =
        0.82f * context->filtered_screen_accel + 0.18f * screen_accel;

    /* A pickup animation requires both real motion energy and at least ten
     * degrees of pose change.  Below 10 degrees the IMU cannot lift/drag the
     * on-screen pet, even when a small bump produces gyro/accel noise. */
    bool motion_candidate = context->tilt_degrees >= PET_PICKUP_MIN_TILT_DEG &&
                            (accel_deviation_g > 0.18f || gyro_dps > 40.0f);
    bool looks_stationary = accel_deviation_g < 0.08f && gyro_dps < 8.0f;
    if (!context->moving) {
        context->motion_candidate_count = motion_candidate ?
            context->motion_candidate_count + 1 : 0;
        if (context->motion_candidate_count >= 8) {
            context->moving = true;
            context->park_at_current = false;
            context->stationary_count = 0;
            context->below_tilt_count = 0;
            context->screen_position_px = 0.0f;
            if (fabsf(context->horizontal_tilt_degrees) >= PET_DIRECTION_TILT_DEG) {
                context->direction = context->horizontal_tilt_degrees > 0.0f ? 1 : -1;
                context->direction_candidate = context->direction;
                context->direction_candidate_count = 12;
            }
            ESP_LOGI(TAG,
                     "motion entered: tilt=%.1fdeg horizontal=%+.1fdeg direction=%s gravity=[%+.2f %+.2f %+.2f] accel_dev=%.3fg gyro=%.1fdps",
                     context->tilt_degrees,
                     context->horizontal_tilt_degrees,
                     context->direction > 0 ? "right" : "left",
                     context->gravity_lpf[0],
                     context->gravity_lpf[1],
                     context->gravity_lpf[2],
                     accel_deviation_g,
                     gyro_dps);
        }
    } else {
        context->below_tilt_count = context->tilt_degrees < PET_PICKUP_MIN_TILT_DEG ?
            context->below_tilt_count + 1 : 0;
        context->stationary_count = looks_stationary ? context->stationary_count + 1 : 0;
        bool park_now = context->below_tilt_count >= PET_PARK_CONFIRM_SAMPLES;
        if (park_now || context->stationary_count >= 40) {
            context->moving = false;
            context->park_at_current = park_now;
            context->motion_candidate_count = 0;
            context->below_tilt_count = 0;
            context->direction_candidate_count = 0;
            if (park_now) {
                ESP_LOGI(TAG, "motion parked: tilt=%.1fdeg below 10deg for %dms",
                         context->tilt_degrees,
                         PET_PARK_CONFIRM_SAMPLES * PET_MOTION_PERIOD_MS);
            } else {
                ESP_LOGI(TAG, "motion placed: stable for 400ms");
            }
        }
    }

    if (context->moving) {
        int8_t direction_candidate = 0;
        if (context->horizontal_tilt_degrees > PET_DIRECTION_TILT_DEG) {
            direction_candidate = 1;
        } else if (context->horizontal_tilt_degrees < -PET_DIRECTION_TILT_DEG) {
            direction_candidate = -1;
        }
        if (direction_candidate != 0 && direction_candidate == context->direction_candidate) {
            ++context->direction_candidate_count;
        } else {
            context->direction_candidate = direction_candidate;
            context->direction_candidate_count = direction_candidate == 0 ? 0 : 1;
        }
        if (context->direction_candidate_count >= 12 && context->direction != direction_candidate) {
            context->direction = direction_candidate;
            ESP_LOGI(TAG, "screen direction=%s, horizontal_tilt=%+.1fdeg",
                     context->direction > 0 ? "right" : "left",
                     context->horizontal_tilt_degrees);
        }

        float target_position = context->horizontal_tilt_degrees *
                                PET_TILT_TO_POSITION_PX_PER_DEG;
        target_position = fmaxf(-PET_MAX_MOTION_OFFSET_PX,
                                fminf(PET_MAX_MOTION_OFFSET_PX, target_position));
        context->screen_position_px += PET_POSITION_LPF_ALPHA *
                                       (target_position - context->screen_position_px);
    }

    pet_motion_sample_t output = {
        .calibrated = true,
        .moving = context->moving,
        .stationary = !context->moving && context->stationary_count >= 40,
        .park_at_current = context->park_at_current,
        .direction = context->direction == 0 ? 1 : context->direction,
        .offset_x = (int16_t)lroundf(context->screen_position_px),
        .accel_deviation_g = accel_deviation_g,
        .gyro_dps = gyro_dps,
        .tilt_degrees = context->tilt_degrees,
        .horizontal_tilt_degrees = context->horizontal_tilt_degrees,
        .screen_accel_mps2 = context->filtered_screen_accel,
        .sequence = ++context->sequence,
    };
    xQueueOverwrite(context->output_queue, &output);
}

static void motion_task(void *argument)
{
    pet_motion_context_t *context = (pet_motion_context_t *)argument;
    while (!calibrate(context)) {
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    TickType_t wake_time = xTaskGetTickCount();
    uint16_t errors = 0;
    while (true) {
        qmi8658_data_t data = {0};
        esp_err_t err = read_sample(context, &data);
        if (err == ESP_OK) {
            publish_sample(context, &data);
            errors = 0;
        } else if (err != ESP_ERR_NOT_FINISHED && ++errors == 20) {
            ESP_LOGE(TAG, "repeated QMI8658 read error: %s", esp_err_to_name(err));
        }
        xTaskDelayUntil(&wake_time, pdMS_TO_TICKS(PET_MOTION_PERIOD_MS));
    }
}

esp_err_t pet_motion_start(i2c_master_bus_handle_t i2c_bus, QueueHandle_t output_queue)
{
    ESP_RETURN_ON_FALSE(i2c_bus != NULL && output_queue != NULL,
                        ESP_ERR_INVALID_ARG, TAG, "invalid motion arguments");
    pet_motion_context_t *context = calloc(1, sizeof(*context));
    ESP_RETURN_ON_FALSE(context != NULL, ESP_ERR_NO_MEM, TAG, "motion context allocation failed");
    context->output_queue = output_queue;
    context->direction = 1;

    esp_err_t ret = qmi8658_init(&context->imu, i2c_bus, QMI8658_ADDRESS_HIGH);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "QMI8658 not found at 0x%02X, trying 0x%02X",
                 QMI8658_ADDRESS_HIGH, QMI8658_ADDRESS_LOW);
        memset(&context->imu, 0, sizeof(context->imu));
        ret = qmi8658_init(&context->imu, i2c_bus, QMI8658_ADDRESS_LOW);
    }
    if (ret != ESP_OK) {
        free(context);
        return ret;
    }
    ESP_GOTO_ON_ERROR(qmi8658_set_accel_range(&context->imu, QMI8658_ACCEL_RANGE_4G), fail, TAG, "accel range");
    ESP_GOTO_ON_ERROR(qmi8658_set_accel_odr(&context->imu, QMI8658_ACCEL_ODR_125HZ), fail, TAG, "accel ODR");
    ESP_GOTO_ON_ERROR(qmi8658_set_gyro_range(&context->imu, QMI8658_GYRO_RANGE_256DPS), fail, TAG, "gyro range");
    ESP_GOTO_ON_ERROR(qmi8658_set_gyro_odr(&context->imu, QMI8658_GYRO_ODR_125HZ), fail, TAG, "gyro ODR");
    qmi8658_set_accel_unit_mps2(&context->imu, true);
    qmi8658_set_gyro_unit_rads(&context->imu, true);

    if (xTaskCreatePinnedToCore(motion_task, "pet_motion", 5120, context, 8, NULL, 0) != pdPASS) {
        ret = ESP_ERR_NO_MEM;
        goto fail;
    }
    ESP_LOGI(TAG,
             "QMI8658 task ready: 100Hz sampling, >=10deg + 0.18g/40dps enter, 400ms placed");
    return ESP_OK;

fail:
    free(context);
    return ret;
}
