#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "pet_board.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t pet_controller_start(pet_board_t *board, QueueHandle_t motion_queue);

#ifdef __cplusplus
}
#endif
