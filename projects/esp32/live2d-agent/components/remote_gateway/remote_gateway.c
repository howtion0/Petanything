#include "remote_gateway.h"

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/semphr.h"

#define AUDIO_PACKET_START 0x01
#define AUDIO_PACKET_DATA 0x02
#define AUDIO_PACKET_END 0x03
#define AUDIO_PACKET_CANCEL 0x04
#define AUDIO_FORMAT_S16LE_MONO 1
#define AUDIO_RX_LOG_EVERY_PACKETS 256
#define AUDIO_STATUS_PACKET_CREDIT 0x10
#define STATUS_CALLBACK_MAX 4

typedef struct StatusSink {
    RemoteGatewayStatusCallback callback;
    void* user_ctx;
} StatusSink;

static const char* TAG = "remote_gateway";

static SemaphoreHandle_t s_lock;
static bool s_initialized;
static RemoteGatewaySource s_owner;
static bool s_audio_rx_active;
static uint16_t s_audio_expected_seq;
static uint32_t s_audio_bytes;
static uint32_t s_audio_packets;
static StatusSink s_status_sinks[STATUS_CALLBACK_MAX];

static uint16_t le16(const uint8_t* data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static uint32_t le32(const uint8_t* data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static void write_le32(uint8_t* data, uint32_t value)
{
    data[0] = (uint8_t)(value & 0xff);
    data[1] = (uint8_t)((value >> 8) & 0xff);
    data[2] = (uint8_t)((value >> 16) & 0xff);
    data[3] = (uint8_t)((value >> 24) & 0xff);
}

static void lock_gateway(void)
{
    if (s_lock)
    {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
}

static void unlock_gateway(void)
{
    if (s_lock)
    {
        xSemaphoreGive(s_lock);
    }
}

static void audio_rx_reset_locked(bool release_owner)
{
    s_audio_rx_active = false;
    s_audio_expected_seq = 0;
    s_audio_bytes = 0;
    s_audio_packets = 0;
    if (release_owner)
    {
        s_owner = REMOTE_GATEWAY_SOURCE_NONE;
    }
}

static bool claim_owner_locked(RemoteGatewaySource source)
{
    if (s_owner == REMOTE_GATEWAY_SOURCE_NONE)
    {
        s_owner = source;
        return true;
    }
    return s_owner == source;
}

static void notify_sinks(RemoteGatewaySource owner, const RemoteAudioStreamInfo* info)
{
    StatusSink sinks[STATUS_CALLBACK_MAX] = {0};
    lock_gateway();
    for (size_t i = 0; i < STATUS_CALLBACK_MAX; i++)
    {
        sinks[i] = s_status_sinks[i];
    }
    unlock_gateway();

    for (size_t i = 0; i < STATUS_CALLBACK_MAX; i++)
    {
        if (sinks[i].callback)
        {
            sinks[i].callback(owner, info, sinks[i].user_ctx);
        }
    }
}

static void dispatch_status_callback(const RemoteAudioStreamInfo* info, void* user_ctx)
{
    (void)user_ctx;
    RemoteGatewaySource owner = REMOTE_GATEWAY_SOURCE_NONE;
    lock_gateway();
    owner = s_owner;
    if (info && !info->active && s_owner != REMOTE_GATEWAY_SOURCE_NONE)
    {
        ESP_LOGI(TAG, "audio owner release source=%s reason=drained", remote_gateway_source_name(s_owner));
        audio_rx_reset_locked(true);
        owner = REMOTE_GATEWAY_SOURCE_NONE;
    }
    unlock_gateway();
    notify_sinks(owner, info);
}

esp_err_t remote_gateway_init(void)
{
    if (s_initialized)
    {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(remote_dispatch_init(), TAG, "dispatch init failed");
    if (!s_lock)
    {
        s_lock = xSemaphoreCreateMutex();
        ESP_RETURN_ON_FALSE(s_lock, ESP_ERR_NO_MEM, TAG, "gateway mutex alloc failed");
    }
    remote_dispatch_audio_set_status_callback(dispatch_status_callback, NULL);
    s_initialized = true;
    return ESP_OK;
}

esp_err_t remote_gateway_register_status_callback(RemoteGatewayStatusCallback callback, void* user_ctx)
{
    ESP_RETURN_ON_ERROR(remote_gateway_init(), TAG, "gateway init failed");
    ESP_RETURN_ON_FALSE(callback, ESP_ERR_INVALID_ARG, TAG, "status callback is null");

    lock_gateway();
    for (size_t i = 0; i < STATUS_CALLBACK_MAX; i++)
    {
        if (s_status_sinks[i].callback == callback && s_status_sinks[i].user_ctx == user_ctx)
        {
            unlock_gateway();
            return ESP_OK;
        }
    }
    for (size_t i = 0; i < STATUS_CALLBACK_MAX; i++)
    {
        if (!s_status_sinks[i].callback)
        {
            s_status_sinks[i].callback = callback;
            s_status_sinks[i].user_ctx = user_ctx;
            unlock_gateway();
            return ESP_OK;
        }
    }
    unlock_gateway();
    return ESP_ERR_NO_MEM;
}

esp_err_t remote_gateway_audio_packet(RemoteGatewaySource source, const uint8_t* packet, size_t len)
{
    ESP_RETURN_ON_ERROR(remote_gateway_init(), TAG, "gateway init failed");
    ESP_RETURN_ON_FALSE(source != REMOTE_GATEWAY_SOURCE_NONE, ESP_ERR_INVALID_ARG, TAG, "invalid source");
    ESP_RETURN_ON_FALSE(packet && len > 0, ESP_ERR_INVALID_ARG, TAG, "empty audio packet");

    switch (packet[0])
    {
    case AUDIO_PACKET_START: {
        ESP_RETURN_ON_FALSE(len == 9, ESP_ERR_INVALID_SIZE, TAG, "invalid START len=%u", (unsigned int)len);
        const uint32_t total_len = le32(packet + 1);
        const uint16_t sample_rate = le16(packet + 5);
        const uint8_t channels = packet[7];
        const uint8_t format = packet[8];
        if (sample_rate != 16000 || channels != 1 || format != AUDIO_FORMAT_S16LE_MONO)
        {
            ESP_LOGW(TAG, "unsupported audio format source=%s rate=%u channels=%u format=%u",
                remote_gateway_source_name(source),
                (unsigned int)sample_rate,
                (unsigned int)channels,
                (unsigned int)format);
            return ESP_ERR_NOT_SUPPORTED;
        }

        lock_gateway();
        bool owner_ok = s_owner == REMOTE_GATEWAY_SOURCE_NONE || s_owner == source;
        unlock_gateway();
        if (!owner_ok)
        {
            ESP_LOGW(TAG, "audio START rejected source=%s owner=%s",
                remote_gateway_source_name(source),
                remote_gateway_source_name(remote_gateway_audio_owner()));
            return ESP_ERR_INVALID_STATE;
        }

        remote_dispatch_audio_stream_cancel();
        lock_gateway();
        claim_owner_locked(source);
        audio_rx_reset_locked(false);
        s_audio_rx_active = true;
        unlock_gateway();
        esp_err_t err = remote_dispatch_audio_stream_start(sample_rate, channels);
        if (err != ESP_OK)
        {
            remote_gateway_source_disconnected(source);
            return err;
        }
        ESP_LOGI(TAG, "audio stream start source=%s total_hint=%u", remote_gateway_source_name(source), (unsigned int)total_len);
        return ESP_OK;
    }
    case AUDIO_PACKET_DATA: {
        if (len < 3)
        {
            return ESP_ERR_INVALID_SIZE;
        }
        lock_gateway();
        const bool active = s_audio_rx_active && s_owner == source;
        const uint16_t expected_seq = s_audio_expected_seq;
        unlock_gateway();
        if (!active)
        {
            return ESP_ERR_INVALID_STATE;
        }

        const uint16_t seq = le16(packet + 1);
        if (seq != expected_seq)
        {
            ESP_LOGW(TAG, "audio seq mismatch source=%s got=%u expected=%u",
                remote_gateway_source_name(source),
                (unsigned int)seq,
                (unsigned int)expected_seq);
            remote_gateway_source_disconnected(source);
            return ESP_ERR_INVALID_STATE;
        }

        const size_t payload_len = len - 3;
        esp_err_t err = remote_dispatch_audio_stream_write(packet + 3, payload_len);
        if (err != ESP_OK)
        {
            RemoteAudioStreamInfo info = remote_dispatch_audio_stream_info();
            ESP_LOGW(TAG,
                "audio write failed source=%s err=%s seq=%u payload=%u fill=%u free=%u received=%u read=%u high=%u",
                remote_gateway_source_name(source),
                esp_err_to_name(err),
                (unsigned int)seq,
                (unsigned int)payload_len,
                (unsigned int)info.buffered_bytes,
                (unsigned int)info.free_bytes,
                (unsigned int)info.total_received_bytes,
                (unsigned int)info.total_read_bytes,
                (unsigned int)info.high_water_bytes);
            remote_gateway_source_disconnected(source);
            return err;
        }

        lock_gateway();
        s_audio_expected_seq++;
        s_audio_bytes += payload_len;
        s_audio_packets++;
        const uint32_t packets = s_audio_packets;
        const uint32_t bytes = s_audio_bytes;
        unlock_gateway();
        if ((packets % AUDIO_RX_LOG_EVERY_PACKETS) == 0)
        {
            RemoteAudioStreamInfo info = remote_dispatch_audio_stream_info();
            ESP_LOGI(TAG,
                "audio rx progress source=%s bytes=%u packets=%u fill=%u free=%u received=%u read=%u high=%u",
                remote_gateway_source_name(source),
                (unsigned int)bytes,
                (unsigned int)packets,
                (unsigned int)info.buffered_bytes,
                (unsigned int)info.free_bytes,
                (unsigned int)info.total_received_bytes,
                (unsigned int)info.total_read_bytes,
                (unsigned int)info.high_water_bytes);
        }
        return ESP_OK;
    }
    case AUDIO_PACKET_END: {
        lock_gateway();
        const bool active = s_audio_rx_active && s_owner == source;
        const uint32_t packets = s_audio_packets;
        unlock_gateway();
        if (!active)
        {
            return ESP_ERR_INVALID_STATE;
        }
        RemoteAudioStreamInfo info = remote_dispatch_audio_stream_info();
        remote_dispatch_audio_stream_finish();
        ESP_LOGI(TAG, "audio stream end source=%s bytes=%u buffered=%u packets=%u",
            remote_gateway_source_name(source),
            (unsigned int)info.total_received_bytes,
            (unsigned int)info.buffered_bytes,
            (unsigned int)packets);
        lock_gateway();
        s_audio_rx_active = false;
        unlock_gateway();
        return ESP_OK;
    }
    case AUDIO_PACKET_CANCEL:
        remote_gateway_source_disconnected(source);
        ESP_LOGI(TAG, "audio stream cancel source=%s", remote_gateway_source_name(source));
        return ESP_OK;
    default:
        return ESP_ERR_NOT_SUPPORTED;
    }
}

void remote_gateway_source_disconnected(RemoteGatewaySource source)
{
    bool should_cancel = false;
    lock_gateway();
    if (source != REMOTE_GATEWAY_SOURCE_NONE && s_owner == source)
    {
        ESP_LOGI(TAG, "audio owner release source=%s reason=disconnect_or_cancel", remote_gateway_source_name(source));
        audio_rx_reset_locked(true);
        should_cancel = true;
    }
    unlock_gateway();
    if (should_cancel)
    {
        remote_dispatch_audio_stream_cancel();
    }
}

RemoteGatewaySource remote_gateway_audio_owner(void)
{
    RemoteGatewaySource owner;
    lock_gateway();
    owner = s_owner;
    unlock_gateway();
    return owner;
}

const char* remote_gateway_source_name(RemoteGatewaySource source)
{
    switch (source)
    {
    case REMOTE_GATEWAY_SOURCE_BLE:
        return "ble";
    case REMOTE_GATEWAY_SOURCE_MQTT:
        return "mqtt";
    case REMOTE_GATEWAY_SOURCE_NONE:
    default:
        return "none";
    }
}

size_t remote_gateway_encode_status_packet(const RemoteAudioStreamInfo* info, uint8_t* out, size_t max_len)
{
    if (!info || !out || max_len < 23)
    {
        return 0;
    }
    out[0] = AUDIO_STATUS_PACKET_CREDIT;
    write_le32(out + 1, (uint32_t)info->free_bytes);
    write_le32(out + 5, (uint32_t)info->buffered_bytes);
    write_le32(out + 9, (uint32_t)info->total_received_bytes);
    write_le32(out + 13, (uint32_t)info->total_read_bytes);
    write_le32(out + 17, (uint32_t)info->high_water_bytes);
    out[21] = info->active ? 1 : 0;
    out[22] = info->finished ? 1 : 0;
    return 23;
}
