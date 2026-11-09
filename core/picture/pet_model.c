#include "pet_model.h"

#include <stddef.h>

typedef struct {
    const char *name;
    uint8_t global_start;
    uint8_t frame_count;
    const uint16_t *durations_ms;
} pet_row_desc_t;

static const uint16_t s_row0[] = {1680, 660, 660, 840, 840, 1920};
/* Effective idle timing requested after the global half-rate presentation
 * pass.  Row 0 frame 3 is the closed-eye frame: one blink now occurs about
 * every four seconds and the eyelids stay closed for only 160 ms.  Keep the
 * package baseline above unchanged for traceability. */
static const uint16_t s_row0_fast_blink[] = {1200, 400, 400, 160, 400, 1440};
static const uint16_t s_row1[] = {120, 120, 120, 120, 120, 120, 120, 220};
static const uint16_t s_row2[] = {120, 120, 120, 120, 120, 120, 120, 220};
static const uint16_t s_row3[] = {140, 140, 140, 280};
static const uint16_t s_row4[] = {140, 140, 140, 140, 280};
static const uint16_t s_row5[] = {140, 140, 140, 140, 140, 140, 140, 240};
static const uint16_t s_row6[] = {150, 150, 150, 150, 150, 260};
static const uint16_t s_row7[] = {120, 120, 120, 120, 120, 220};
static const uint16_t s_row8[] = {150, 150, 150, 150, 150, 280};
static const uint16_t s_gaze[] = {1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000};

static const pet_row_desc_t s_rows[PET_ROW_COUNT] = {
    [PET_ROW_IDLE] = {"idle", 0, 6, s_row0},
    [PET_ROW_DRAG_RIGHT] = {"drag_right", 6, 8, s_row1},
    [PET_ROW_DRAG_LEFT] = {"drag_left", 14, 8, s_row2},
    [PET_ROW_BOOT_WELCOME] = {"boot_welcome", 22, 4, s_row3},
    [PET_ROW_LONG_PRESS_JUMP] = {"long_press_jump", 26, 5, s_row4},
    [PET_ROW_TAP_FAILED] = {"tap_failed", 31, 8, s_row5},
    [PET_ROW_TAP_WAITING] = {"tap_waiting", 39, 6, s_row6},
    [PET_ROW_RESERVED_RUNNING] = {"reserved_running", 45, 6, s_row7},
    [PET_ROW_TAP_REVIEW] = {"tap_review", 51, 6, s_row8},
    [PET_ROW_GAZE_UPPER] = {"gaze_upper", 57, 8, s_gaze},
    [PET_ROW_GAZE_LOWER] = {"gaze_lower", 65, 8, s_gaze},
};

static const pet_row_desc_t *row_desc(pet_row_t row)
{
    if (row < 0 || row >= PET_ROW_COUNT) {
        return NULL;
    }
    return &s_rows[row];
}

int pet_row_frame_count(pet_row_t row)
{
    const pet_row_desc_t *desc = row_desc(row);
    return desc ? desc->frame_count : 0;
}

int pet_row_global_frame(pet_row_t row, int local_frame)
{
    const pet_row_desc_t *desc = row_desc(row);
    if (desc == NULL || local_frame < 0 || local_frame >= desc->frame_count) {
        return -1;
    }
    return desc->global_start + local_frame;
}

uint32_t pet_row_frame_duration_ms(pet_row_t row, int local_frame)
{
    const pet_row_desc_t *desc = row_desc(row);
    if (desc == NULL || local_frame < 0 || local_frame >= desc->frame_count) {
        return 0;
    }
    uint32_t duration_ms = desc->durations_ms[local_frame];
    if (row == PET_ROW_IDLE) {
        return s_row0_fast_blink[local_frame];
    }
    /* User-tuned presentation: keep left/right pickup and the long-press jump
     * responsive and give idle its dedicated fast-blink timing above; play
     * every other animated row at half frame rate.  The package timing tables
     * remain unchanged as the traceable baseline. */
    if (row != PET_ROW_DRAG_RIGHT && row != PET_ROW_DRAG_LEFT &&
        row != PET_ROW_LONG_PRESS_JUMP) {
        duration_ms *= 2;
    }
    return duration_ms;
}

const char *pet_row_name(pet_row_t row)
{
    const pet_row_desc_t *desc = row_desc(row);
    return desc ? desc->name : "invalid";
}
