/*
 * ATRI runtime extracted from the user's OpenLive2DSDK V1 AMOLED example.
 * Original model/action/input behavior is preserved outside dialogue mode.
 * See ../THIRD_PARTY.md for source and asset provenance.
 */
#include "atri_runtime.h"
#include "klee_motions.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "Live2DCubismCore.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "openlive2d/renderers/lvgl_renderer.h"

#ifndef CONFIG_PET_RESOURCE_OTA
extern const uint8_t _binary_ATRI_moc3_start[] asm("_binary_kelit_moc3_start");
extern const uint8_t _binary_ATRI_moc3_end[] asm("_binary_kelit_moc3_end");
extern const uint8_t _binary_texture_00_rgb565_start[] asm("_binary_texture_00_rgb565_start");
extern const uint8_t _binary_texture_00_rgb565_end[] asm("_binary_texture_00_rgb565_end");
extern const uint8_t _binary_texture_00_a8_start[] asm("_binary_texture_00_a8_start");
extern const uint8_t _binary_texture_00_a8_end[] asm("_binary_texture_00_a8_end");
#endif
extern const uint8_t _binary_room_window_240x320_rgb565_start[] asm(
    "_binary_room_window_240x320_rgb565_start");
extern const uint8_t _binary_room_window_240x320_rgb565_end[] asm(
    "_binary_room_window_240x320_rgb565_end");

#define ATRI_TEXTURE_EDGE 512
#define ATRI_LCD_WIDTH ATRI_DISPLAY_WIDTH
#define ATRI_LCD_HEIGHT ATRI_DISPLAY_HEIGHT
#define ATRI_VIEW_SCALE 1.50f
#define ATRI_VIEW_CENTER_X 0.50f
#define ATRI_VIEW_CENTER_Y 0.66f
#define ATRI_IMU_VIEW_SHIFT_X 0.16f
#define ATRI_IMU_VIEW_FULL_SCALE_DEG 18.0f
#define ATRI_IMU_VIEW_DEADZONE 0.05f
#define ATRI_BG_SOURCE_WIDTH 240
#define ATRI_BG_SOURCE_HEIGHT 320
#define ATRI_IMU_BODY_SWAY_X_DEG 72.0f
#define ATRI_IMU_BODY_SWAY_Y_DEG 45.0f
#define ATRI_IMU_HEAD_SWAY_X_DEG 48.0f
#define ATRI_IMU_HEAD_SWAY_Y_DEG 36.0f
#define ATRI_IMU_GYRO_BODY_GAIN 0.30f
#define ATRI_IMU_TILT_FULL_SCALE_DEG 3.5f
#define ATRI_TAP_ACTION_DURATION_US 1600000ULL
#define ATRI_THINK_ACTION_DURATION_US 2400000ULL
#define ATRI_SHAKE_TRIGGER_THRESHOLD 0.34f
#define ATRI_SHAKE_RESET_THRESHOLD 0.18f
#define ATRI_SHAKE_WINDOW_US 2000000ULL
#define ATRI_SHAKE_COOLDOWN_US 2500000ULL
#define ATRI_SHAKE_REQUIRED_ALTERNATIONS 1
#define ATRI_TAP_RANDOM_ACTION_COUNT 8
#define ATRI_HAND_RAISE_VALUE 30.0f
#define ATRI_HAND_REST_VALUE 0.0f

static const char* TAG = "atri_runtime";

typedef enum AtriTapAction {
    ATRI_TAP_ACTION_NONE = 0,
    ATRI_TAP_ACTION_TALK,
    ATRI_TAP_ACTION_NOD,
    ATRI_TAP_ACTION_WAVE,
    ATRI_TAP_ACTION_SHY,
    ATRI_TAP_ACTION_RAISE_LEFT_HAND,
    ATRI_TAP_ACTION_RAISE_RIGHT_HAND,
    ATRI_TAP_ACTION_RAISE_BOTH_HANDS,
    ATRI_TAP_ACTION_THINK,
} AtriTapAction;

typedef struct AtriActionKey {
    float phase;
    float value;
} AtriActionKey;

struct AtriRuntime {
    AtriAssets assets;
    csmMoc* moc;
    csmModel* model;
    void* moc_memory;
    void* model_memory;
    uint16_t* render_canvas;
    uint16_t* background;
    int param_angle_x;
    int param_angle_y;
    int param_angle_z;
    int param_body_angle_x;
    int param_body_angle_y;
    int param_body_angle_z;
    int param_eye_ball_x;
    int param_eye_ball_y;
    int param_eye_l_open;
    int param_eye_r_open;
    int param_brow_l_y;
    int param_brow_r_y;
    int param_mouth_form;
    int param_mouth_open_y;
    int param_cheek;
    int param_breath;
    int param_hand_left;
    int param_hand_right;
    float smoothed_x;
    float smoothed_y;
    float imu_origin_x;
    float imu_origin_y;
    float smoothed_imu_x;
    float smoothed_imu_y;
    float smoothed_gyro_z;
    float smoothed_view_imu_x;
    float view_center_x;
    uint32_t last_imu_sample_count;
    float last_body_x;
    float last_head_x;
    float last_head_y;
    uint64_t tap_action_start_us;
    uint64_t last_shake_edge_us;
    uint64_t last_shake_action_us;
    uint32_t tap_rng;
    uint32_t tap_trigger_count;
    AtriTapAction tap_action;
    unsigned motion_index;
    int motion_params[128];
    int8_t last_shake_dir;
    uint8_t shake_alternations;
    bool was_touched;
    bool touch_action_consumed;
    uint16_t press_x, press_y;
    uint64_t press_started_us;
    bool imu_origin_ready;
    bool imu_logged;
    bool dialogue;
};

static int find_param_index(csmModel* model, const char* id) {
    const int count = csmGetParameterCount(model);
    const char** ids = csmGetParameterIds(model);
    for (int i = 0; i < count; ++i) {
        if (ids[i] && strcmp(ids[i], id) == 0) {
            return i;
        }
    }
    return -1;
}

static void set_param_if_present(csmModel* model, int index, float value) {
    if (index < 0) {
        return;
    }
    float* values = csmGetParameterValues(model);
    const float* mins = csmGetParameterMinimumValues(model);
    const float* maxs = csmGetParameterMaximumValues(model);
    if (value < mins[index]) {
        value = mins[index];
    } else if (value > maxs[index]) {
        value = maxs[index];
    }
    values[index] = value;
}

static void reset_param_if_present(csmModel* model, int index) {
    if (index < 0) {
        return;
    }
    float* values = csmGetParameterValues(model);
    const float* defaults = csmGetParameterDefaultValues(model);
    values[index] = defaults[index];
}

static void reset_tap_action_params(AtriRuntime* atri) {
    reset_param_if_present(atri->model, atri->param_angle_z);
    reset_param_if_present(atri->model, atri->param_body_angle_y);
    reset_param_if_present(atri->model, atri->param_body_angle_z);
    reset_param_if_present(atri->model, atri->param_eye_l_open);
    reset_param_if_present(atri->model, atri->param_eye_r_open);
    reset_param_if_present(atri->model, atri->param_brow_l_y);
    reset_param_if_present(atri->model, atri->param_brow_r_y);
    reset_param_if_present(atri->model, atri->param_mouth_form);
    reset_param_if_present(atri->model, atri->param_mouth_open_y);
    reset_param_if_present(atri->model, atri->param_cheek);
    reset_param_if_present(atri->model, atri->param_breath);
    reset_param_if_present(atri->model, atri->param_hand_left);
    reset_param_if_present(atri->model, atri->param_hand_right);
}

static void start_random_tap_action(AtriRuntime* atri, uint16_t x, uint16_t y) {
    (void)x;
    (void)y;
    if (!atri->assets.klee_motions) return;
    /* Cycle through every supplied motion, making each clip easy to try. */
    atri->motion_index = atri->tap_trigger_count++ % KLEE_MOTION_COUNT;
    const KleeMotion* motion = &klee_motions[atri->motion_index];
    for (unsigned i = 0; i < motion->count; ++i) {
        atri->motion_params[i] = find_param_index(atri->model, motion->tracks[i].id);
    }
    atri->tap_action_start_us = (uint64_t)esp_timer_get_time();
    atri->tap_action = ATRI_TAP_ACTION_TALK;
    ESP_LOGI(TAG, "tap action native %s", motion->name);
}

static void update_shake_action(AtriRuntime* atri, float imu_y, bool touch_pressed) {
    if (atri->dialogue || touch_pressed || !atri->imu_origin_ready ||
        atri->tap_action != ATRI_TAP_ACTION_NONE) {
        return;
    }
    const uint64_t now = (uint64_t)esp_timer_get_time();
    int direction = imu_y > ATRI_SHAKE_TRIGGER_THRESHOLD ? 1 :
                    imu_y < -ATRI_SHAKE_TRIGGER_THRESHOLD ? -1 : 0;
    if (direction && atri->last_shake_dir && direction != atri->last_shake_dir &&
        now - atri->last_shake_edge_us < ATRI_SHAKE_WINDOW_US &&
        now - atri->last_shake_action_us > ATRI_SHAKE_COOLDOWN_US) {
        atri->last_shake_action_us = now;
        start_random_tap_action(atri, 0, 0);
    }
    if (direction && direction != atri->last_shake_dir) {
        atri->last_shake_dir = direction;
        atri->last_shake_edge_us = now;
    }
}

static void apply_tap_action(AtriRuntime* atri, uint64_t now_us) {
    if (atri->tap_action == ATRI_TAP_ACTION_NONE) {
        return;
    }
    const KleeMotion* motion = &klee_motions[atri->motion_index];
    const float seconds = (float)(now_us - atri->tap_action_start_us) / 1000000.0f;
    if (seconds >= motion->duration) {
        atri->tap_action = ATRI_TAP_ACTION_NONE;
        return;
    }
    /* Blend the author's pose into touch tracking, then return smoothly. */
    float weight = fminf(1.0f, fminf(seconds / 0.20f, (motion->duration - seconds) / 0.25f));
    weight = weight * weight * (3.0f - 2.0f * weight);
    float* params = csmGetParameterValues(atri->model);
    for (unsigned i = 0; i < motion->count; ++i) {
        const int index = atri->motion_params[i];
        if (index < 0) {
            continue;
        }
        const KleeTrack* track = &motion->tracks[i];
        unsigned frame = (unsigned)(seconds * 12.0f);
        float fraction = seconds * 12.0f - frame;
        if (frame >= track->count - 1) {
            frame = track->count - 1;
            fraction = 0.0f;
        }
        const unsigned next = frame + 1 < track->count ? frame + 1 : frame;
        const float sample = track->values[frame] +
                             (track->values[next] - (float)track->values[frame]) * fraction;
        const float value = track->low + track->span * sample / 255.0f;
        set_param_if_present(atri->model, index, params[index] + (value - params[index]) * weight);
    }
}

static void update_touch_parameters(AtriRuntime* atri, const AtriInput* input) {
    /* Reset every model-specific track, including hat, ears and skirt. */
    memcpy(csmGetParameterValues(atri->model), csmGetParameterDefaultValues(atri->model),
           (size_t)csmGetParameterCount(atri->model) * sizeof(float));
    const AtriTouchState touch = input->touch;
    const AtriImuState imu = input->imu;
    float target_x = 0.0f;
    float target_y = 0.0f;
    if (touch.pressed) {
        float x = (float)touch.x;
        float y = (float)touch.y;
        if (!atri->was_touched) {
            ESP_LOGI(TAG, "touch press x=%u y=%u", touch.x, touch.y);
            atri->press_x = touch.x;
            atri->press_y = touch.y;
            atri->press_started_us = (uint64_t)esp_timer_get_time();
            atri->touch_action_consumed = false;
            atri->tap_action = ATRI_TAP_ACTION_NONE;
        }
        const int dx = (int)touch.x - atri->press_x;
        const int dy = (int)touch.y - atri->press_y;
        if (dx * dx + dy * dy > 18 * 18) {
            atri->touch_action_consumed = true;
        }
        if (!atri->touch_action_consumed &&
            (uint64_t)esp_timer_get_time() - atri->press_started_us >= 1500000) {
            start_random_tap_action(atri, touch.x, touch.y);
            atri->touch_action_consumed = true;
        }
        atri->was_touched = true;
        if (x < 0.0f)
            x = 0.0f;
        if (y < 0.0f)
            y = 0.0f;
        if (x > (float)(ATRI_LCD_WIDTH - 1))
            x = (float)(ATRI_LCD_WIDTH - 1);
        if (y > (float)(ATRI_LCD_HEIGHT - 1))
            y = (float)(ATRI_LCD_HEIGHT - 1);
        target_x = (x / (float)(ATRI_LCD_WIDTH - 1)) * 2.0f - 1.0f;
        target_y = (y / (float)(ATRI_LCD_HEIGHT - 1)) * 2.0f - 1.0f;
    } else if (atri->was_touched) {
        ESP_LOGI(TAG, "touch release");
        atri->was_touched = false;
    }

    atri->smoothed_x += (target_x - atri->smoothed_x) * 0.24f;
    atri->smoothed_y += (target_y - atri->smoothed_y) * 0.24f;

    float imu_x = 0.0f;
    float imu_y = 0.0f;
    float view_imu_x = 0.0f;
    float gyro_z = 0.0f;
    if (imu.available) {
        if (!atri->imu_origin_ready) {
            atri->imu_origin_x = imu.angle_y_deg;
            atri->imu_origin_y = imu.angle_x_deg;
            atri->imu_origin_ready = true;
        }
        imu_x = (imu.angle_y_deg - atri->imu_origin_x) / ATRI_IMU_TILT_FULL_SCALE_DEG;
        imu_y = -(imu.angle_x_deg - atri->imu_origin_y) / ATRI_IMU_TILT_FULL_SCALE_DEG;
        view_imu_x = (imu.angle_y_deg - atri->imu_origin_x) / ATRI_IMU_VIEW_FULL_SCALE_DEG;
        gyro_z = imu.gyro_z_dps;
        if (imu_x < -1.0f)
            imu_x = -1.0f;
        if (imu_x > 1.0f)
            imu_x = 1.0f;
        if (imu_y < -1.0f)
            imu_y = -1.0f;
        if (imu_y > 1.0f)
            imu_y = 1.0f;
        if (view_imu_x < -1.0f)
            view_imu_x = -1.0f;
        if (view_imu_x > 1.0f)
            view_imu_x = 1.0f;
        atri->last_imu_sample_count = imu.sample_count;
        if (!atri->imu_logged) {
            ESP_LOGI(TAG, "imu ready ax=%.2fg ay=%.2fg az=%.2fg angle_x=%.2f angle_y=%.2f",
                     (double)imu.acc_x_g, (double)imu.acc_y_g, (double)imu.acc_z_g,
                     (double)imu.angle_x_deg, (double)imu.angle_y_deg);
            atri->imu_logged = true;
        }
    }
    update_shake_action(atri, imu_y, touch.pressed);

    atri->smoothed_imu_x += (imu_x - atri->smoothed_imu_x) * 0.40f;
    atri->smoothed_imu_y += (imu_y - atri->smoothed_imu_y) * 0.40f;
    atri->smoothed_gyro_z += (gyro_z - atri->smoothed_gyro_z) * 0.28f;
    atri->smoothed_view_imu_x += (view_imu_x - atri->smoothed_view_imu_x) * 0.16f;

    reset_tap_action_params(atri);

    float imu_view_x = atri->smoothed_view_imu_x;
    if (fabsf(imu_view_x) < ATRI_IMU_VIEW_DEADZONE) {
        imu_view_x = 0.0f;
    }
    const float target_view_center_x = ATRI_VIEW_CENTER_X + imu_view_x * ATRI_IMU_VIEW_SHIFT_X;
    atri->view_center_x += (target_view_center_x - atri->view_center_x) * 0.18f;

    const float head_x = atri->smoothed_x * 30.0f;
    const float head_y = -atri->smoothed_y * 24.0f;
    const float body_x = atri->smoothed_x * 10.0f;
    atri->last_head_x = head_x;
    atri->last_head_y = head_y;
    atri->last_body_x = body_x;

    set_param_if_present(atri->model, atri->param_angle_x, head_x);
    set_param_if_present(atri->model, atri->param_angle_y, head_y);
    set_param_if_present(atri->model, atri->param_body_angle_x, body_x);
    set_param_if_present(atri->model, atri->param_eye_ball_x, atri->smoothed_x);
    set_param_if_present(atri->model, atri->param_eye_ball_y, -atri->smoothed_y);
    apply_tap_action(atri, (uint64_t)esp_timer_get_time());
}

static void scale_render_to_display(const uint16_t* src, uint16_t* dst) {
    for (int y = 0; y < ATRI_RENDER_HEIGHT; ++y) {
        uint16_t* dst0 = dst + (size_t)(y * 2) * ATRI_LCD_WIDTH;
        uint16_t* dst1 = dst0 + ATRI_LCD_WIDTH;
        const uint16_t* src_row = src + (size_t)y * ATRI_RENDER_WIDTH;
        for (int x = 0; x < ATRI_RENDER_WIDTH; ++x) {
            const uint16_t pixel = src_row[x];
            const int dx = x * 2;
            dst0[dx] = pixel;
            dst0[dx + 1] = pixel;
            dst1[dx] = pixel;
            dst1[dx + 1] = pixel;
        }
    }
}

static void build_scaled_background(uint16_t* dst, int dst_w, int dst_h, const uint16_t* src,
                                    int src_w, int src_h) {
    int crop_x = 0;
    int crop_y = 0;
    int crop_w = src_w;
    int crop_h = src_h;

    if ((int64_t)src_w * dst_h > (int64_t)dst_w * src_h) {
        crop_w = (src_h * dst_w) / dst_h;
        crop_x = (src_w - crop_w) / 2;
    } else {
        crop_h = (src_w * dst_h) / dst_w;
        crop_y = (src_h - crop_h) / 2;
    }

    for (int y = 0; y < dst_h; ++y) {
        const int sy = crop_y + (y * crop_h) / dst_h;
        uint16_t* row = &dst[(size_t)y * (size_t)dst_w];
        for (int x = 0; x < dst_w; ++x) {
            const int sx = crop_x + (x * crop_w) / dst_w;
            row[x] = src[(size_t)sy * (size_t)src_w + (size_t)sx];
        }
    }
}

static void reset_model_parameters(AtriRuntime* atri) {
    float* values = csmGetParameterValues(atri->model);
    const float* defaults = csmGetParameterDefaultValues(atri->model);
    memcpy(values, defaults, (size_t)csmGetParameterCount(atri->model) * sizeof(float));
}

void atri_runtime_destroy(AtriRuntime* atri) {
    if (!atri) {
        return;
    }
    heap_caps_free(atri->background);
    heap_caps_free(atri->render_canvas);
    heap_caps_free(atri->model_memory);
    heap_caps_free(atri->moc_memory);
    heap_caps_free(atri);
}

void atri_runtime_default_background(uint16_t* background) {
    build_scaled_background(background, ATRI_RENDER_WIDTH, ATRI_RENDER_HEIGHT,
        (const uint16_t*)_binary_room_window_240x320_rgb565_start,
        ATRI_BG_SOURCE_WIDTH, ATRI_BG_SOURCE_HEIGHT);
}

void atri_runtime_set_background(AtriRuntime* atri, const uint16_t* background) {
    if (!atri) return;
    if (background) memcpy(atri->background, background, ATRI_RENDER_WIDTH * ATRI_RENDER_HEIGHT * 2);
    else atri_runtime_default_background(atri->background);
}

AtriRuntime* atri_runtime_create(void) {
#ifdef CONFIG_PET_RESOURCE_OTA
    return NULL; /* BOX3 loads a separately validated resource partition. */
#else
    const AtriAssets assets = {
        _binary_ATRI_moc3_start, (size_t)(_binary_ATRI_moc3_end - _binary_ATRI_moc3_start),
        (const uint16_t*)_binary_texture_00_rgb565_start, _binary_texture_00_a8_start,
        ATRI_TEXTURE_EDGE, ATRI_TEXTURE_EDGE, true
    };
    if (_binary_texture_00_rgb565_end - _binary_texture_00_rgb565_start != ATRI_TEXTURE_EDGE * ATRI_TEXTURE_EDGE * 2 ||
        _binary_texture_00_a8_end - _binary_texture_00_a8_start != ATRI_TEXTURE_EDGE * ATRI_TEXTURE_EDGE)
        return NULL;
    return atri_runtime_create_assets(&assets, NULL);
#endif
}

AtriRuntime* atri_runtime_create_assets(const AtriAssets* assets, const uint16_t* background) {
    if (!assets || !assets->moc || !assets->rgb565 || !assets->a8 || assets->moc_size < 64 ||
        assets->moc_size > 0x300000 || !assets->texture_width || !assets->texture_height ||
        assets->texture_width > 2048 || assets->texture_height > 2048) return NULL;
    AtriRuntime* atri =
        heap_caps_calloc(1, sizeof(AtriRuntime), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!atri) {
        ESP_LOGE(TAG, "runtime PSRAM allocation failed");
        return NULL;
    }
    atri->assets = *assets;
    const size_t moc_size = assets->moc_size;
    atri->moc_memory =
        heap_caps_aligned_alloc(csmAlignofMoc, moc_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!atri->moc_memory) {
        ESP_LOGE(TAG, "MOC PSRAM allocation failed");
        goto fail;
    }
    memcpy(atri->moc_memory, assets->moc, moc_size);
    if (!csmHasMocConsistency(atri->moc_memory, (unsigned int)moc_size)) {
        ESP_LOGE(TAG, "MOC consistency check failed");
        goto fail;
    }
    atri->moc = csmReviveMocInPlace(atri->moc_memory, (unsigned int)moc_size);
    if (!atri->moc) {
        ESP_LOGE(TAG, "MOC revive failed");
        goto fail;
    }
    const unsigned int model_size = csmGetSizeofModel(atri->moc);
    if (!model_size) {
        ESP_LOGE(TAG, "invalid model memory size");
        goto fail;
    }
    atri->model_memory =
        heap_caps_aligned_alloc(csmAlignofModel, model_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!atri->model_memory) {
        ESP_LOGE(TAG, "model PSRAM allocation failed");
        goto fail;
    }
    atri->model = csmInitializeModelInPlace(atri->moc, atri->model_memory, model_size);
    if (!atri->model) {
        ESP_LOGE(TAG, "model initialization failed");
        goto fail;
    }
    const size_t canvas_bytes = ATRI_RENDER_WIDTH * ATRI_RENDER_HEIGHT * sizeof(uint16_t);
    atri->render_canvas = heap_caps_malloc(canvas_bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    atri->background = heap_caps_malloc(canvas_bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!atri->render_canvas || !atri->background) {
        ESP_LOGE(TAG, "canvas PSRAM allocation failed");
        goto fail;
    }
    atri_runtime_set_background(atri, background);
    reset_model_parameters(atri);
    atri->param_angle_x = find_param_index(atri->model, "ParamAngleX");
    atri->param_angle_y = find_param_index(atri->model, "ParamAngleY");
    atri->param_angle_z = find_param_index(atri->model, "ParamAngleZ");
    atri->param_body_angle_x = find_param_index(atri->model, "ParamBodyAngleX");
    atri->param_body_angle_y = find_param_index(atri->model, "ParamBodyAngleY");
    atri->param_body_angle_z = find_param_index(atri->model, "ParamBodyAngleZ");
    atri->param_eye_ball_x = find_param_index(atri->model, "ParamEyeBallX");
    atri->param_eye_ball_y = find_param_index(atri->model, "ParamEyeBallY");
    atri->param_eye_l_open = find_param_index(atri->model, "ParamEyeLOpen");
    atri->param_eye_r_open = find_param_index(atri->model, "ParamEyeROpen");
    atri->param_brow_l_y = find_param_index(atri->model, "ParamBrowLY");
    atri->param_brow_r_y = find_param_index(atri->model, "ParamBrowRY");
    atri->param_mouth_form = find_param_index(atri->model, "ParamMouthForm");
    atri->param_mouth_open_y = find_param_index(atri->model, "ParamMouthOpenY");
    atri->param_cheek = find_param_index(atri->model, "ParamCheek");
    atri->param_breath = find_param_index(atri->model, "ParamBreath");
    /* Klee Param12/13 control the skirt, not ATRI's arms. */
    atri->param_hand_left = -1;
    atri->param_hand_right = -1;
    atri->tap_action = ATRI_TAP_ACTION_NONE;
    atri->tap_rng = (uint32_t)esp_timer_get_time() ^ 0xA7125EEDu;
    atri->view_center_x = ATRI_VIEW_CENTER_X;

    ESP_LOGI(TAG, "Live2D ready: moc=%u model=%u working_canvas=%u bytes; render=%dx%d",
             (unsigned int)moc_size, model_size, (unsigned int)(canvas_bytes * 2),
             ATRI_RENDER_WIDTH, ATRI_RENDER_HEIGHT);
    return atri;

fail:
    atri_runtime_destroy(atri);
    return NULL;
}

bool atri_runtime_render(AtriRuntime* atri, uint16_t* full_frame, const AtriInput* input,
                         bool dialogue, float mouth) {
    if (!atri || !full_frame) {
        return false;
    }
    const AtriInput no_input = {0};
    if (!input) {
        input = &no_input;
    }
    if (dialogue != atri->dialogue) {
        atri->dialogue = dialogue;
        atri->tap_action = ATRI_TAP_ACTION_NONE;
        atri->shake_alternations = 0;
        atri->last_shake_dir = 0;
        atri->last_shake_edge_us = 0;
        /* Both edges discard a held press: only release/re-press starts a tap. */
        atri->was_touched = input->touch.pressed;
        atri->touch_action_consumed = true;
        if (dialogue) {
            reset_model_parameters(atri);
            atri->smoothed_x = atri->smoothed_y = 0.0f;
            atri->smoothed_imu_x = atri->smoothed_imu_y = 0.0f;
            atri->smoothed_gyro_z = atri->smoothed_view_imu_x = 0.0f;
            atri->view_center_x = ATRI_VIEW_CENTER_X;
        }
    }
    if (dialogue) {
        /* Keep touch feedback and tap actions, but drop the IMU so moving the
         * board cannot disturb the conversation pose. Apply the mouth last so
         * speaker PCM remains authoritative over touch effects. */
        AtriInput touch_only = *input;
        touch_only.imu = (AtriImuState){0};
        update_touch_parameters(atri, &touch_only);
        if (!isfinite(mouth)) {
            mouth = 0.0f;
        }
        if (mouth < 0.0f) {
            mouth = 0.0f;
        } else if (mouth > 1.0f) {
            mouth = 1.0f;
        }
        set_param_if_present(atri->model, atri->param_mouth_open_y, mouth);
    } else {
        update_touch_parameters(atri, input);
        /* Native touch motions include speech; only speaker audio may open the mouth. */
        set_param_if_present(atri->model, atri->param_mouth_open_y, 0.0f);
    }
    csmResetDrawableDynamicFlags(atri->model);
    csmUpdateModel(atri->model);

    const OpenLive2DLVGLTexture textures[2] = {{
        .rgb565 = atri->assets.rgb565,
        .a8 = atri->assets.a8,
        .width = atri->assets.texture_width,
        .height = atri->assets.texture_height,
        .format = OPENLIVE2D_LVGL_TEXTURE_RGB565_A8,
    }, {
        .rgb565 = atri->assets.rgb565_second, .a8 = atri->assets.a8_second,
        .width = atri->assets.second_width, .height = atri->assets.second_height,
        .format = OPENLIVE2D_LVGL_TEXTURE_RGB565_A8,
    }};
    const OpenLive2DLVGLDrawOptions options = {
        .canvas_width = ATRI_RENDER_WIDTH,
        .canvas_height = ATRI_RENDER_HEIGHT,
        .background_rgb565 = 0x0000,
        .background_rgb565_pixels = atri->background,
        .texture_filter = OPENLIVE2D_LVGL_TEXTURE_FILTER_BILINEAR,
        .edge_aa = OPENLIVE2D_LVGL_EDGE_AA_NONE,
        .round_mask_enabled = 0,
        .view_scale = atri->assets.rgb565_second ? 1.0f : ATRI_VIEW_SCALE,
        .view_center_x = atri->view_center_x,
        .view_center_y = atri->assets.rgb565_second ? 0.5f : ATRI_VIEW_CENTER_Y,
    };
    if (!openlive2d_lvgl_renderer_draw_model_rgb565_rect_multi(atri->model, textures, atri->assets.rgb565_second ? 2 : 1, &options,
                                                         atri->render_canvas, 0, 0,
                                                         ATRI_RENDER_WIDTH, ATRI_RENDER_HEIGHT)) {
        return false;
    }
    scale_render_to_display(atri->render_canvas, full_frame);
    return true;
}
