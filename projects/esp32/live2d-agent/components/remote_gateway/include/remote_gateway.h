#ifndef REMOTE_GATEWAY_H
#define REMOTE_GATEWAY_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "remote_dispatch.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RemoteGatewaySource {
    REMOTE_GATEWAY_SOURCE_NONE = 0,
    REMOTE_GATEWAY_SOURCE_BLE,
    REMOTE_GATEWAY_SOURCE_MQTT,
} RemoteGatewaySource;

typedef void (*RemoteGatewayStatusCallback)(
    RemoteGatewaySource owner,
    const RemoteAudioStreamInfo* info,
    void* user_ctx);

esp_err_t remote_gateway_init(void);
esp_err_t remote_gateway_register_status_callback(RemoteGatewayStatusCallback callback, void* user_ctx);
esp_err_t remote_gateway_audio_packet(RemoteGatewaySource source, const uint8_t* data, size_t len);
void remote_gateway_source_disconnected(RemoteGatewaySource source);
RemoteGatewaySource remote_gateway_audio_owner(void);
const char* remote_gateway_source_name(RemoteGatewaySource source);
size_t remote_gateway_encode_status_packet(const RemoteAudioStreamInfo* info, uint8_t* out, size_t max_len);

#ifdef __cplusplus
}
#endif

#endif
