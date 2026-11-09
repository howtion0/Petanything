#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "bsp/esp-bsp.h"
#include "pet_board.h"
#include "pet_controller.h"
#include "pet_motion.h"

static const char *TAG = "bigeduodong";
static pet_board_t s_board;

void app_main(void)
{
    ESP_LOGI(TAG, "比格多栋 starting: ESP-IDF native, 368x448 CO5300, 192x208 pet");

    esp_err_t nvs_err = nvs_flash_init();
    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES || nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs_err);

    ESP_ERROR_CHECK(pet_board_init(&s_board));
    ESP_LOGI(TAG, "board ready: display=%ux%u, asset=%u bytes, PSRAM_free=%u bytes",
             (unsigned)pet_board_width(&s_board),
             (unsigned)pet_board_height(&s_board),
             (unsigned)pet_board_asset_size(&s_board),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    QueueHandle_t motion_queue = xQueueCreate(1, sizeof(pet_motion_sample_t));
    ESP_ERROR_CHECK(motion_queue != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(pet_motion_start(bsp_i2c_get_handle(), motion_queue));
    ESP_ERROR_CHECK(pet_controller_start(&s_board, motion_queue));
}
