#include "remote_dispatch.h"

#include <string.h>

#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/semphr.h"

#define REMOTE_COMMAND_QUEUE_LENGTH 8
#define REMOTE_AUDIO_RING_CAPACITY (128u * 1024u)
#define REMOTE_AUDIO_STATUS_READ_STEP_BYTES (4u * 1024u)

static const char* TAG = "remote_dispatch";

static QueueHandle_t s_command_queue;
static SemaphoreHandle_t s_audio_lock;
static uint8_t* s_audio_ring;
static size_t s_audio_capacity;
static size_t s_audio_read;
static size_t s_audio_write;
static size_t s_audio_fill;
static size_t s_audio_total_received;
static size_t s_audio_total_read;
static size_t s_audio_high_water;
static size_t s_audio_last_status_read;
static uint32_t s_audio_sample_rate_hz;
static uint8_t s_audio_channels;
static bool s_audio_active;
static bool s_audio_finished;
static RemoteAudioStatusCallback s_audio_status_callback;
static void* s_audio_status_callback_ctx;

static RemoteAudioStreamInfo audio_info_locked(void)
{
    RemoteAudioStreamInfo info = {0};
    info.sample_rate_hz = s_audio_sample_rate_hz;
    info.channels = s_audio_channels;
    info.finished = s_audio_finished;
    info.active = s_audio_active;
    info.capacity_bytes = s_audio_capacity;
    info.buffered_bytes = s_audio_fill;
    info.free_bytes = s_audio_capacity > s_audio_fill ? s_audio_capacity - s_audio_fill : 0;
    info.total_received_bytes = s_audio_total_received;
    info.total_read_bytes = s_audio_total_read;
    info.high_water_bytes = s_audio_high_water;
    return info;
}

static void audio_status_notify(const RemoteAudioStreamInfo* info)
{
    if (s_audio_status_callback && info)
    {
        s_audio_status_callback(info, s_audio_status_callback_ctx);
    }
}

static void audio_lock(void)
{
    if (s_audio_lock)
    {
        xSemaphoreTake(s_audio_lock, portMAX_DELAY);
    }
}

static void audio_unlock(void)
{
    if (s_audio_lock)
    {
        xSemaphoreGive(s_audio_lock);
    }
}

esp_err_t remote_dispatch_init(void)
{
    if (!s_command_queue)
    {
        s_command_queue = xQueueCreate(REMOTE_COMMAND_QUEUE_LENGTH, sizeof(RemoteCmd));
        ESP_RETURN_ON_FALSE(s_command_queue, ESP_ERR_NO_MEM, TAG, "command queue alloc failed");
    }
    if (!s_audio_lock)
    {
        s_audio_lock = xSemaphoreCreateMutex();
        ESP_RETURN_ON_FALSE(s_audio_lock, ESP_ERR_NO_MEM, TAG, "audio mutex alloc failed");
    }
    if (!s_audio_ring)
    {
        s_audio_ring = heap_caps_malloc(REMOTE_AUDIO_RING_CAPACITY, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!s_audio_ring)
        {
            s_audio_ring = heap_caps_malloc(REMOTE_AUDIO_RING_CAPACITY, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        }
        ESP_RETURN_ON_FALSE(s_audio_ring, ESP_ERR_NO_MEM, TAG, "audio ring alloc failed");
        s_audio_capacity = REMOTE_AUDIO_RING_CAPACITY;
        ESP_LOGI(TAG, "audio ring ready capacity=%u heap_sram=%u heap_psram=%u",
            (unsigned int)s_audio_capacity,
            (unsigned int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
            (unsigned int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    }
    return ESP_OK;
}

esp_err_t remote_dispatch_command(const RemoteCmd* cmd, TickType_t ticks_to_wait)
{
    ESP_RETURN_ON_FALSE(s_command_queue, ESP_ERR_INVALID_STATE, TAG, "dispatch not initialized");
    ESP_RETURN_ON_FALSE(cmd, ESP_ERR_INVALID_ARG, TAG, "cmd is null");
    return xQueueSend(s_command_queue, cmd, ticks_to_wait) == pdPASS ? ESP_OK : ESP_ERR_TIMEOUT;
}

bool remote_dispatch_receive(RemoteCmd* out, TickType_t ticks_to_wait)
{
    if (!s_command_queue || !out)
    {
        return false;
    }
    return xQueueReceive(s_command_queue, out, ticks_to_wait) == pdPASS;
}

esp_err_t remote_dispatch_audio_stream_start(uint32_t sample_rate_hz, uint8_t channels)
{
    ESP_RETURN_ON_ERROR(remote_dispatch_init(), TAG, "dispatch init failed");
    ESP_RETURN_ON_FALSE(sample_rate_hz > 0 && channels > 0, ESP_ERR_INVALID_ARG, TAG, "invalid audio stream format");

    audio_lock();
    s_audio_read = 0;
    s_audio_write = 0;
    s_audio_fill = 0;
    s_audio_total_received = 0;
    s_audio_total_read = 0;
    s_audio_high_water = 0;
    s_audio_last_status_read = 0;
    s_audio_sample_rate_hz = sample_rate_hz;
    s_audio_channels = channels;
    s_audio_active = true;
    s_audio_finished = false;
    RemoteAudioStreamInfo info = audio_info_locked();
    audio_unlock();
    audio_status_notify(&info);
    ESP_LOGI(TAG, "audio stream start rate=%u channels=%u", (unsigned int)sample_rate_hz, (unsigned int)channels);
    return ESP_OK;
}

esp_err_t remote_dispatch_audio_stream_write(const uint8_t* data, size_t len)
{
    ESP_RETURN_ON_FALSE(data || len == 0, ESP_ERR_INVALID_ARG, TAG, "audio data is null");
    if (len == 0)
    {
        return ESP_OK;
    }

    audio_lock();
    if (!s_audio_active || s_audio_finished)
    {
        audio_unlock();
        return ESP_ERR_INVALID_STATE;
    }
    const size_t free_space = s_audio_capacity - s_audio_fill;
    if (len > free_space)
    {
        audio_unlock();
        ESP_LOGW(TAG, "audio ring full incoming=%u free=%u fill=%u capacity=%u received=%u read=%u",
            (unsigned int)len,
            (unsigned int)free_space,
            (unsigned int)s_audio_fill,
            (unsigned int)s_audio_capacity,
            (unsigned int)s_audio_total_received,
            (unsigned int)s_audio_total_read);
        return ESP_ERR_NO_MEM;
    }

    size_t first = s_audio_capacity - s_audio_write;
    if (first > len)
    {
        first = len;
    }
    memcpy(s_audio_ring + s_audio_write, data, first);
    if (len > first)
    {
        memcpy(s_audio_ring, data + first, len - first);
    }
    s_audio_write = (s_audio_write + len) % s_audio_capacity;
    s_audio_fill += len;
    s_audio_total_received += len;
    if (s_audio_fill > s_audio_high_water)
    {
        s_audio_high_water = s_audio_fill;
    }
    audio_unlock();
    return ESP_OK;
}

void remote_dispatch_audio_stream_finish(void)
{
    RemoteAudioStreamInfo info = {0};
    audio_lock();
    if (s_audio_active)
    {
        s_audio_finished = true;
    }
    info = audio_info_locked();
    audio_unlock();
    audio_status_notify(&info);
}

void remote_dispatch_audio_stream_cancel(void)
{
    RemoteAudioStreamInfo info = {0};
    audio_lock();
    s_audio_read = 0;
    s_audio_write = 0;
    s_audio_fill = 0;
    s_audio_total_received = 0;
    s_audio_total_read = 0;
    s_audio_high_water = 0;
    s_audio_last_status_read = 0;
    s_audio_active = false;
    s_audio_finished = false;
    info = audio_info_locked();
    audio_unlock();
    audio_status_notify(&info);
}

size_t remote_dispatch_audio_stream_read(uint8_t* out, size_t max_len)
{
    if (!out || max_len == 0)
    {
        return 0;
    }

    RemoteAudioStreamInfo notify_info = {0};
    bool should_notify = false;
    audio_lock();
    size_t read_len = s_audio_fill < max_len ? s_audio_fill : max_len;
    if (read_len > 0)
    {
        size_t first = s_audio_capacity - s_audio_read;
        if (first > read_len)
        {
            first = read_len;
        }
        memcpy(out, s_audio_ring + s_audio_read, first);
        if (read_len > first)
        {
            memcpy(out + first, s_audio_ring, read_len - first);
        }
        s_audio_read = (s_audio_read + read_len) % s_audio_capacity;
        s_audio_fill -= read_len;
        s_audio_total_read += read_len;
        if (s_audio_total_read - s_audio_last_status_read >= REMOTE_AUDIO_STATUS_READ_STEP_BYTES)
        {
            s_audio_last_status_read = s_audio_total_read;
            notify_info = audio_info_locked();
            should_notify = true;
        }
    }
    if (s_audio_active && s_audio_finished && s_audio_fill == 0)
    {
        s_audio_active = false;
        notify_info = audio_info_locked();
        should_notify = true;
    }
    audio_unlock();
    if (should_notify)
    {
        audio_status_notify(&notify_info);
    }
    return read_len;
}

RemoteAudioStreamInfo remote_dispatch_audio_stream_info(void)
{
    RemoteAudioStreamInfo info = {0};
    audio_lock();
    info = audio_info_locked();
    audio_unlock();
    return info;
}

void remote_dispatch_audio_set_status_callback(RemoteAudioStatusCallback callback, void* user_ctx)
{
    audio_lock();
    s_audio_status_callback = callback;
    s_audio_status_callback_ctx = user_ctx;
    audio_unlock();
}
