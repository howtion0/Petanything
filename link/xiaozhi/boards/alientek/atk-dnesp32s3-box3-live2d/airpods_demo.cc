// SPDX-License-Identifier: Apache-2.0
// Advertisement bytes from ECTO-1A/AppleJuice, ESP32-Arduino/applejuice,
// by Ronald Stoner; based on chipik / _hexway / ECTO-1A & SAY-10.
// PetAnything adaptation: NimBLE, physical trigger, fixed identity, finite duration.
#include "sdkconfig.h"
#ifdef CONFIG_PET_AIRPODS_DEMO
#include "airpods_demo.h"
#include "application.h"
#include "board.h"
#include "display.h"
#include <atomic>
#include <esp_bt.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nimble/nimble_port.h>
#include <nimble/nimble_port_freertos.h>
#include <host/ble_hs.h>
#include <host/util/util.h>

namespace {
constexpr char kTag[] = "AirpodsDemo";
// AirPods (first generation). One legacy advertising packet, 31 bytes total.
constexpr uint8_t kAdvertisement[] = {
    0x1e,0xff,0x4c,0x00,0x07,0x19,0x07,0x02,0x20,0x75,0xaa,0x30,
    0x01,0x00,0x00,0x45,0x12,0x12,0x12,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00};
static_assert(sizeof(kAdvertisement) == 31);
std::atomic<bool> busy{false}, synced{false};
bool initialized = false;  // Only accessed by the exclusive worker.

void Notify(const char* message) {
    Application::GetInstance().Schedule([message] {
        Board::GetInstance().GetDisplay()->ShowNotification(message);
    });
}
int GapEvent(ble_gap_event* event, void*) {
    if (event->type == BLE_GAP_EVENT_ADV_COMPLETE)
        ESP_LOGI(kTag, "Advertising complete reason=%d", event->adv_complete.reason);
    return 0;
}
void Worker(void*) {
    bool ok = true;
    if (!initialized) {
        esp_err_t err = nimble_port_init();
        if (err != ESP_OK) {
            ESP_LOGE(kTag, "NimBLE init failed: %s", esp_err_to_name(err));
            ok = false;
        } else {
            ble_hs_cfg.sync_cb = [] {
                const int rc = ble_hs_util_ensure_addr(0);
                synced.store(rc == 0);
                ESP_LOGI(kTag, "Host synchronized address_status=%d", rc);
            };
            ble_hs_cfg.reset_cb = [](int reason) {
                synced.store(false);
                ESP_LOGW(kTag, "Host reset reason=%d; no automatic advertising", reason);
            };
            nimble_port_freertos_init([](void*) {
                nimble_port_run();
                nimble_port_freertos_deinit();
            });
            initialized = true;
        }
    }
    for (int i = 0; ok && !synced.load() && i < 100; ++i)
        vTaskDelay(pdMS_TO_TICKS(50));
    uint8_t address_type = 0;
    int rc = -1;
    if (ok && synced.load()) {
        rc = ble_hs_id_infer_auto(0, &address_type);
        if (rc == 0) rc = ble_gap_adv_set_data(kAdvertisement, sizeof(kAdvertisement));
        // Standard 0 dBm power for the nearby, manually initiated observation.
        if (rc == 0 && esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_N0) != ESP_OK)
            rc = -1;
        if (rc == 0) {
            ble_gap_adv_params params{};
            params.conn_mode = BLE_GAP_CONN_MODE_NON;
            params.disc_mode = BLE_GAP_DISC_MODE_GEN;
            params.itvl_min = 160; // 100 ms
            params.itvl_max = 240; // 150 ms
            rc = ble_gap_adv_start(address_type, nullptr, 10000, &params, GapEvent, nullptr);
        }
    }
    if (rc == 0) {
        ESP_LOGI(kTag, "AirPods advertisement started: 10 seconds, 0 dBm");
        Notify("AirPods demo: 10s");
        vTaskDelay(pdMS_TO_TICKS(10500));
        // Native NimBLE duration is primary; additionally stop if still active.
        if (ble_gap_adv_active()) ble_gap_adv_stop();
        ESP_LOGI(kTag, "Session ended; advertising active=%d", ble_gap_adv_active());
        Notify("AirPods demo ended");
    } else {
        ESP_LOGE(kTag, "Advertisement not started rc=%d synced=%d", rc, int(synced.load()));
        Notify("BLE demo unavailable");
    }
    vTaskDelay(pdMS_TO_TICKS(5000));
    busy.store(false);
    vTaskDelete(nullptr);
}
} // namespace

void RequestAirpodsDemo() {
    if (busy.exchange(true)) return;
    if (xTaskCreate(Worker, "airpods_demo", 4096, nullptr, 2, nullptr) != pdPASS) {
        busy.store(false);
        ESP_LOGE(kTag, "Cannot allocate demo worker");
        Notify("BLE demo: low memory");
    }
}
#endif
