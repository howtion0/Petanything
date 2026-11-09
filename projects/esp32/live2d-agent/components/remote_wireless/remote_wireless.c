#include "remote_wireless.h"

#include <string.h>

#include "esp_bt.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "remote_dispatch.h"
#include "remote_gateway.h"
#include "remote_protocol.h"
#include "host/ble_hs.h"
#include "host/ble_uuid.h"
#include "host/ble_gatt.h"
#include "host/ble_gap.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#define DEVICE_NAME "Live2D-ATRI"
#define BLE_CONN_HANDLE_NONE 0xffff

static const char* TAG = "remote_wireless";

static uint8_t s_own_addr_type;
static bool s_started;
static uint16_t s_conn_handle = BLE_CONN_HANDLE_NONE;
static uint16_t s_status_val_handle;
static bool s_status_notify_enabled;

static int command_access_cb(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg);
static int audio_access_cb(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg);
static int status_access_cb(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg);
static void start_advertising(void);

static const ble_uuid128_t s_service_uuid =
    BLE_UUID128_INIT(0x9e, 0x36, 0x8f, 0x2f, 0x8a, 0x5a, 0x4c, 0x45, 0x97, 0x2f, 0x6a, 0xe3, 0x21, 0x4c, 0x10, 0x01);
static const ble_uuid128_t s_command_uuid =
    BLE_UUID128_INIT(0x9e, 0x36, 0x8f, 0x2f, 0x8a, 0x5a, 0x4c, 0x45, 0x97, 0x2f, 0x6a, 0xe3, 0x21, 0x4c, 0x10, 0x02);
static const ble_uuid128_t s_audio_uuid =
    BLE_UUID128_INIT(0x9e, 0x36, 0x8f, 0x2f, 0x8a, 0x5a, 0x4c, 0x45, 0x97, 0x2f, 0x6a, 0xe3, 0x21, 0x4c, 0x10, 0x03);
static const ble_uuid128_t s_status_uuid =
    BLE_UUID128_INIT(0x9e, 0x36, 0x8f, 0x2f, 0x8a, 0x5a, 0x4c, 0x45, 0x97, 0x2f, 0x6a, 0xe3, 0x21, 0x4c, 0x10, 0x04);

static const struct ble_gatt_svc_def s_gatt_services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_service_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &s_command_uuid.u,
                .access_cb = command_access_cb,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid = &s_audio_uuid.u,
                .access_cb = audio_access_cb,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid = &s_status_uuid.u,
                .access_cb = status_access_cb,
                .val_handle = &s_status_val_handle,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
            },
            {0},
        },
    },
    {0},
};

static int flatten_om(struct os_mbuf* om, uint8_t* out, size_t max_len, uint16_t* out_len)
{
    uint16_t len = OS_MBUF_PKTLEN(om);
    if (len > max_len)
    {
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    }
    int rc = ble_hs_mbuf_to_flat(om, out, max_len, out_len);
    return rc == 0 ? 0 : BLE_ATT_ERR_UNLIKELY;
}

static void notify_audio_status(const RemoteAudioStreamInfo* info, const char* reason)
{
    if (!s_status_notify_enabled || s_conn_handle == BLE_CONN_HANDLE_NONE || s_status_val_handle == 0)
    {
        return;
    }

    uint8_t packet[23];
    size_t len = remote_gateway_encode_status_packet(info, packet, sizeof(packet));
    if (len == 0)
    {
        return;
    }
    struct os_mbuf* om = ble_hs_mbuf_from_flat(packet, len);
    if (!om)
    {
        ESP_LOGW(TAG, "audio status notify alloc failed");
        return;
    }
    int rc = ble_gatts_notify_custom(s_conn_handle, s_status_val_handle, om);
    if (rc != 0)
    {
        ESP_LOGW(TAG, "audio status notify failed rc=%d reason=%s", rc, reason ? reason : "");
        return;
    }
    ESP_LOGI(TAG, "audio status notify reason=%s free=%u fill=%u received=%u read=%u high=%u",
        reason ? reason : "",
        (unsigned int)info->free_bytes,
        (unsigned int)info->buffered_bytes,
        (unsigned int)info->total_received_bytes,
        (unsigned int)info->total_read_bytes,
        (unsigned int)info->high_water_bytes);
}

static void audio_status_callback(RemoteGatewaySource owner, const RemoteAudioStreamInfo* info, void* user_ctx)
{
    (void)user_ctx;
    if (owner == REMOTE_GATEWAY_SOURCE_MQTT && info && info->active)
    {
        return;
    }
    notify_audio_status(info, "dispatch");
}

static int status_access_cb(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg)
{
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;
    if (ctxt->op != BLE_GATT_ACCESS_OP_READ_CHR)
    {
        return BLE_ATT_ERR_READ_NOT_PERMITTED;
    }
    RemoteAudioStreamInfo info = remote_dispatch_audio_stream_info();
    uint8_t packet[23];
    size_t len = remote_gateway_encode_status_packet(&info, packet, sizeof(packet));
    int rc = os_mbuf_append(ctxt->om, packet, len);
    return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static int command_access_cb(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg)
{
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR)
    {
        return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
    }

    uint8_t buffer[128];
    uint16_t len = 0;
    int rc = flatten_om(ctxt->om, buffer, sizeof(buffer) - 1, &len);
    if (rc != 0)
    {
        return rc;
    }
    buffer[len] = '\0';

    RemoteCmd cmd = {0};
    if (!remote_protocol_parse_text((const char*)buffer, len, &cmd))
    {
        ESP_LOGW(TAG, "invalid cmd len=%u", (unsigned int)len);
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    }
    ESP_LOGI(TAG, "ble cmd type=%s arg0=\"%s\"", remote_protocol_cmd_type_name(cmd.type), cmd.arg0);
    esp_err_t err = remote_dispatch_command(&cmd, 0);
    return err == ESP_OK ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static int gateway_err_to_att(esp_err_t err)
{
    switch (err)
    {
    case ESP_OK:
        return 0;
    case ESP_ERR_INVALID_SIZE:
    case ESP_ERR_INVALID_ARG:
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    case ESP_ERR_NOT_SUPPORTED:
        return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
    case ESP_ERR_NO_MEM:
        return BLE_ATT_ERR_INSUFFICIENT_RES;
    case ESP_ERR_INVALID_STATE:
    default:
        return BLE_ATT_ERR_UNLIKELY;
    }
}

static int audio_access_cb(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg)
{
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR)
    {
        return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
    }

    uint8_t packet[244];
    uint16_t len = 0;
    int rc = flatten_om(ctxt->om, packet, sizeof(packet), &len);
    if (rc != 0)
    {
        return rc;
    }
    if (len < 1)
    {
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    }

    return gateway_err_to_att(remote_gateway_audio_packet(REMOTE_GATEWAY_SOURCE_BLE, packet, len));
}

static int gap_event_cb(struct ble_gap_event* event, void* arg)
{
    (void)arg;
    switch (event->type)
    {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0)
        {
            s_conn_handle = event->connect.conn_handle;
            ESP_LOGI(TAG, "ble connect handle=%u", (unsigned int)s_conn_handle);
#if CONFIG_LIVE2D_WIFI_ENABLED
            ESP_LOGI(TAG, "pause wifi reconnect while BLE is connected");
            (void)esp_wifi_disconnect();
#endif
        }
        else
        {
            ESP_LOGW(TAG, "ble connect failed status=%d", event->connect.status);
            s_conn_handle = BLE_CONN_HANDLE_NONE;
            s_status_notify_enabled = false;
            start_advertising();
        }
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "ble disconnect reason=%d", event->disconnect.reason);
        s_conn_handle = BLE_CONN_HANDLE_NONE;
        s_status_notify_enabled = false;
        remote_gateway_source_disconnected(REMOTE_GATEWAY_SOURCE_BLE);
#if CONFIG_LIVE2D_WIFI_ENABLED
        ESP_LOGI(TAG, "resume wifi connect after BLE disconnect");
        (void)esp_wifi_connect();
#endif
        start_advertising();
        return 0;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == s_status_val_handle)
        {
            s_status_notify_enabled = event->subscribe.cur_notify;
            ESP_LOGI(TAG, "audio status notify %s", s_status_notify_enabled ? "enabled" : "disabled");
            if (s_status_notify_enabled)
            {
                RemoteAudioStreamInfo info = remote_dispatch_audio_stream_info();
                notify_audio_status(&info, "subscribe");
            }
        }
        return 0;
    default:
        return 0;
    }
}

static void start_advertising(void)
{
    struct ble_gap_adv_params adv_params = {0};
    struct ble_hs_adv_fields fields = {0};
    struct ble_hs_adv_fields rsp_fields = {0};

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (const uint8_t*)DEVICE_NAME;
    fields.name_len = strlen(DEVICE_NAME);
    fields.name_is_complete = 1;

    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0)
    {
        ESP_LOGE(TAG, "adv fields failed rc=%d", rc);
        return;
    }

    rsp_fields.uuids128 = &s_service_uuid;
    rsp_fields.num_uuids128 = 1;
    rsp_fields.uuids128_is_complete = 1;
    rc = ble_gap_adv_rsp_set_fields(&rsp_fields);
    if (rc != 0)
    {
        ESP_LOGE(TAG, "scan rsp fields failed rc=%d", rc);
        return;
    }

    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    rc = ble_gap_adv_start(s_own_addr_type, NULL, BLE_HS_FOREVER, &adv_params, gap_event_cb, NULL);
    if (rc != 0)
    {
        ESP_LOGE(TAG, "adv start failed rc=%d", rc);
        return;
    }
    ESP_LOGI(TAG, "BLE advertising as %s", DEVICE_NAME);
}

static void on_sync(void)
{
    int rc = ble_hs_id_infer_auto(0, &s_own_addr_type);
    if (rc != 0)
    {
        ESP_LOGE(TAG, "addr infer failed rc=%d", rc);
        return;
    }
    start_advertising();
}

static void on_reset(int reason)
{
    ESP_LOGW(TAG, "BLE reset reason=%d", reason);
}

static void host_task(void* param)
{
    (void)param;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

esp_err_t remote_wireless_init(void)
{
    if (s_started)
    {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(remote_gateway_init(), TAG, "gateway init failed");
    ESP_RETURN_ON_ERROR(remote_gateway_register_status_callback(audio_status_callback, NULL), TAG, "gateway status callback failed");

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "nvs erase failed");
        err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "nvs init failed");
    ESP_RETURN_ON_ERROR(nimble_port_init(), TAG, "nimble init failed");

    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sync_cb = on_sync;

    ble_svc_gap_init();
    ble_svc_gatt_init();

    int rc = ble_svc_gap_device_name_set(DEVICE_NAME);
    ESP_RETURN_ON_FALSE(rc == 0, ESP_FAIL, TAG, "device name failed rc=%d", rc);
    rc = ble_gatts_count_cfg(s_gatt_services);
    ESP_RETURN_ON_FALSE(rc == 0, ESP_FAIL, TAG, "gatt count failed rc=%d", rc);
    rc = ble_gatts_add_svcs(s_gatt_services);
    ESP_RETURN_ON_FALSE(rc == 0, ESP_FAIL, TAG, "gatt add failed rc=%d", rc);

    nimble_port_freertos_init(host_task);
    s_started = true;
    return ESP_OK;
}

bool remote_wireless_is_connected(void)
{
    return s_conn_handle != BLE_CONN_HANDLE_NONE;
}
