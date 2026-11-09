#ifndef REMOTE_DISPATCH_H
#define REMOTE_DISPATCH_H

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "remote_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t remote_dispatch_init(void);
esp_err_t remote_dispatch_command(const RemoteCmd* cmd, TickType_t ticks_to_wait);
bool remote_dispatch_receive(RemoteCmd* out, TickType_t ticks_to_wait);

typedef struct RemoteAudioStreamInfo {
    uint32_t sample_rate_hz;
    uint8_t channels;
    bool finished;
    bool active;
    size_t capacity_bytes;
    size_t buffered_bytes;
    size_t free_bytes;
    size_t total_received_bytes;
    size_t total_read_bytes;
    size_t high_water_bytes;
} RemoteAudioStreamInfo;

typedef void (*RemoteAudioStatusCallback)(const RemoteAudioStreamInfo* info, void* user_ctx);

esp_err_t remote_dispatch_audio_stream_start(uint32_t sample_rate_hz, uint8_t channels);
esp_err_t remote_dispatch_audio_stream_write(const uint8_t* data, size_t len);
void remote_dispatch_audio_stream_finish(void);
void remote_dispatch_audio_stream_cancel(void);
size_t remote_dispatch_audio_stream_read(uint8_t* out, size_t max_len);
RemoteAudioStreamInfo remote_dispatch_audio_stream_info(void);
void remote_dispatch_audio_set_status_callback(RemoteAudioStatusCallback callback, void* user_ctx);

#ifdef __cplusplus
}
#endif

#endif
