#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PET_SCREEN_WIDTH 368
#define PET_SCREEN_HEIGHT 448
#define PET_FRAME_WIDTH 192
#define PET_FRAME_HEIGHT 208
#define PET_DEFAULT_X 88
#define PET_DEFAULT_Y 120
#define PET_TOTAL_FRAMES 73

typedef enum {
    PET_ROW_IDLE = 0,
    PET_ROW_DRAG_RIGHT = 1,
    PET_ROW_DRAG_LEFT = 2,
    PET_ROW_BOOT_WELCOME = 3,
    PET_ROW_LONG_PRESS_JUMP = 4,
    PET_ROW_TAP_FAILED = 5,
    PET_ROW_TAP_WAITING = 6,
    PET_ROW_RESERVED_RUNNING = 7,
    PET_ROW_TAP_REVIEW = 8,
    PET_ROW_GAZE_UPPER = 9,
    PET_ROW_GAZE_LOWER = 10,
    PET_ROW_COUNT = 11,
} pet_row_t;

int pet_row_frame_count(pet_row_t row);
int pet_row_global_frame(pet_row_t row, int local_frame);
uint32_t pet_row_frame_duration_ms(pet_row_t row, int local_frame);
const char *pet_row_name(pet_row_t row);

#ifdef __cplusplus
}
#endif
