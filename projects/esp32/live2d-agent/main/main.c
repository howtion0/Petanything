#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Live2DCubismCore.h"
#include "audio_tone.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "openlive2d/renderers/lvgl_renderer.h"
#include "openlive2d_board_touch_amoled_1_8.h"
#include "gateway_wifi.h"
#include "remote_dispatch.h"
#include "remote_wireless.h"

extern const uint8_t _binary_ATRI_moc3_start[] asm("_binary_ATRI_moc3_start");
extern const uint8_t _binary_ATRI_moc3_end[] asm("_binary_ATRI_moc3_end");
extern const uint8_t _binary_texture_00_rgb565_start[] asm("_binary_texture_00_rgb565_start");
extern const uint8_t _binary_texture_00_rgb565_end[] asm("_binary_texture_00_rgb565_end");
extern const uint8_t _binary_texture_00_a8_start[] asm("_binary_texture_00_a8_start");
extern const uint8_t _binary_texture_00_a8_end[] asm("_binary_texture_00_a8_end");
extern const uint8_t _binary_room_window_240x320_rgb565_start[] asm("_binary_room_window_240x320_rgb565_start");
extern const uint8_t _binary_room_window_240x320_rgb565_end[] asm("_binary_room_window_240x320_rgb565_end");
extern const uint8_t _binary_atri_voice_015_16k_s16le_stereo_raw_start[] asm("_binary_atri_voice_015_16k_s16le_stereo_raw_start");
extern const uint8_t _binary_atri_voice_015_16k_s16le_stereo_raw_end[] asm("_binary_atri_voice_015_16k_s16le_stereo_raw_end");
extern const uint8_t _binary_atri_voice_016_16k_s16le_stereo_raw_start[] asm("_binary_atri_voice_016_16k_s16le_stereo_raw_start");
extern const uint8_t _binary_atri_voice_016_16k_s16le_stereo_raw_end[] asm("_binary_atri_voice_016_16k_s16le_stereo_raw_end");
extern const uint8_t _binary_atri_voice_017_16k_s16le_stereo_raw_start[] asm("_binary_atri_voice_017_16k_s16le_stereo_raw_start");
extern const uint8_t _binary_atri_voice_017_16k_s16le_stereo_raw_end[] asm("_binary_atri_voice_017_16k_s16le_stereo_raw_end");
extern const uint8_t _binary_atri_voice_018_16k_s16le_stereo_raw_start[] asm("_binary_atri_voice_018_16k_s16le_stereo_raw_start");
extern const uint8_t _binary_atri_voice_018_16k_s16le_stereo_raw_end[] asm("_binary_atri_voice_018_16k_s16le_stereo_raw_end");

#define ATRI_TEXTURE_EDGE 512
#define ATRI_LCD_WIDTH OPENLIVE2D_BOARD_LCD_H_RES
#define ATRI_LCD_HEIGHT OPENLIVE2D_BOARD_LCD_V_RES
#define ATRI_RENDER_SCALE_DIV 2
#define ATRI_RENDER_WIDTH (ATRI_LCD_WIDTH / ATRI_RENDER_SCALE_DIV)
#define ATRI_RENDER_HEIGHT (ATRI_LCD_HEIGHT / ATRI_RENDER_SCALE_DIV)
#define ATRI_RENDER_PERIOD_MS 180
#define ATRI_REFRESH_RENDER_BASE_WIDTH 176
#define ATRI_REFRESH_RENDER_Y_START 0
#define ATRI_REFRESH_RENDER_Y_END ATRI_RENDER_HEIGHT
#define ATRI_VIEW_SCALE 1.89f
#define ATRI_VIEW_CENTER_X 0.50f
#define ATRI_VIEW_CENTER_Y 0.71f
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
#define ATRI_LCD_QUEUE_LENGTH 2
#define ATRI_TAP_RANDOM_ACTION_COUNT 8
#define ATRI_HAND_RAISE_VALUE 30.0f
#define ATRI_HAND_REST_VALUE 0.0f
#define ATRI_AUDIO_SAMPLE_RATE_HZ 16000
#define ATRI_AUDIO_CLIP_GAP_MS 1200
#define ATRI_AUDIO_PLAYLIST_REPEAT_MS 5000
#define ATRI_REMOTE_AUDIO_LOW_WATERMARK_BYTES (64 * 1024)
#define ATRI_REMOTE_AUDIO_READ_CHUNK_BYTES 1024
#define ATRI_REMOTE_AUDIO_LOG_INTERVAL_MS 1000
#define ATRI_WIFI_GATEWAY_START_DELAY_MS 8000

static const char* TAG = "openlive2d_atri";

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

typedef struct AtriLcdSubmit {
    uint16_t* pixels;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    uint8_t canvas_index;
} AtriLcdSubmit;

typedef struct AtriAudioClip {
    const char* name;
    const uint8_t* start;
    const uint8_t* end;
} AtriAudioClip;

typedef struct AtriAudioCommand {
    char clip_id[REMOTE_CMD_ARG_MAX];
} AtriAudioCommand;

typedef struct AtriRuntime {
    csmMoc* moc;
    csmModel* model;
    void* moc_memory;
    void* model_memory;
    uint16_t* render_canvas[2];
    uint16_t* display_canvas[2];
    uint16_t* scratch;
    uint16_t* background;
    SemaphoreHandle_t canvas_available[2];
    QueueHandle_t lcd_queue;
    QueueHandle_t audio_queue;
    TaskHandle_t lcd_task;
    TaskHandle_t render_task;
    uint8_t canvas_index;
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
    uint32_t frame_count;
    uint64_t render_time_us;
    uint64_t model_time_us;
    uint64_t draw_time_us;
    uint64_t finish_time_us;
    uint64_t swap_time_us;
    uint64_t submit_queue_time_us;
    uint64_t lcd_submit_time_us;
    uint64_t tap_action_start_us;
    uint64_t last_shake_edge_us;
    uint64_t last_shake_action_us;
    int refresh_prev_x_start;
    int refresh_prev_x_end;
    uint32_t tap_rng;
    uint32_t tap_trigger_count;
    uint32_t lcd_submit_count;
    AtriTapAction tap_action;
    int8_t last_shake_dir;
    uint8_t shake_alternations;
    bool lcd_submit_ready;
    bool was_touched;
    bool imu_origin_ready;
    bool imu_logged;
    bool first_frame_logged;
    bool refresh_prev_valid;
} AtriRuntime;

static AtriRuntime s_atri;
static uint8_t s_remote_audio_read_buffer[ATRI_REMOTE_AUDIO_READ_CHUNK_BYTES];

static bool render_atri(AtriRuntime* atri);
static const AtriAudioClip* find_audio_clip(const char* clip_id);

static const AtriAudioClip s_audio_clips[] = {
    {
        .name = "ATR_b102_015",
        .start = _binary_atri_voice_015_16k_s16le_stereo_raw_start,
        .end = _binary_atri_voice_015_16k_s16le_stereo_raw_end,
    },
    {
        .name = "ATR_b102_016",
        .start = _binary_atri_voice_016_16k_s16le_stereo_raw_start,
        .end = _binary_atri_voice_016_16k_s16le_stereo_raw_end,
    },
    {
        .name = "ATR_b102_017",
        .start = _binary_atri_voice_017_16k_s16le_stereo_raw_start,
        .end = _binary_atri_voice_017_16k_s16le_stereo_raw_end,
    },
    {
        .name = "ATR_b102_018",
        .start = _binary_atri_voice_018_16k_s16le_stereo_raw_start,
        .end = _binary_atri_voice_018_16k_s16le_stereo_raw_end,
    },
};

static const size_t s_audio_clip_count = sizeof(s_audio_clips) / sizeof(s_audio_clips[0]);

static const char* reset_reason_name(esp_reset_reason_t reason)
{
    switch (reason)
    {
    case ESP_RST_POWERON:
        return "poweron";
    case ESP_RST_EXT:
        return "external";
    case ESP_RST_SW:
        return "software";
    case ESP_RST_PANIC:
        return "panic";
    case ESP_RST_INT_WDT:
        return "interrupt_wdt";
    case ESP_RST_TASK_WDT:
        return "task_wdt";
    case ESP_RST_WDT:
        return "other_wdt";
    case ESP_RST_DEEPSLEEP:
        return "deepsleep";
    case ESP_RST_BROWNOUT:
        return "brownout";
    case ESP_RST_SDIO:
        return "sdio";
    case ESP_RST_USB:
        return "usb";
    case ESP_RST_JTAG:
        return "jtag";
    case ESP_RST_EFUSE:
        return "efuse";
    case ESP_RST_PWR_GLITCH:
        return "power_glitch";
    case ESP_RST_CPU_LOCKUP:
        return "cpu_lockup";
    case ESP_RST_UNKNOWN:
    default:
        return "unknown";
    }
}

static bool clip_id_matches(const char* requested, const char* name)
{
    if (strcmp(requested, name) == 0)
    {
        return true;
    }
    const char* suffix = strrchr(name, '_');
    return suffix && strcmp(requested, suffix + 1) == 0;
}

static const AtriAudioClip* find_audio_clip(const char* clip_id)
{
    if (!clip_id || clip_id[0] == '\0')
    {
        return NULL;
    }
    for (size_t i = 0; i < s_audio_clip_count; ++i)
    {
        if (clip_id_matches(clip_id, s_audio_clips[i].name))
        {
            return &s_audio_clips[i];
        }
    }
    return NULL;
}

static void atri_audio_task(void* param)
{
    AtriRuntime* atri = (AtriRuntime*)param;
    vTaskDelay(pdMS_TO_TICKS(3000));

    esp_err_t err = audio_tone_init(ATRI_AUDIO_SAMPLE_RATE_HZ);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "audio init failed: %s", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }

    while (1)
    {
        RemoteAudioStreamInfo stream = remote_dispatch_audio_stream_info();
        if (stream.active &&
            (stream.buffered_bytes >= ATRI_REMOTE_AUDIO_LOW_WATERMARK_BYTES || stream.finished))
        {
            ESP_LOGI(TAG, "remote audio stream play start buffered=%u received=%u finished=%d",
                (unsigned int)stream.buffered_bytes,
                (unsigned int)stream.total_received_bytes,
                stream.finished ? 1 : 0);
            TickType_t last_audio_log = 0;
            while (1)
            {
                size_t read = remote_dispatch_audio_stream_read(
                    s_remote_audio_read_buffer, sizeof(s_remote_audio_read_buffer));
                if (read > 0)
                {
                    err = audio_tone_write_pcm_s16le_mono_as_stereo(s_remote_audio_read_buffer, read);
                    if (err != ESP_OK)
                    {
                        ESP_LOGW(TAG, "remote audio stream write failed: %s", esp_err_to_name(err));
                        remote_dispatch_audio_stream_cancel();
                        break;
                    }
                    TickType_t now = xTaskGetTickCount();
                    if (now - last_audio_log >= pdMS_TO_TICKS(ATRI_REMOTE_AUDIO_LOG_INTERVAL_MS))
                    {
                        stream = remote_dispatch_audio_stream_info();
                        ESP_LOGI(TAG,
                            "remote audio stream state fill=%u free=%u received=%u read=%u high=%u finished=%d active=%d",
                            (unsigned int)stream.buffered_bytes,
                            (unsigned int)stream.free_bytes,
                            (unsigned int)stream.total_received_bytes,
                            (unsigned int)stream.total_read_bytes,
                            (unsigned int)stream.high_water_bytes,
                            stream.finished ? 1 : 0,
                            stream.active ? 1 : 0);
                        last_audio_log = now;
                    }
                    continue;
                }

                stream = remote_dispatch_audio_stream_info();
                if (!stream.active)
                {
                    ESP_LOGI(TAG, "remote audio stream play done received=%u heap_sram=%u heap_psram=%u",
                        (unsigned int)stream.total_received_bytes,
                        (unsigned int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                        (unsigned int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
                    break;
                }
                TickType_t now = xTaskGetTickCount();
                if (now - last_audio_log >= pdMS_TO_TICKS(ATRI_REMOTE_AUDIO_LOG_INTERVAL_MS))
                {
                    ESP_LOGI(TAG,
                        "remote audio stream wait fill=%u free=%u received=%u read=%u high=%u finished=%d active=%d",
                        (unsigned int)stream.buffered_bytes,
                        (unsigned int)stream.free_bytes,
                        (unsigned int)stream.total_received_bytes,
                        (unsigned int)stream.total_read_bytes,
                        (unsigned int)stream.high_water_bytes,
                        stream.finished ? 1 : 0,
                        stream.active ? 1 : 0);
                    last_audio_log = now;
                }
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            continue;
        }

        AtriAudioCommand command = {0};
        if (!atri->audio_queue || xQueueReceive(atri->audio_queue, &command, pdMS_TO_TICKS(50)) != pdPASS)
        {
            continue;
        }

        const AtriAudioClip* clip = find_audio_clip(command.clip_id);
        if (!clip)
        {
            ESP_LOGW(TAG, "voice clip %s not found", command.clip_id);
            continue;
        }

        const size_t pcm_size = (size_t)(clip->end - clip->start);
        ESP_LOGI(TAG, "play voice clip %s bytes=%u", clip->name, (unsigned int)pcm_size);
        err = audio_tone_play_flash_pcm_s16le_stereo(clip->start, pcm_size);
        if (err != ESP_OK)
        {
            ESP_LOGW(TAG, "voice clip %s play failed: %s", clip->name, esp_err_to_name(err));
        }
        vTaskDelay(pdMS_TO_TICKS(ATRI_AUDIO_CLIP_GAP_MS));
    }
}

static esp_err_t start_audio_task(AtriRuntime* atri)
{
    atri->audio_queue = xQueueCreate(4, sizeof(AtriAudioCommand));
    ESP_RETURN_ON_FALSE(atri->audio_queue, ESP_ERR_NO_MEM, TAG, "audio command queue failed");
    BaseType_t ok = xTaskCreatePinnedToCore(
        atri_audio_task,
        "atri_audio_cpu0",
        1024 * 4,
        atri,
        7,
        NULL,
        0);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

static void* psram_aligned_alloc(size_t alignment, size_t size)
{
    void* ptr = heap_caps_aligned_alloc(alignment, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!ptr)
    {
        ptr = heap_caps_aligned_alloc(alignment, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    }
    return ptr;
}

static int find_param_index(csmModel* model, const char* id)
{
    const int count = csmGetParameterCount(model);
    const char** ids = csmGetParameterIds(model);
    for (int i = 0; i < count; ++i)
    {
        if (ids[i] && strcmp(ids[i], id) == 0)
        {
            return i;
        }
    }
    return -1;
}

static void set_param_if_present(csmModel* model, int index, float value)
{
    if (index < 0)
    {
        return;
    }
    float* values = csmGetParameterValues(model);
    const float* mins = csmGetParameterMinimumValues(model);
    const float* maxs = csmGetParameterMaximumValues(model);
    if (value < mins[index])
    {
        value = mins[index];
    }
    else if (value > maxs[index])
    {
        value = maxs[index];
    }
    values[index] = value;
}

static void add_param_if_present(csmModel* model, int index, float delta)
{
    if (index < 0)
    {
        return;
    }
    float* values = csmGetParameterValues(model);
    const float* mins = csmGetParameterMinimumValues(model);
    const float* maxs = csmGetParameterMaximumValues(model);
    float value = values[index] + delta;
    if (value < mins[index])
    {
        value = mins[index];
    }
    else if (value > maxs[index])
    {
        value = maxs[index];
    }
    values[index] = value;
}

static void reset_param_if_present(csmModel* model, int index)
{
    if (index < 0)
    {
        return;
    }
    float* values = csmGetParameterValues(model);
    const float* defaults = csmGetParameterDefaultValues(model);
    values[index] = defaults[index];
}

static void reset_tap_action_params(AtriRuntime* atri)
{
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

static const char* tap_action_name(AtriTapAction action)
{
    switch (action)
    {
    case ATRI_TAP_ACTION_TALK:
        return "talk";
    case ATRI_TAP_ACTION_NOD:
        return "nod";
    case ATRI_TAP_ACTION_WAVE:
        return "wave";
    case ATRI_TAP_ACTION_SHY:
        return "shy";
    case ATRI_TAP_ACTION_RAISE_LEFT_HAND:
        return "raise_left_hand";
    case ATRI_TAP_ACTION_RAISE_RIGHT_HAND:
        return "raise_right_hand";
    case ATRI_TAP_ACTION_RAISE_BOTH_HANDS:
        return "raise_both_hands";
    case ATRI_TAP_ACTION_THINK:
        return "think";
    case ATRI_TAP_ACTION_NONE:
    default:
        return "none";
    }
}

static bool parse_tap_action_name(const char* name, AtriTapAction* out)
{
    if (!name || !out)
    {
        return false;
    }
    if (strcmp(name, "talk") == 0)
    {
        *out = ATRI_TAP_ACTION_TALK;
    }
    else if (strcmp(name, "nod") == 0)
    {
        *out = ATRI_TAP_ACTION_NOD;
    }
    else if (strcmp(name, "wave") == 0)
    {
        *out = ATRI_TAP_ACTION_WAVE;
    }
    else if (strcmp(name, "shy") == 0)
    {
        *out = ATRI_TAP_ACTION_SHY;
    }
    else if (strcmp(name, "raise_left_hand") == 0)
    {
        *out = ATRI_TAP_ACTION_RAISE_LEFT_HAND;
    }
    else if (strcmp(name, "raise_right_hand") == 0)
    {
        *out = ATRI_TAP_ACTION_RAISE_RIGHT_HAND;
    }
    else if (strcmp(name, "raise_both_hands") == 0)
    {
        *out = ATRI_TAP_ACTION_RAISE_BOTH_HANDS;
    }
    else if (strcmp(name, "think") == 0)
    {
        *out = ATRI_TAP_ACTION_THINK;
    }
    else
    {
        return false;
    }
    return true;
}

static void start_random_action(AtriRuntime* atri, uint32_t seed_a, uint32_t seed_b, const char* source)
{
    uint32_t seed = (uint32_t)esp_timer_get_time();
    seed ^= (seed_a << 16) ^ seed_b ^ atri->last_imu_sample_count;
    atri->tap_rng = atri->tap_rng * 1664525u + 1013904223u + seed;
    atri->tap_action = (AtriTapAction)(1u + (atri->tap_rng % ATRI_TAP_RANDOM_ACTION_COUNT));
    atri->tap_action_start_us = (uint64_t)esp_timer_get_time();
    ESP_LOGI(TAG, "%s action %s", source, tap_action_name(atri->tap_action));
}

static void start_tap_action(AtriRuntime* atri, AtriTapAction action, const char* source)
{
    atri->tap_action = action;
    atri->tap_action_start_us = (uint64_t)esp_timer_get_time();
    ESP_LOGI(TAG, "%s action %s", source, tap_action_name(atri->tap_action));
}

static void start_random_tap_action(AtriRuntime* atri, uint16_t x, uint16_t y)
{
    atri->tap_trigger_count++;
    if (atri->tap_trigger_count == 1 || (atri->tap_trigger_count % 4u) == 0u)
    {
        start_tap_action(atri, ATRI_TAP_ACTION_THINK, "tap");
        return;
    }
    start_random_action(atri, x, y, "tap");
}

static void queue_audio_clip(AtriRuntime* atri, const char* clip_id)
{
    if (!atri->audio_queue)
    {
        ESP_LOGW(TAG, "audio queue not ready");
        return;
    }

    AtriAudioCommand command = {0};
    strlcpy(command.clip_id, clip_id, sizeof(command.clip_id));
    if (xQueueSend(atri->audio_queue, &command, 0) != pdPASS)
    {
        ESP_LOGW(TAG, "audio queue full, dropped clip %s", clip_id);
    }
}

static void handle_remote_command(AtriRuntime* atri, const RemoteCmd* cmd)
{
    switch (cmd->type)
    {
    case REMOTE_CMD_PING:
        ESP_LOGI(TAG, "remote ping");
        break;
    case REMOTE_CMD_WAVE:
        start_tap_action(atri, ATRI_TAP_ACTION_WAVE, "remote");
        break;
    case REMOTE_CMD_SPEAK:
        ESP_LOGI(TAG, "remote speak %s", cmd->arg0);
        queue_audio_clip(atri, cmd->arg0);
        break;
    case REMOTE_CMD_MOTION:
        if (strcmp(cmd->arg0, "random") == 0)
        {
            start_random_action(atri, atri->frame_count, atri->last_imu_sample_count, "remote");
            break;
        }
        AtriTapAction action = ATRI_TAP_ACTION_NONE;
        if (parse_tap_action_name(cmd->arg0, &action))
        {
            start_tap_action(atri, action, "remote");
        }
        else
        {
            ESP_LOGW(TAG, "unknown remote motion %s", cmd->arg0);
        }
        break;
    case REMOTE_CMD_FACE:
    case REMOTE_CMD_LOOK:
    case REMOTE_CMD_AUDIO_START:
    case REMOTE_CMD_AUDIO_STOP:
        ESP_LOGW(TAG, "remote command %s not implemented arg0=%s",
            remote_protocol_cmd_type_name(cmd->type),
            cmd->arg0);
        break;
    case REMOTE_CMD_UNKNOWN:
    default:
        ESP_LOGW(TAG, "unknown remote command %s", cmd->arg0);
        break;
    }
}

static void process_remote_commands(AtriRuntime* atri)
{
    RemoteCmd cmd = {0};
    uint8_t processed = 0;
    while (processed < 4 && remote_dispatch_receive(&cmd, 0))
    {
        handle_remote_command(atri, &cmd);
        processed++;
    }
}

static float smoothstep(float x)
{
    if (x < 0.0f)
    {
        x = 0.0f;
    }
    else if (x > 1.0f)
    {
        x = 1.0f;
    }
    return x * x * (3.0f - 2.0f * x);
}

static float action_value_at(const AtriActionKey* keys, size_t key_count, float phase)
{
    if (key_count == 0)
    {
        return 0.0f;
    }
    if (phase <= keys[0].phase)
    {
        return keys[0].value;
    }
    if (phase >= keys[key_count - 1].phase)
    {
        return keys[key_count - 1].value;
    }
    for (size_t i = 0; i + 1 < key_count; ++i)
    {
        const AtriActionKey* a = &keys[i];
        const AtriActionKey* b = &keys[i + 1];
        if (phase >= a->phase && phase <= b->phase)
        {
            const float span = b->phase - a->phase;
            const float local = span > 0.0f ? smoothstep((phase - a->phase) / span) : 1.0f;
            return a->value + (b->value - a->value) * local;
        }
    }
    return keys[key_count - 1].value;
}

static void apply_think_action(AtriRuntime* atri, float phase)
{
    static const AtriActionKey left_hand[] = {
        {0.0f, 0.0f},
        {0.25f, 15.0f},
        {0.80f, 15.0f},
        {1.0f, 0.0f},
    };
    static const AtriActionKey right_hand[] = {
        {0.0f, 0.0f},
        {0.20f, 30.0f},
        {0.82f, 30.0f},
        {1.0f, 0.0f},
    };
    static const AtriActionKey body_z[] = {
        {0.0f, 0.0f},
        {0.30f, -8.0f},
        {0.82f, -8.0f},
        {1.0f, 0.0f},
    };
    static const AtriActionKey angle_y[] = {
        {0.0f, 0.0f},
        {0.20f, -20.0f},
        {0.55f, -12.0f},
        {0.78f, -16.0f},
        {1.0f, 0.0f},
    };
    static const AtriActionKey eye_open[] = {
        {0.0f, 0.75f},
        {0.18f, 0.38f},
        {0.78f, 0.42f},
        {1.0f, 0.75f},
    };
    static const AtriActionKey mouth_form[] = {
        {0.0f, 0.0f},
        {0.25f, -0.55f},
        {0.80f, -0.55f},
        {1.0f, 0.0f},
    };
    static const AtriActionKey cheek[] = {
        {0.0f, 0.0f},
        {0.24f, 0.72f},
        {0.78f, 0.72f},
        {1.0f, 0.0f},
    };

    set_param_if_present(atri->model, atri->param_hand_left,
        action_value_at(left_hand, sizeof(left_hand) / sizeof(left_hand[0]), phase));
    set_param_if_present(atri->model, atri->param_hand_right,
        action_value_at(right_hand, sizeof(right_hand) / sizeof(right_hand[0]), phase));
    set_param_if_present(atri->model, atri->param_body_angle_z,
        action_value_at(body_z, sizeof(body_z) / sizeof(body_z[0]), phase));
    set_param_if_present(atri->model, atri->param_angle_y,
        action_value_at(angle_y, sizeof(angle_y) / sizeof(angle_y[0]), phase));
    set_param_if_present(atri->model, atri->param_eye_l_open,
        action_value_at(eye_open, sizeof(eye_open) / sizeof(eye_open[0]), phase));
    set_param_if_present(atri->model, atri->param_eye_r_open,
        action_value_at(eye_open, sizeof(eye_open) / sizeof(eye_open[0]), phase));
    set_param_if_present(atri->model, atri->param_mouth_form,
        action_value_at(mouth_form, sizeof(mouth_form) / sizeof(mouth_form[0]), phase));
    set_param_if_present(atri->model, atri->param_cheek,
        action_value_at(cheek, sizeof(cheek) / sizeof(cheek[0]), phase));
}

static void update_shake_action(AtriRuntime* atri, float imu_y, bool touch_pressed)
{
    if (touch_pressed || !atri->imu_origin_ready || atri->tap_action != ATRI_TAP_ACTION_NONE)
    {
        return;
    }

    uint64_t now_us = (uint64_t)esp_timer_get_time();
    if (now_us - atri->last_shake_action_us < ATRI_SHAKE_COOLDOWN_US)
    {
        return;
    }

    int8_t dir = 0;
    if (imu_y >= ATRI_SHAKE_TRIGGER_THRESHOLD)
    {
        dir = 1;
    }
    else if (imu_y <= -ATRI_SHAKE_TRIGGER_THRESHOLD)
    {
        dir = -1;
    }
    else if (fabsf(imu_y) < ATRI_SHAKE_RESET_THRESHOLD)
    {
        atri->last_shake_dir = 0;
        return;
    }
    else
    {
        return;
    }

    if (dir == atri->last_shake_dir)
    {
        return;
    }

    if (atri->last_shake_edge_us == 0 || now_us - atri->last_shake_edge_us > ATRI_SHAKE_WINDOW_US)
    {
        atri->shake_alternations = 0;
    }
    else
    {
        atri->shake_alternations++;
    }

    atri->last_shake_dir = dir;
    atri->last_shake_edge_us = now_us;

    if (atri->shake_alternations >= ATRI_SHAKE_REQUIRED_ALTERNATIONS)
    {
        atri->shake_alternations = 0;
        atri->last_shake_action_us = now_us;
        atri->tap_action = ATRI_TAP_ACTION_WAVE;
        atri->tap_action_start_us = now_us;
        ESP_LOGI(TAG, "shake action %s", tap_action_name(atri->tap_action));
    }
}

static void apply_tap_action(AtriRuntime* atri, uint64_t now_us)
{
    if (atri->tap_action == ATRI_TAP_ACTION_NONE)
    {
        return;
    }
    uint64_t elapsed_us = now_us - atri->tap_action_start_us;
    const uint64_t duration_us =
        atri->tap_action == ATRI_TAP_ACTION_THINK ? ATRI_THINK_ACTION_DURATION_US : ATRI_TAP_ACTION_DURATION_US;
    if (elapsed_us >= duration_us)
    {
        atri->tap_action = ATRI_TAP_ACTION_NONE;
        return;
    }

    float t = (float)elapsed_us / 1000000.0f;
    float phase = (float)elapsed_us / (float)duration_us;
    float ease = sinf(phase * 3.1415926f);
    switch (atri->tap_action)
    {
    case ATRI_TAP_ACTION_TALK:
        set_param_if_present(atri->model, atri->param_mouth_open_y, 0.35f + 0.55f * fabsf(sinf(t * 10.0f)));
        set_param_if_present(atri->model, atri->param_mouth_form, 0.55f * sinf(t * 6.0f));
        add_param_if_present(atri->model, atri->param_brow_l_y, 0.25f * ease);
        add_param_if_present(atri->model, atri->param_brow_r_y, 0.25f * ease);
        add_param_if_present(atri->model, atri->param_angle_z, sinf(t * 4.0f) * 3.0f * ease);
        break;
    case ATRI_TAP_ACTION_NOD:
        add_param_if_present(atri->model, atri->param_angle_y, -18.0f * fabsf(sinf(t * 6.5f)) * ease);
        add_param_if_present(atri->model, atri->param_body_angle_y, -8.0f * fabsf(sinf(t * 6.5f)) * ease);
        set_param_if_present(atri->model, atri->param_eye_l_open, 0.55f + 0.35f * fabsf(sinf(t * 4.0f)));
        set_param_if_present(atri->model, atri->param_eye_r_open, 0.55f + 0.35f * fabsf(sinf(t * 4.0f)));
        break;
    case ATRI_TAP_ACTION_WAVE:
        set_param_if_present(atri->model,
            atri->param_hand_right,
            (18.0f + 12.0f * fabsf(sinf(t * 7.0f))) * ease);
        set_param_if_present(atri->model, atri->param_hand_left, 8.0f * fabsf(sinf(t * 5.0f)) * ease);
        add_param_if_present(atri->model, atri->param_body_angle_z, sinf(t * 4.5f) * 8.0f * ease);
        set_param_if_present(atri->model, atri->param_mouth_open_y, 0.18f + 0.18f * fabsf(sinf(t * 8.0f)));
        break;
    case ATRI_TAP_ACTION_RAISE_LEFT_HAND:
        set_param_if_present(atri->model, atri->param_hand_left, ATRI_HAND_RAISE_VALUE * ease);
        set_param_if_present(atri->model, atri->param_hand_right, ATRI_HAND_REST_VALUE);
        add_param_if_present(atri->model, atri->param_body_angle_z, 5.0f * ease);
        add_param_if_present(atri->model, atri->param_angle_z, 3.0f * ease);
        set_param_if_present(atri->model, atri->param_mouth_open_y, 0.16f * ease);
        break;
    case ATRI_TAP_ACTION_RAISE_RIGHT_HAND:
        set_param_if_present(atri->model, atri->param_hand_right, ATRI_HAND_RAISE_VALUE * ease);
        set_param_if_present(atri->model, atri->param_hand_left, ATRI_HAND_REST_VALUE);
        add_param_if_present(atri->model, atri->param_body_angle_z, -5.0f * ease);
        add_param_if_present(atri->model, atri->param_angle_z, -3.0f * ease);
        set_param_if_present(atri->model, atri->param_mouth_open_y, 0.16f * ease);
        break;
    case ATRI_TAP_ACTION_RAISE_BOTH_HANDS:
        set_param_if_present(atri->model, atri->param_hand_left, ATRI_HAND_RAISE_VALUE * ease);
        set_param_if_present(atri->model, atri->param_hand_right, ATRI_HAND_RAISE_VALUE * ease);
        add_param_if_present(atri->model, atri->param_body_angle_y, -5.0f * ease);
        set_param_if_present(atri->model, atri->param_mouth_open_y, 0.22f + 0.12f * fabsf(sinf(t * 8.0f)) * ease);
        add_param_if_present(atri->model, atri->param_brow_l_y, 0.20f * ease);
        add_param_if_present(atri->model, atri->param_brow_r_y, 0.20f * ease);
        break;
    case ATRI_TAP_ACTION_SHY:
        set_param_if_present(atri->model, atri->param_cheek, 0.85f * ease);
        set_param_if_present(atri->model, atri->param_eye_l_open, 0.55f);
        set_param_if_present(atri->model, atri->param_eye_r_open, 0.55f);
        set_param_if_present(atri->model, atri->param_mouth_form, -0.45f * ease);
        add_param_if_present(atri->model, atri->param_angle_z, -7.0f * ease);
        break;
    case ATRI_TAP_ACTION_THINK:
        apply_think_action(atri, phase);
        break;
    case ATRI_TAP_ACTION_NONE:
    default:
        break;
    }
}

static uint16_t byte_swap16(uint16_t value)
{
    return (uint16_t)((value >> 8) | (value << 8));
}

static uint16_t lcd_pixel_from_rgb565(uint16_t value)
{
#if LV_COLOR_16_SWAP
    return byte_swap16(value);
#else
    return value;
#endif
}

static void update_touch_parameters(AtriRuntime* atri)
{
    OpenLive2DBoardTouchState touch = openlive2d_board_touch_amoled_1_8_get_touch();
    OpenLive2DBoardImuState imu = openlive2d_board_touch_amoled_1_8_get_imu();
    float target_x = 0.0f;
    float target_y = 0.0f;
    if (touch.pressed)
    {
        float x = (float)touch.x;
        float y = (float)touch.y;
        if (!atri->was_touched)
        {
            ESP_LOGI(TAG, "touch press x=%u y=%u", touch.x, touch.y);
            start_random_tap_action(atri, touch.x, touch.y);
        }
        atri->was_touched = true;
        if (x < 0.0f) x = 0.0f;
        if (y < 0.0f) y = 0.0f;
        if (x > (float)(ATRI_LCD_WIDTH - 1)) x = (float)(ATRI_LCD_WIDTH - 1);
        if (y > (float)(ATRI_LCD_HEIGHT - 1)) y = (float)(ATRI_LCD_HEIGHT - 1);
        target_x = (x / (float)(ATRI_LCD_WIDTH - 1)) * 2.0f - 1.0f;
        target_y = (y / (float)(ATRI_LCD_HEIGHT - 1)) * 2.0f - 1.0f;
    }
    else if (atri->was_touched)
    {
        ESP_LOGI(TAG, "touch release");
        atri->was_touched = false;
    }

    atri->smoothed_x += (target_x - atri->smoothed_x) * 0.24f;
    atri->smoothed_y += (target_y - atri->smoothed_y) * 0.24f;

    float imu_x = 0.0f;
    float imu_y = 0.0f;
    float view_imu_x = 0.0f;
    float gyro_z = 0.0f;
    if (imu.available)
    {
        if (!atri->imu_origin_ready)
        {
            atri->imu_origin_x = imu.angle_y_deg;
            atri->imu_origin_y = imu.angle_x_deg;
            atri->imu_origin_ready = true;
        }
        imu_x = (imu.angle_y_deg - atri->imu_origin_x) / ATRI_IMU_TILT_FULL_SCALE_DEG;
        imu_y = -(imu.angle_x_deg - atri->imu_origin_y) / ATRI_IMU_TILT_FULL_SCALE_DEG;
        view_imu_x = (imu.angle_y_deg - atri->imu_origin_x) / ATRI_IMU_VIEW_FULL_SCALE_DEG;
        gyro_z = imu.gyro_z_dps;
        if (imu_x < -1.0f) imu_x = -1.0f;
        if (imu_x > 1.0f) imu_x = 1.0f;
        if (imu_y < -1.0f) imu_y = -1.0f;
        if (imu_y > 1.0f) imu_y = 1.0f;
        if (view_imu_x < -1.0f) view_imu_x = -1.0f;
        if (view_imu_x > 1.0f) view_imu_x = 1.0f;
        atri->last_imu_sample_count = imu.sample_count;
        if (!atri->imu_logged)
        {
            ESP_LOGI(TAG, "imu ready ax=%.2fg ay=%.2fg az=%.2fg angle_x=%.2f angle_y=%.2f",
                (double)imu.acc_x_g,
                (double)imu.acc_y_g,
                (double)imu.acc_z_g,
                (double)imu.angle_x_deg,
                (double)imu.angle_y_deg);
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
    if (fabsf(imu_view_x) < ATRI_IMU_VIEW_DEADZONE)
    {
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

static void atri_lcd_submit_task(void* param)
{
    AtriRuntime* atri = (AtriRuntime*)param;
    AtriLcdSubmit submit = {0};
    while (1)
    {
        xQueueReceive(atri->lcd_queue, &submit, portMAX_DELAY);
        const int64_t lcd_start_us = esp_timer_get_time();
        esp_err_t draw_err = openlive2d_board_touch_amoled_1_8_draw_rgb565(
            submit.x_start, submit.y_start, submit.x_end, submit.y_end, submit.pixels);
        const int64_t lcd_end_us = esp_timer_get_time();
        atri->lcd_submit_time_us += (uint64_t)(lcd_end_us - lcd_start_us);
        atri->lcd_submit_count++;
        if (draw_err != ESP_OK)
        {
            ESP_LOGW(TAG, "LCD submit failed: %s", esp_err_to_name(draw_err));
        }
        xSemaphoreGive(atri->canvas_available[submit.canvas_index]);
    }
}

static void atri_render_task(void* param)
{
    AtriRuntime* atri = (AtriRuntime*)param;
    TickType_t wake = xTaskGetTickCount();
    while (1)
    {
        if (openlive2d_board_lvgl_lock(-1))
        {
            render_atri(atri);
            openlive2d_board_lvgl_unlock();
        }
        xTaskDelayUntil(&wake, pdMS_TO_TICKS(ATRI_RENDER_PERIOD_MS));
        vTaskDelay(pdMS_TO_TICKS(12));
    }
}

static esp_err_t start_lcd_submit_task(AtriRuntime* atri)
{
    atri->lcd_queue = xQueueCreate(ATRI_LCD_QUEUE_LENGTH, sizeof(AtriLcdSubmit));
    ESP_RETURN_ON_FALSE(atri->lcd_queue, ESP_ERR_NO_MEM, TAG, "LCD queue failed");
    for (size_t i = 0; i < 2; ++i)
    {
        atri->canvas_available[i] = xSemaphoreCreateBinary();
        ESP_RETURN_ON_FALSE(atri->canvas_available[i], ESP_ERR_NO_MEM, TAG, "canvas semaphore failed");
        xSemaphoreGive(atri->canvas_available[i]);
    }

    BaseType_t ok = xTaskCreatePinnedToCore(
        atri_lcd_submit_task,
        "atri_lcd_cpu0",
        1024 * 4,
        atri,
        6,
        &atri->lcd_task,
        0);
    ESP_RETURN_ON_FALSE(ok == pdPASS, ESP_ERR_NO_MEM, TAG, "LCD submit task failed");
    atri->lcd_submit_ready = true;
    return ESP_OK;
}

static esp_err_t start_render_task(AtriRuntime* atri)
{
    BaseType_t ok = xTaskCreatePinnedToCore(
        atri_render_task,
        "atri_render_cpu1",
        1024 * 20,
        atri,
        5,
        &atri->render_task,
        1);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

static void scale_render_to_display(const uint16_t* src, uint16_t* dst)
{
    for (int y = 0; y < ATRI_RENDER_HEIGHT; ++y)
    {
        uint16_t* dst0 = dst + (size_t)(y * 2) * ATRI_LCD_WIDTH;
        uint16_t* dst1 = dst0 + ATRI_LCD_WIDTH;
        const uint16_t* src_row = src + (size_t)y * ATRI_RENDER_WIDTH;
        for (int x = 0; x < ATRI_RENDER_WIDTH; ++x)
        {
            const uint16_t pixel = lcd_pixel_from_rgb565(src_row[x]);
            const int dx = x * 2;
            dst0[dx] = pixel;
            dst0[dx + 1] = pixel;
            dst1[dx] = pixel;
            dst1[dx + 1] = pixel;
        }
    }
}

static void scale_render_rect_to_display(
    const uint16_t* src,
    uint16_t* dst,
    int x_start,
    int y_start,
    int x_end,
    int y_end)
{
    const int out_w = (x_end - x_start) * ATRI_RENDER_SCALE_DIV;
    for (int y = y_start; y < y_end; ++y)
    {
        uint16_t* dst0 = dst + (size_t)((y - y_start) * 2) * (size_t)out_w;
        uint16_t* dst1 = dst0 + out_w;
        const uint16_t* src_row = src + (size_t)y * ATRI_RENDER_WIDTH;
        for (int x = x_start; x < x_end; ++x)
        {
            const uint16_t pixel = lcd_pixel_from_rgb565(src_row[x]);
            const int dx = (x - x_start) * 2;
            dst0[dx] = pixel;
            dst0[dx + 1] = pixel;
            dst1[dx] = pixel;
            dst1[dx + 1] = pixel;
        }
    }
}

static void get_refresh_render_rect(AtriRuntime* atri, int* x_start, int* y_start, int* x_end, int* y_end)
{
    const float view_shift_px = (ATRI_VIEW_CENTER_X - atri->view_center_x) * (float)ATRI_RENDER_WIDTH;
    int current_center_x = (ATRI_RENDER_WIDTH / 2) + (int)lroundf(view_shift_px);
    int current_x_start = current_center_x - (ATRI_REFRESH_RENDER_BASE_WIDTH / 2);
    if (current_x_start < 0)
    {
        current_x_start = 0;
    }
    if (current_x_start + ATRI_REFRESH_RENDER_BASE_WIDTH > ATRI_RENDER_WIDTH)
    {
        current_x_start = ATRI_RENDER_WIDTH - ATRI_REFRESH_RENDER_BASE_WIDTH;
    }
    int current_x_end = current_x_start + ATRI_REFRESH_RENDER_BASE_WIDTH;

    int dirty_x_start = current_x_start;
    int dirty_x_end = current_x_end;
    if (atri->refresh_prev_valid)
    {
        if (atri->refresh_prev_x_start < dirty_x_start)
        {
            dirty_x_start = atri->refresh_prev_x_start;
        }
        if (atri->refresh_prev_x_end > dirty_x_end)
        {
            dirty_x_end = atri->refresh_prev_x_end;
        }
    }

    atri->refresh_prev_x_start = current_x_start;
    atri->refresh_prev_x_end = current_x_end;
    atri->refresh_prev_valid = true;

    *x_start = dirty_x_start;
    *y_start = ATRI_REFRESH_RENDER_Y_START;
    *x_end = dirty_x_end;
    *y_end = ATRI_REFRESH_RENDER_Y_END;
}

static bool render_atri(AtriRuntime* atri)
{
    process_remote_commands(atri);

    int64_t model_start_us = esp_timer_get_time();
    const uint8_t canvas_index = atri->canvas_index;
    if (atri->lcd_submit_ready)
    {
        xSemaphoreTake(atri->canvas_available[canvas_index], portMAX_DELAY);
    }
    update_touch_parameters(atri);
    int refresh_x_start = 0;
    int refresh_y_start = 0;
    int refresh_x_end = 0;
    int refresh_y_end = 0;
    get_refresh_render_rect(atri, &refresh_x_start, &refresh_y_start, &refresh_x_end, &refresh_y_end);
    csmResetDrawableDynamicFlags(atri->model);
    csmUpdateModel(atri->model);
    int64_t model_end_us = esp_timer_get_time();

    const OpenLive2DLVGLTexture texture = {
        .rgba8888 = NULL,
        .rgb565 = (const uint16_t*)_binary_texture_00_rgb565_start,
        .a8 = _binary_texture_00_a8_start,
        .width = ATRI_TEXTURE_EDGE,
        .height = ATRI_TEXTURE_EDGE,
        .format = OPENLIVE2D_LVGL_TEXTURE_RGB565_A8,
    };
    const OpenLive2DLVGLDrawOptions options = {
        .canvas_width = ATRI_RENDER_WIDTH,
        .canvas_height = ATRI_RENDER_HEIGHT,
        .background_rgb565 = 0x0000,
        .background_rgb565_pixels = atri->background,
        .texture_filter = OPENLIVE2D_LVGL_TEXTURE_FILTER_BILINEAR,
        .edge_aa = OPENLIVE2D_LVGL_EDGE_AA_NONE,
        .round_mask_enabled = 0,
        .view_scale = ATRI_VIEW_SCALE,
        .view_center_x = atri->view_center_x,
        .view_center_y = ATRI_VIEW_CENTER_Y,
    };

    uint16_t* render_canvas = atri->render_canvas[canvas_index];
    int64_t draw_start_us = esp_timer_get_time();
    bool render_ok = false;
    int64_t draw_end_us = draw_start_us;
    int64_t finish_start_us = draw_start_us;
    int64_t finish_end_us = draw_start_us;
    render_ok = openlive2d_lvgl_renderer_draw_model_rgb565_rect(
                    atri->model, &texture, &options, render_canvas,
                    refresh_x_start,
                    refresh_y_start,
                    refresh_x_end,
                    refresh_y_end) != 0;
    draw_end_us = esp_timer_get_time();
    finish_start_us = draw_end_us;
    const bool finish_ok =
        openlive2d_lvgl_renderer_finish_rgb565(&options, render_canvas, atri->scratch) != 0;
    finish_end_us = esp_timer_get_time();
    render_ok = render_ok && finish_ok;
    if (!render_ok)
    {
        ESP_LOGW(TAG, "render failed");
        if (atri->lcd_submit_ready)
        {
            xSemaphoreGive(atri->canvas_available[canvas_index]);
        }
        return false;
    }
    int64_t swap_start_us = esp_timer_get_time();
    uint16_t* display_canvas = atri->display_canvas[canvas_index];
    scale_render_rect_to_display(render_canvas,
        display_canvas,
        refresh_x_start,
        refresh_y_start,
        refresh_x_end,
        refresh_y_end);
    int64_t swap_end_us = esp_timer_get_time();
    int64_t submit_start_us = esp_timer_get_time();
    bool submit_ok = true;
    if (atri->lcd_submit_ready)
    {
        const AtriLcdSubmit submit = {
            .pixels = display_canvas,
            .x_start = refresh_x_start * ATRI_RENDER_SCALE_DIV,
            .y_start = refresh_y_start * ATRI_RENDER_SCALE_DIV,
            .x_end = refresh_x_end * ATRI_RENDER_SCALE_DIV,
            .y_end = refresh_y_end * ATRI_RENDER_SCALE_DIV,
            .canvas_index = canvas_index,
        };
        submit_ok = xQueueSend(atri->lcd_queue, &submit, portMAX_DELAY) == pdTRUE;
    }
    else
    {
        esp_err_t draw_err = openlive2d_board_touch_amoled_1_8_draw_rgb565(
            refresh_x_start * ATRI_RENDER_SCALE_DIV,
            refresh_y_start * ATRI_RENDER_SCALE_DIV,
            refresh_x_end * ATRI_RENDER_SCALE_DIV,
            refresh_y_end * ATRI_RENDER_SCALE_DIV,
            display_canvas);
        submit_ok = draw_err == ESP_OK;
        if (!submit_ok)
        {
            ESP_LOGW(TAG, "LCD submit failed: %s", esp_err_to_name(draw_err));
        }
    }
    int64_t submit_end_us = esp_timer_get_time();
    if (!submit_ok)
    {
        if (atri->lcd_submit_ready)
        {
            xSemaphoreGive(atri->canvas_available[canvas_index]);
        }
        return false;
    }

    atri->canvas_index = (uint8_t)(1u - canvas_index);
    atri->frame_count++;
    atri->render_time_us += (uint64_t)(submit_end_us - model_start_us);
    atri->model_time_us += (uint64_t)(model_end_us - model_start_us);
    atri->draw_time_us += (uint64_t)(draw_end_us - draw_start_us);
    atri->finish_time_us += (uint64_t)(finish_end_us - finish_start_us);
    atri->swap_time_us += (uint64_t)(swap_end_us - swap_start_us);
    atri->submit_queue_time_us += (uint64_t)(submit_end_us - submit_start_us);
    if ((atri->frame_count % 30u) == 0u)
    {
        const uint64_t total_avg_us = atri->render_time_us / atri->frame_count;
        const uint64_t frame_interval_us =
            total_avg_us > (uint64_t)ATRI_RENDER_PERIOD_MS * 1000ULL
                ? total_avg_us + 12000ULL
                : (uint64_t)ATRI_RENDER_PERIOD_MS * 1000ULL + 12000ULL;
        const uint64_t lcd_avg_us =
            atri->lcd_submit_count > 0 ? atri->lcd_submit_time_us / atri->lcd_submit_count : 0ULL;
        const unsigned int cpu1_render_pct =
            (unsigned int)((total_avg_us * 100ULL + frame_interval_us / 2ULL) / frame_interval_us);
        const unsigned int cpu0_lcd_pct =
            (unsigned int)((lcd_avg_us * 100ULL + frame_interval_us / 2ULL) / frame_interval_us);
        const UBaseType_t render_stack_words =
            atri->render_task ? uxTaskGetStackHighWaterMark(atri->render_task) : 0;
        const UBaseType_t lcd_stack_words =
            atri->lcd_task ? uxTaskGetStackHighWaterMark(atri->lcd_task) : 0;
        const size_t sram_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        const size_t sram_min = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
        const size_t sram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        const size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        const size_t psram_min = heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM);
        const size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG,
            "perf frames=%u total_avg=%llu us model_avg=%llu us draw_avg=%llu us finish_avg=%llu us swap_avg=%llu us submit_queue_avg=%llu us imu_samples=%u imu_x=%.2f imu_y=%.2f view_x=%.2f head=(%.1f,%.1f) body=%.1f",
            (unsigned int)atri->frame_count,
            (unsigned long long)total_avg_us,
            (unsigned long long)(atri->model_time_us / atri->frame_count),
            (unsigned long long)(atri->draw_time_us / atri->frame_count),
            (unsigned long long)(atri->finish_time_us / atri->frame_count),
            (unsigned long long)(atri->swap_time_us / atri->frame_count),
            (unsigned long long)(atri->submit_queue_time_us / atri->frame_count),
            (unsigned int)atri->last_imu_sample_count,
            (double)atri->smoothed_imu_x,
            (double)atri->smoothed_imu_y,
            (double)atri->view_center_x,
            (double)atri->last_head_x,
            (double)atri->last_head_y,
            (double)atri->last_body_x);
        ESP_LOGI(TAG,
            "sys cpu1_render_est=%u%% cpu0_lcd_est=%u%% frame_interval_est=%llu us lcd_avg=%llu us stack_words render_cpu1=%u lcd_cpu0=%u heap_sram free=%u min=%u largest=%u heap_psram free=%u min=%u largest=%u",
            cpu1_render_pct,
            cpu0_lcd_pct,
            (unsigned long long)frame_interval_us,
            (unsigned long long)lcd_avg_us,
            (unsigned int)render_stack_words,
            (unsigned int)lcd_stack_words,
            (unsigned int)sram_free,
            (unsigned int)sram_min,
            (unsigned int)sram_largest,
            (unsigned int)psram_free,
            (unsigned int)psram_min,
            (unsigned int)psram_largest);
    }

    if (!atri->first_frame_logged)
    {
        ESP_LOGI(TAG, "initial render complete");
        atri->first_frame_logged = true;
    }
    return true;
}

static void build_scaled_background(uint16_t* dst, int dst_w, int dst_h, const uint16_t* src, int src_w, int src_h)
{
    int crop_x = 0;
    int crop_y = 0;
    int crop_w = src_w;
    int crop_h = src_h;

    if ((int64_t)src_w * dst_h > (int64_t)dst_w * src_h)
    {
        crop_w = (src_h * dst_w) / dst_h;
        crop_x = (src_w - crop_w) / 2;
    }
    else
    {
        crop_h = (src_w * dst_h) / dst_w;
        crop_y = (src_h - crop_h) / 2;
    }

    for (int y = 0; y < dst_h; ++y)
    {
        const int sy = crop_y + (y * crop_h) / dst_h;
        uint16_t* row = &dst[(size_t)y * (size_t)dst_w];
        for (int x = 0; x < dst_w; ++x)
        {
            const int sx = crop_x + (x * crop_w) / dst_w;
            row[x] = src[(size_t)sy * (size_t)src_w + (size_t)sx];
        }
    }
}

static esp_err_t atri_runtime_init(AtriRuntime* atri)
{
    memset(atri, 0, sizeof(*atri));

    const size_t moc_size = (size_t)(_binary_ATRI_moc3_end - _binary_ATRI_moc3_start);
    const size_t rgb565_size = (size_t)(_binary_texture_00_rgb565_end - _binary_texture_00_rgb565_start);
    const size_t a8_size = (size_t)(_binary_texture_00_a8_end - _binary_texture_00_a8_start);
    const size_t bg_size =
        (size_t)(_binary_room_window_240x320_rgb565_end - _binary_room_window_240x320_rgb565_start);
    ESP_LOGI(TAG, "ATRI assets: moc=%u rgb565=%u a8=%u bg=%u",
        (unsigned int)moc_size, (unsigned int)rgb565_size, (unsigned int)a8_size, (unsigned int)bg_size);
    ESP_RETURN_ON_FALSE(rgb565_size == ATRI_TEXTURE_EDGE * ATRI_TEXTURE_EDGE * sizeof(uint16_t),
        ESP_ERR_INVALID_SIZE, TAG, "unexpected rgb565 texture size");
    ESP_RETURN_ON_FALSE(a8_size == ATRI_TEXTURE_EDGE * ATRI_TEXTURE_EDGE,
        ESP_ERR_INVALID_SIZE, TAG, "unexpected alpha texture size");
    ESP_RETURN_ON_FALSE(bg_size == ATRI_BG_SOURCE_WIDTH * ATRI_BG_SOURCE_HEIGHT * sizeof(uint16_t),
        ESP_ERR_INVALID_SIZE, TAG, "unexpected background size");

    atri->moc_memory = psram_aligned_alloc(csmAlignofMoc, moc_size);
    ESP_RETURN_ON_FALSE(atri->moc_memory, ESP_ERR_NO_MEM, TAG, "MOC allocation failed");
    memcpy(atri->moc_memory, _binary_ATRI_moc3_start, moc_size);

    ESP_RETURN_ON_FALSE(csmHasMocConsistency(atri->moc_memory, (unsigned int)moc_size),
        ESP_ERR_INVALID_RESPONSE, TAG, "MOC consistency check failed");
    ESP_LOGI(TAG, "MOC consistency passed");

    atri->moc = csmReviveMocInPlace(atri->moc_memory, (unsigned int)moc_size);
    ESP_RETURN_ON_FALSE(atri->moc, ESP_ERR_INVALID_RESPONSE, TAG, "MOC revive failed");
    ESP_LOGI(TAG, "MOC revived");

    const unsigned int model_size = csmGetSizeofModel(atri->moc);
    ESP_LOGI(TAG, "model memory size=%u", model_size);
    atri->model_memory = psram_aligned_alloc(csmAlignofModel, model_size);
    ESP_RETURN_ON_FALSE(atri->model_memory, ESP_ERR_NO_MEM, TAG, "model allocation failed");
    atri->model = csmInitializeModelInPlace(atri->moc, atri->model_memory, model_size);
    ESP_RETURN_ON_FALSE(atri->model, ESP_ERR_INVALID_RESPONSE, TAG, "model init failed");
    ESP_LOGI(TAG, "model initialized");

    float* values = csmGetParameterValues(atri->model);
    const float* defaults = csmGetParameterDefaultValues(atri->model);
    memcpy(values, defaults, (size_t)csmGetParameterCount(atri->model) * sizeof(float));

    atri->render_canvas[0] = heap_caps_malloc(ATRI_RENDER_WIDTH * ATRI_RENDER_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    atri->render_canvas[1] = heap_caps_malloc(ATRI_RENDER_WIDTH * ATRI_RENDER_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    atri->display_canvas[0] = heap_caps_malloc(ATRI_LCD_WIDTH * ATRI_LCD_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    atri->display_canvas[1] = heap_caps_malloc(ATRI_LCD_WIDTH * ATRI_LCD_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    atri->scratch = heap_caps_malloc(ATRI_RENDER_WIDTH * ATRI_RENDER_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    atri->background = heap_caps_malloc(ATRI_RENDER_WIDTH * ATRI_RENDER_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_RETURN_ON_FALSE(atri->render_canvas[0] && atri->render_canvas[1] &&
                            atri->display_canvas[0] && atri->display_canvas[1] &&
                            atri->scratch && atri->background,
        ESP_ERR_NO_MEM, TAG, "canvas allocation failed");
    build_scaled_background(atri->background,
        ATRI_RENDER_WIDTH,
        ATRI_RENDER_HEIGHT,
        (const uint16_t*)_binary_room_window_240x320_rgb565_start,
        ATRI_BG_SOURCE_WIDTH,
        ATRI_BG_SOURCE_HEIGHT);
    scale_render_to_display(atri->background, atri->display_canvas[0]);
    ESP_RETURN_ON_ERROR(openlive2d_board_touch_amoled_1_8_draw_rgb565(
                            0, 0, ATRI_LCD_WIDTH, ATRI_LCD_HEIGHT, atri->display_canvas[0]),
        TAG, "initial background draw failed");
    ESP_LOGI(TAG, "canvas buffers allocated");

    ESP_RETURN_ON_ERROR(start_lcd_submit_task(atri), TAG, "LCD submit task init failed");
    ESP_LOGI(TAG, "core0 LCD submit task ready");

    ESP_LOGI(TAG, "core1 Live2D render path ready");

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
    atri->param_hand_left = find_param_index(atri->model, "Param12");
    atri->param_hand_right = find_param_index(atri->model, "Param13");
    atri->tap_action = ATRI_TAP_ACTION_NONE;
    atri->tap_rng = (uint32_t)esp_timer_get_time() ^ 0xA7125EEDu;
    atri->view_center_x = ATRI_VIEW_CENTER_X;

    return ESP_OK;
}

static esp_err_t create_atri_view(AtriRuntime* atri)
{
    return start_render_task(atri);
}

#if CONFIG_LIVE2D_WIFI_ENABLED
static void wifi_gateway_start_task(void* arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(ATRI_WIFI_GATEWAY_START_DELAY_MS));
    esp_err_t err = gateway_wifi_init();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "wifi mqtt gateway init failed: %s", esp_err_to_name(err));
    }
    else
    {
        ESP_LOGI(TAG, "core0 wifi mqtt gateway init requested");
    }
    vTaskDelete(NULL);
}
#endif

void app_main(void)
{
    const esp_reset_reason_t reset_reason = esp_reset_reason();
    ESP_LOGI(TAG, "reset reason=%s (%d)", reset_reason_name(reset_reason), (int)reset_reason);
    ESP_ERROR_CHECK(openlive2d_board_touch_amoled_1_8_init());
    ESP_ERROR_CHECK(atri_runtime_init(&s_atri));
    ESP_LOGI(TAG, "ATRI runtime ready");
    ESP_ERROR_CHECK(start_audio_task(&s_atri));
    ESP_LOGI(TAG, "core0 audio command task ready");
    if (openlive2d_board_lvgl_lock(-1))
    {
        ESP_ERROR_CHECK(create_atri_view(&s_atri));
        openlive2d_board_lvgl_unlock();
    }
    ESP_ERROR_CHECK(remote_wireless_init());
    ESP_LOGI(TAG, "core0 ble gateway ready");
#if CONFIG_LIVE2D_WIFI_ENABLED
    BaseType_t wifi_task_ok = xTaskCreate(wifi_gateway_start_task, "wifi_gateway_start", 4096, NULL, 5, NULL);
    ESP_ERROR_CHECK(wifi_task_ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_LOGI(TAG, "wifi mqtt gateway init deferred by %u ms", (unsigned int)ATRI_WIFI_GATEWAY_START_DELAY_MS);
#endif
}
