#include "gateway_wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mqtt_client.h"
#include "nvs_flash.h"
#include "remote_dispatch.h"
#include "remote_gateway.h"
#include "remote_protocol.h"
#include "remote_wireless.h"

static const char* TAG = "gateway_wifi";

#define AUDIO_QUEUE_LEN 64
#define AUDIO_PACKET_MAX_LEN 256
#define STATUS_QUEUE_LEN 8

typedef struct AudioQueueItem {
    size_t len;
    uint8_t data[AUDIO_PACKET_MAX_LEN];
} AudioQueueItem;

typedef struct StatusQueueItem {
    size_t len;
    RemoteAudioStreamInfo info;
    uint8_t data[23];
} StatusQueueItem;

static esp_mqtt_client_handle_t s_mqtt;
static bool s_started;
static bool s_wifi_connected;
static bool s_mqtt_connected;
static QueueHandle_t s_audio_queue;
static QueueHandle_t s_status_queue;
static char s_topic_cmd[96];
static char s_topic_audio_in[96];
static char s_topic_audio_status[96];
static char s_topic_state[96];

static void publish_state(const char* state)
{
    if (!s_mqtt || !s_mqtt_connected)
    {
        return;
    }
    char payload[160];
    int len = snprintf(payload, sizeof(payload),
        "{\"state\":\"%s\",\"device\":\"%s\",\"owner\":\"%s\"}",
        state,
        CONFIG_LIVE2D_MQTT_DEVICE_ID,
        remote_gateway_source_name(remote_gateway_audio_owner()));
    if (len > 0)
    {
        esp_mqtt_client_publish(s_mqtt, s_topic_state, payload, len, 0, 1);
    }
}

static void gateway_status_callback(RemoteGatewaySource owner, const RemoteAudioStreamInfo* info, void* user_ctx)
{
    (void)user_ctx;
    if (!s_status_queue || !info)
    {
        return;
    }
    if (owner == REMOTE_GATEWAY_SOURCE_BLE && info->active)
    {
        return;
    }
    StatusQueueItem item = {
        .info = *info,
    };
    item.len = remote_gateway_encode_status_packet(info, item.data, sizeof(item.data));
    if (item.len == 0)
    {
        return;
    }
    if (xQueueSend(s_status_queue, &item, 0) != pdPASS)
    {
        StatusQueueItem dropped = {0};
        (void)xQueueReceive(s_status_queue, &dropped, 0);
        (void)xQueueSend(s_status_queue, &item, 0);
    }
}

static bool topic_matches(const esp_mqtt_event_handle_t event, const char* topic)
{
    size_t expected_len = strlen(topic);
    return event->topic_len == expected_len && memcmp(event->topic, topic, expected_len) == 0;
}

static void handle_cmd_message(const esp_mqtt_event_handle_t event)
{
    char buffer[128];
    size_t len = event->data_len < sizeof(buffer) - 1 ? event->data_len : sizeof(buffer) - 1;
    memcpy(buffer, event->data, len);
    buffer[len] = '\0';

    RemoteCmd cmd = {0};
    if (!remote_protocol_parse_text(buffer, len, &cmd))
    {
        ESP_LOGW(TAG, "invalid mqtt cmd len=%u", (unsigned int)event->data_len);
        return;
    }
    ESP_LOGI(TAG, "mqtt cmd type=%s arg0=\"%s\"", remote_protocol_cmd_type_name(cmd.type), cmd.arg0);
    esp_err_t err = remote_dispatch_command(&cmd, 0);
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "mqtt cmd dispatch failed err=%s", esp_err_to_name(err));
    }
}

static void handle_audio_message(const esp_mqtt_event_handle_t event)
{
    if (event->current_data_offset != 0 || event->data_len != event->total_data_len)
    {
        ESP_LOGW(TAG, "fragmented mqtt audio payload not supported offset=%d len=%d total=%d",
            event->current_data_offset,
            event->data_len,
            event->total_data_len);
        return;
    }
    if (!s_audio_queue || event->data_len <= 0 || event->data_len > AUDIO_PACKET_MAX_LEN)
    {
        ESP_LOGW(TAG, "invalid mqtt audio payload len=%d max=%u", event->data_len, (unsigned int)AUDIO_PACKET_MAX_LEN);
        remote_gateway_source_disconnected(REMOTE_GATEWAY_SOURCE_MQTT);
        return;
    }
    AudioQueueItem item = {
        .len = (size_t)event->data_len,
    };
    memcpy(item.data, event->data, item.len);
    if (item.data[0] == 0x01)
    {
        xQueueReset(s_audio_queue);
    }
    if (xQueueSend(s_audio_queue, &item, 0) != pdPASS)
    {
        ESP_LOGW(TAG, "mqtt audio queue full len=%d", event->data_len);
        xQueueReset(s_audio_queue);
        remote_gateway_source_disconnected(REMOTE_GATEWAY_SOURCE_MQTT);
    }
}

static void audio_writer_task(void* arg)
{
    (void)arg;
    AudioQueueItem item = {0};
    while (true)
    {
        if (xQueueReceive(s_audio_queue, &item, portMAX_DELAY) != pdPASS)
        {
            continue;
        }
        esp_err_t err = remote_gateway_audio_packet(REMOTE_GATEWAY_SOURCE_MQTT, item.data, item.len);
        if (err != ESP_OK)
        {
            ESP_LOGW(TAG, "mqtt audio packet failed err=%s len=%u", esp_err_to_name(err), (unsigned int)item.len);
        }
    }
}

static void status_publish_task(void* arg)
{
    (void)arg;
    StatusQueueItem item = {0};
    uint32_t publish_count = 0;
    while (true)
    {
        if (xQueueReceive(s_status_queue, &item, portMAX_DELAY) != pdPASS)
        {
            continue;
        }
        if (!s_mqtt || !s_mqtt_connected)
        {
            continue;
        }
        int msg_id = esp_mqtt_client_publish(s_mqtt, s_topic_audio_status, (const char*)item.data, (int)item.len, 0, 0);
        publish_count++;
        if ((publish_count % 16) == 0 || (!item.info.active && item.info.buffered_bytes == 0))
        {
            ESP_LOGI(TAG, "mqtt status publish msg_id=%d free=%u fill=%u received=%u read=%u high=%u",
                msg_id,
                (unsigned int)item.info.free_bytes,
                (unsigned int)item.info.buffered_bytes,
                (unsigned int)item.info.total_received_bytes,
                (unsigned int)item.info.total_read_bytes,
                (unsigned int)item.info.high_water_bytes);
        }
    }
}

static void mqtt_event_handler(void* handler_args, esp_event_base_t base, int32_t event_id, void* event_data)
{
    (void)handler_args;
    (void)base;
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id)
    {
    case MQTT_EVENT_CONNECTED:
        s_mqtt_connected = true;
        ESP_LOGI(TAG, "mqtt connected broker=%s", CONFIG_LIVE2D_MQTT_BROKER_URI);
        esp_mqtt_client_subscribe(s_mqtt, s_topic_cmd, 0);
        esp_mqtt_client_subscribe(s_mqtt, s_topic_audio_in, 0);
        publish_state("online");
        ESP_LOGI(TAG, "mqtt subscribed topic=%s", s_topic_cmd);
        ESP_LOGI(TAG, "mqtt subscribed topic=%s", s_topic_audio_in);
        break;
    case MQTT_EVENT_DISCONNECTED:
        s_mqtt_connected = false;
        ESP_LOGW(TAG, "mqtt disconnected");
        if (s_audio_queue)
        {
            xQueueReset(s_audio_queue);
        }
        remote_gateway_source_disconnected(REMOTE_GATEWAY_SOURCE_MQTT);
        break;
    case MQTT_EVENT_DATA:
        if (topic_matches(event, s_topic_cmd))
        {
            handle_cmd_message(event);
        }
        else if (topic_matches(event, s_topic_audio_in))
        {
            handle_audio_message(event);
        }
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGW(TAG, "mqtt error");
        break;
    default:
        break;
    }
}

static void start_mqtt(void)
{
    if (s_mqtt)
    {
        return;
    }
    snprintf(s_topic_cmd, sizeof(s_topic_cmd), "live2d/%s/cmd", CONFIG_LIVE2D_MQTT_DEVICE_ID);
    snprintf(s_topic_audio_in, sizeof(s_topic_audio_in), "live2d/%s/audio/in", CONFIG_LIVE2D_MQTT_DEVICE_ID);
    snprintf(s_topic_audio_status, sizeof(s_topic_audio_status), "live2d/%s/audio/status", CONFIG_LIVE2D_MQTT_DEVICE_ID);
    snprintf(s_topic_state, sizeof(s_topic_state), "live2d/%s/state", CONFIG_LIVE2D_MQTT_DEVICE_ID);

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_LIVE2D_MQTT_BROKER_URI,
    };
    s_mqtt = esp_mqtt_client_init(&mqtt_cfg);
    if (!s_mqtt)
    {
        ESP_LOGE(TAG, "mqtt init failed");
        return;
    }
    esp_mqtt_client_register_event(s_mqtt, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_err_t err = esp_mqtt_client_start(s_mqtt);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "mqtt start failed err=%s", esp_err_to_name(err));
        esp_mqtt_client_destroy(s_mqtt);
        s_mqtt = NULL;
    }
}

static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    (void)arg;
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        s_wifi_connected = false;
        s_mqtt_connected = false;
        remote_gateway_source_disconnected(REMOTE_GATEWAY_SOURCE_MQTT);
        if (remote_wireless_is_connected())
        {
            ESP_LOGI(TAG, "wifi disconnected; reconnect paused because BLE is connected");
            return;
        }
        ESP_LOGW(TAG, "wifi disconnected; reconnecting");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*)event_data;
        s_wifi_connected = true;
        ESP_LOGI(TAG, "wifi connected ssid=%s ip=" IPSTR, CONFIG_LIVE2D_WIFI_SSID, IP2STR(&event->ip_info.ip));
        start_mqtt();
    }
}

esp_err_t gateway_wifi_init(void)
{
#if CONFIG_LIVE2D_WIFI_ENABLED
    if (s_started)
    {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(remote_gateway_init(), TAG, "gateway init failed");

    s_audio_queue = xQueueCreate(AUDIO_QUEUE_LEN, sizeof(AudioQueueItem));
    ESP_RETURN_ON_FALSE(s_audio_queue, ESP_ERR_NO_MEM, TAG, "audio queue alloc failed");
    s_status_queue = xQueueCreate(STATUS_QUEUE_LEN, sizeof(StatusQueueItem));
    ESP_RETURN_ON_FALSE(s_status_queue, ESP_ERR_NO_MEM, TAG, "status queue alloc failed");
    ESP_RETURN_ON_FALSE(xTaskCreate(audio_writer_task, "mqtt_audio_writer", 4096, NULL, 12, NULL) == pdPASS,
        ESP_ERR_NO_MEM,
        TAG,
        "audio writer task failed");
    ESP_RETURN_ON_FALSE(xTaskCreate(status_publish_task, "mqtt_status_pub", 4096, NULL, 8, NULL) == pdPASS,
        ESP_ERR_NO_MEM,
        TAG,
        "status publish task failed");
    ESP_RETURN_ON_ERROR(remote_gateway_register_status_callback(gateway_status_callback, NULL), TAG, "gateway status callback failed");

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "nvs erase failed");
        err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "nvs init failed");

    err = esp_netif_init();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
    {
        ESP_RETURN_ON_ERROR(err, TAG, "netif init failed");
    }
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
    {
        ESP_RETURN_ON_ERROR(err, TAG, "event loop init failed");
    }
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "wifi init failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL), TAG, "wifi handler failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL), TAG, "ip handler failed");

    wifi_config_t wifi_config = {0};
    strlcpy((char*)wifi_config.sta.ssid, CONFIG_LIVE2D_WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strlcpy((char*)wifi_config.sta.password, CONFIG_LIVE2D_WIFI_PASSWORD, sizeof(wifi_config.sta.password));
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "wifi set mode failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi_config), TAG, "wifi set config failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "wifi disable power save failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "wifi start failed");
    ESP_LOGI(TAG, "wifi mqtt gateway starting ssid=%s broker=%s device=%s",
        CONFIG_LIVE2D_WIFI_SSID,
        CONFIG_LIVE2D_MQTT_BROKER_URI,
        CONFIG_LIVE2D_MQTT_DEVICE_ID);
    s_started = true;
    return ESP_OK;
#else
    ESP_LOGI(TAG, "wifi mqtt gateway disabled");
    return ESP_OK;
#endif
}
