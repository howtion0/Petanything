#include "pet_controller.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "pet_model.h"
#include "pet_motion.h"

#define PET_CONTROLLER_PERIOD_MS 10
#define PET_POSITION_COMMIT_PERIOD_MS 34
#define PET_BUTTON_DEBOUNCE_MS 30
#define PET_TOUCH_LONG_PRESS_MS 500
#define PET_TOUCH_TAP_MAX_MS 350
#define PET_TOUCH_GAZE_DEBOUNCE_MS 120
#define PET_TOUCH_GAZE_RELEASE_MS 150
#define PET_TOUCH_MOVE_LIMIT_PX 12
#define PET_HITBOX_INSET_PX 6
#define PET_LONG_PRESS_TOLERANCE_PX 16
#define PET_DIRECTION_HYSTERESIS_DEG 4.0f
#define PET_RETURN_DURATION_MS 400
#define PET_PIXEL_SHIFT_PERIOD_MS 75000
#define PET_HEALTH_LOG_PERIOD_MS 60000
#define PET_DIM_AFTER_MS (5 * 60 * 1000)
#define PET_OFF_AFTER_MS (30 * 60 * 1000)

static const char *TAG = "pet_controller";

typedef enum {
    PET_STATE_BOOT,
    PET_STATE_BUTTON,
    PET_STATE_IDLE,
    PET_STATE_TAP,
    PET_STATE_LONG_PRESS,
    PET_STATE_GAZE,
    PET_STATE_IMU,
} pet_state_t;

typedef struct {
    bool active;
    bool started_inside;
    bool consumed;
    bool moved_too_far;
    int16_t down_x;
    int16_t down_y;
    int16_t last_x;
    int16_t last_y;
    int16_t stable_x;
    int16_t stable_y;
    int64_t down_us;
    int64_t stable_since_us;
} pet_gesture_t;

typedef struct {
    pet_board_t *board;
    QueueHandle_t motion_queue;
    pet_motion_sample_t motion;
    pet_state_t state;
    pet_row_t row;
    int frame;
    int boot_loops;
    int last_tap_action;
    int gaze_sector;
    int current_x;
    int current_y;
    int rest_x;
    int rest_y;
    int16_t motion_offset_origin;
    int return_start_x;
    int return_start_y;
    int64_t next_frame_us;
    int64_t gaze_release_us;
    int64_t return_start_us;
    int64_t last_activity_us;
    int64_t last_pixel_shift_us;
    int64_t last_health_log_us;
    int64_t last_position_commit_us;
    uint8_t pixel_shift_step;
    bool returning;
    bool button_raw_pressed;
    bool button_pressed;
    bool suppress_motion_until_stationary;
    bool touch_pressed;
    bool long_release_requested;
    bool dimmed;
    bool sleeping;
    int64_t button_raw_since_us;
    pet_gesture_t gesture;
} pet_controller_t;

static int64_t milliseconds_to_us(uint32_t milliseconds)
{
    return (int64_t)milliseconds * 1000;
}

static int clamp_x(int x)
{
    return x < 0 ? 0 : (x > PET_SCREEN_WIDTH - PET_FRAME_WIDTH ?
           PET_SCREEN_WIDTH - PET_FRAME_WIDTH : x);
}

static int clamp_y(int y)
{
    return y < 0 ? 0 : (y > PET_SCREEN_HEIGHT - PET_FRAME_HEIGHT ?
           PET_SCREEN_HEIGHT - PET_FRAME_HEIGHT : y);
}

static const char *state_name(pet_state_t state)
{
    static const char *names[] = {
        "boot", "button", "idle", "tap", "long_press", "gaze", "imu",
    };
    return state >= PET_STATE_BOOT && state <= PET_STATE_IMU ? names[state] : "invalid";
}

static esp_err_t render_current_frame(pet_controller_t *controller)
{
    int global_frame = pet_row_global_frame(controller->row, controller->frame);
    if (global_frame < 0) {
        return ESP_ERR_INVALID_ARG;
    }
    return pet_board_show_frame(
        controller->board, global_frame, controller->current_x, controller->current_y);
}

static esp_err_t commit_position(
    pet_controller_t *controller,
    int target_x,
    int target_y,
    int max_step,
    int64_t now_us)
{
    if (now_us - controller->last_position_commit_us <
        milliseconds_to_us(PET_POSITION_COMMIT_PERIOD_MS)) {
        return ESP_OK;
    }
    target_x = clamp_x(target_x);
    target_y = clamp_y(target_y);
    int dx = target_x - controller->current_x;
    int dy = target_y - controller->current_y;
    dx = dx > max_step ? max_step : (dx < -max_step ? -max_step : dx);
    dy = dy > max_step ? max_step : (dy < -max_step ? -max_step : dy);
    if (dx == 0 && dy == 0) {
        return ESP_OK;
    }
    controller->current_x += dx;
    controller->current_y += dy;
    controller->last_position_commit_us = now_us;
    return pet_board_set_position(
        controller->board, controller->current_x, controller->current_y);
}

static esp_err_t set_animation(
    pet_controller_t *controller,
    pet_state_t state,
    pet_row_t row,
    int64_t now_us)
{
    controller->state = state;
    controller->row = row;
    controller->frame = 0;
    controller->next_frame_us = now_us +
        milliseconds_to_us(pet_row_frame_duration_ms(row, 0));
    ESP_LOGI(TAG, "state=%s row=%d(%s)", state_name(state), row, pet_row_name(row));
    return render_current_frame(controller);
}

static esp_err_t enter_idle(pet_controller_t *controller, int64_t now_us)
{
    controller->long_release_requested = false;
    controller->gaze_sector = -1;
    return set_animation(controller, PET_STATE_IDLE, PET_ROW_IDLE, now_us);
}

static esp_err_t advance_animation(pet_controller_t *controller, int64_t now_us)
{
    if (controller->state == PET_STATE_GAZE || now_us < controller->next_frame_us) {
        return ESP_OK;
    }

    ++controller->frame;
    if (controller->frame >= pet_row_frame_count(controller->row)) {
        controller->frame = 0;
        switch (controller->state) {
        case PET_STATE_BOOT:
            ++controller->boot_loops;
            if (controller->boot_loops >= 3) {
                ESP_LOGI(TAG, "A01: welcome completed three loops");
                return enter_idle(controller, now_us);
            }
            break;
        case PET_STATE_TAP:
            return enter_idle(controller, now_us);
        case PET_STATE_BUTTON:
            break;
        case PET_STATE_LONG_PRESS:
            if (controller->long_release_requested || !controller->touch_pressed) {
                ESP_LOGI(TAG, "A05: long press released, loop finished without tap");
                return enter_idle(controller, now_us);
            }
            break;
        case PET_STATE_IDLE:
        case PET_STATE_IMU:
        case PET_STATE_GAZE:
            break;
        }
    }

    controller->next_frame_us = now_us +
        milliseconds_to_us(pet_row_frame_duration_ms(controller->row, controller->frame));
    return render_current_frame(controller);
}

static bool point_in_hitbox(const pet_controller_t *controller, int x, int y, int tolerance)
{
    int left = controller->current_x + PET_HITBOX_INSET_PX - tolerance;
    int right = controller->current_x + PET_FRAME_WIDTH - PET_HITBOX_INSET_PX + tolerance;
    int top = controller->current_y + PET_HITBOX_INSET_PX - tolerance;
    int bottom = controller->current_y + PET_FRAME_HEIGHT - PET_HITBOX_INSET_PX + tolerance;
    return x >= left && x < right && y >= top && y < bottom;
}

static int squared_distance(int x1, int y1, int x2, int y2)
{
    int dx = x1 - x2;
    int dy = y1 - y2;
    return dx * dx + dy * dy;
}

static float circular_difference_deg(float a, float b)
{
    float difference = a - b;
    while (difference > 180.0f) {
        difference -= 360.0f;
    }
    while (difference < -180.0f) {
        difference += 360.0f;
    }
    return difference;
}

static int gaze_sector_for_point(pet_controller_t *controller, int x, int y)
{
    float center_x = controller->current_x + PET_FRAME_WIDTH * 0.5f;
    float center_y = controller->current_y + PET_FRAME_HEIGHT * 0.5f;
    float angle = atan2f(x - center_x, center_y - y) * 57.2957795f;
    if (angle < 0.0f) {
        angle += 360.0f;
    }
    int candidate = ((int)floorf((angle + 11.25f) / 22.5f)) & 15;
    if (controller->gaze_sector >= 0 && candidate != controller->gaze_sector) {
        float old_center = controller->gaze_sector * 22.5f;
        if (fabsf(circular_difference_deg(angle, old_center)) <=
            11.25f + PET_DIRECTION_HYSTERESIS_DEG) {
            return controller->gaze_sector;
        }
    }
    return candidate;
}

static esp_err_t show_gaze(pet_controller_t *controller, int sector, int64_t now_us)
{
    if (sector == controller->gaze_sector && controller->state == PET_STATE_GAZE) {
        return ESP_OK;
    }
    controller->state = PET_STATE_GAZE;
    controller->gaze_sector = sector;
    controller->row = sector < 8 ? PET_ROW_GAZE_UPPER : PET_ROW_GAZE_LOWER;
    controller->frame = sector & 7;
    controller->next_frame_us = INT64_MAX;
    controller->gaze_release_us = 0;
    ESP_LOGI(TAG, "state=gaze sector=%d angle=%.1fdeg row=%d col=%d",
             sector, sector * 22.5f, controller->row, controller->frame);
    (void)now_us;
    return render_current_frame(controller);
}

static void note_activity(pet_controller_t *controller, int64_t now_us)
{
    controller->last_activity_us = now_us;
    if (controller->sleeping) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(pet_board_set_display_on(controller->board, true));
        controller->sleeping = false;
    }
    if (controller->dimmed || controller->board->brightness_percent != 50) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(pet_board_set_brightness(controller->board, 50));
        controller->dimmed = false;
    }
}

static esp_err_t trigger_tap(pet_controller_t *controller, int64_t now_us)
{
    static const pet_row_t tap_rows[] = {
        PET_ROW_TAP_FAILED,
        PET_ROW_TAP_WAITING,
        PET_ROW_TAP_REVIEW,
    };
    int choice = esp_random() % 3;
    if (choice == controller->last_tap_action) {
        choice = esp_random() % 3;
    }
    controller->last_tap_action = choice;
    ESP_LOGI(TAG, "A03/A04: short tap chose pool index=%d row=%d", choice, tap_rows[choice]);
    return set_animation(controller, PET_STATE_TAP, tap_rows[choice], now_us);
}

static esp_err_t begin_gesture(pet_controller_t *controller, int x, int y, int64_t now_us)
{
    pet_gesture_t *gesture = &controller->gesture;
    pet_state_t state_at_down = controller->state;
    memset(gesture, 0, sizeof(*gesture));
    gesture->active = true;
    gesture->started_inside = point_in_hitbox(controller, x, y, 0);
    gesture->down_x = gesture->last_x = gesture->stable_x = x;
    gesture->down_y = gesture->last_y = gesture->stable_y = y;
    gesture->down_us = gesture->stable_since_us = now_us;
    if (state_at_down == PET_STATE_BOOT) {
        gesture->consumed = true;
    }
    ESP_LOGI(TAG, "touch down: x=%d y=%d hit=%s state=%s",
             x, y, gesture->started_inside ? "pet" : "outside", state_name(state_at_down));

    /* Touch owns the state machine above IMU.  Freeze the current screen
     * position as the new base and rebase the still-running IMU displacement
     * so it cannot jump when touch control eventually finishes. */
    if (state_at_down == PET_STATE_IMU) {
        controller->returning = false;
        controller->rest_x = controller->current_x;
        controller->rest_y = controller->current_y;
        controller->motion_offset_origin = controller->motion.offset_x;
        ESP_LOGI(TAG, "touch overrides IMU at (%d,%d), offset_origin=%d",
                 controller->rest_x,
                 controller->rest_y,
                 controller->motion_offset_origin);
        ESP_RETURN_ON_ERROR(enter_idle(controller, now_us), TAG, "touch override idle");
    } else if (controller->returning) {
        controller->returning = false;
        controller->rest_x = controller->current_x;
        controller->rest_y = controller->current_y;
    }
    note_activity(controller, now_us);
    return ESP_OK;
}

static esp_err_t update_gesture(pet_controller_t *controller, int x, int y, int64_t now_us)
{
    pet_gesture_t *gesture = &controller->gesture;
    gesture->last_x = x;
    gesture->last_y = y;
    int move_limit_squared = PET_TOUCH_MOVE_LIMIT_PX * PET_TOUCH_MOVE_LIMIT_PX;
    if (squared_distance(x, y, gesture->down_x, gesture->down_y) > move_limit_squared) {
        gesture->moved_too_far = true;
    }

    if (controller->state == PET_STATE_BOOT) {
        gesture->consumed = true;
        return ESP_OK;
    }
    /* A sequence that started during boot stays ignored until release.  Long
     * press and gaze also set consumed, but those states must keep updating. */
    if (gesture->consumed && controller->state != PET_STATE_LONG_PRESS &&
        controller->state != PET_STATE_GAZE) {
        return ESP_OK;
    }

    int64_t held_us = now_us - gesture->down_us;
    if (gesture->started_inside && !gesture->consumed && !gesture->moved_too_far &&
        held_us >= milliseconds_to_us(PET_TOUCH_LONG_PRESS_MS) &&
        point_in_hitbox(controller, x, y, PET_LONG_PRESS_TOLERANCE_PX)) {
        gesture->consumed = true;
        controller->long_release_requested = false;
        ESP_LOGI(TAG, "A05: long press accepted at %lldms", (long long)(held_us / 1000));
        return set_animation(controller, PET_STATE_LONG_PRESS, PET_ROW_LONG_PRESS_JUMP, now_us);
    }

    if (!gesture->started_inside) {
        if (squared_distance(x, y, gesture->stable_x, gesture->stable_y) > move_limit_squared) {
            gesture->stable_x = x;
            gesture->stable_y = y;
            gesture->stable_since_us = now_us;
        }
        if (now_us - gesture->stable_since_us >=
            milliseconds_to_us(PET_TOUCH_GAZE_DEBOUNCE_MS)) {
            gesture->consumed = true;
            return show_gaze(controller, gaze_sector_for_point(controller, x, y), now_us);
        }
    } else if (controller->state == PET_STATE_LONG_PRESS) {
        gesture->consumed = true;
    }
    return ESP_OK;
}

static esp_err_t end_gesture(pet_controller_t *controller, int64_t now_us)
{
    pet_gesture_t *gesture = &controller->gesture;
    int64_t held_us = now_us - gesture->down_us;
    ESP_LOGI(TAG, "touch up: duration=%lldms consumed=%s moved=%s",
             (long long)(held_us / 1000),
             gesture->consumed ? "yes" : "no",
             gesture->moved_too_far ? "yes" : "no");

    if (controller->state == PET_STATE_LONG_PRESS) {
        controller->long_release_requested = true;
        gesture->consumed = true;
    } else if (controller->state == PET_STATE_GAZE) {
        controller->gaze_release_us = now_us + milliseconds_to_us(PET_TOUCH_GAZE_RELEASE_MS);
    } else if (!gesture->consumed && gesture->started_inside &&
               !gesture->moved_too_far &&
               held_us <= milliseconds_to_us(PET_TOUCH_TAP_MAX_MS) &&
               point_in_hitbox(controller, gesture->last_x, gesture->last_y,
                               PET_LONG_PRESS_TOLERANCE_PX)) {
        ESP_RETURN_ON_ERROR(trigger_tap(controller, now_us), TAG, "tap animation");
    }
    gesture->active = false;
    return ESP_OK;
}

static esp_err_t poll_touch(pet_controller_t *controller, int64_t now_us)
{
    bool pressed = false;
    uint16_t x = 0;
    uint16_t y = 0;
    esp_err_t err = pet_board_read_touch(controller->board, &pressed, &x, &y);
    if (err != ESP_OK) {
        return err;
    }

    /* The physical BOOT button owns the interaction above capacitive touch.
     * Still track whether the finger is down, but consume the existing touch
     * sequence so releasing the button cannot synthesize a stale tap. */
    if (controller->button_pressed) {
        controller->touch_pressed = pressed;
        if (controller->gesture.active) {
            controller->gesture.consumed = true;
            controller->gesture.active = false;
        }
        return ESP_OK;
    }

    if (pressed && !controller->touch_pressed) {
        controller->touch_pressed = true;
        ESP_RETURN_ON_ERROR(begin_gesture(controller, x, y, now_us), TAG, "gesture begin");
    }
    if (pressed && controller->gesture.active) {
        ESP_RETURN_ON_ERROR(update_gesture(controller, x, y, now_us), TAG, "gesture update");
    }
    if (!pressed && controller->touch_pressed) {
        controller->touch_pressed = false;
        if (controller->gesture.active) {
            ESP_RETURN_ON_ERROR(end_gesture(controller, now_us), TAG, "gesture end");
        }
    }
    return ESP_OK;
}

static esp_err_t begin_button(pet_controller_t *controller, int64_t now_us)
{
    /* A button press cancels the current touch meaning immediately, freezes
     * the current pet location, and prevents the held-board IMU sample from
     * taking the state back as soon as the button is released. */
    controller->gesture.consumed = true;
    controller->gesture.active = false;
    controller->returning = false;
    controller->rest_x = controller->current_x;
    controller->rest_y = controller->current_y;
    controller->motion_offset_origin = controller->motion.offset_x;
    controller->suppress_motion_until_stationary = true;
    note_activity(controller, now_us);
    ESP_LOGI(TAG, "button overrides touch/IMU: jump while held");
    return set_animation(controller, PET_STATE_BUTTON, PET_ROW_LONG_PRESS_JUMP, now_us);
}

static esp_err_t end_button(pet_controller_t *controller, int64_t now_us)
{
    ESP_LOGI(TAG, "button released: return to idle immediately");
    return enter_idle(controller, now_us);
}

static esp_err_t poll_button(pet_controller_t *controller, int64_t now_us)
{
    bool raw_pressed = false;
    ESP_RETURN_ON_ERROR(pet_board_read_button(controller->board, &raw_pressed),
                        TAG, "button read");

    if (raw_pressed != controller->button_raw_pressed) {
        controller->button_raw_pressed = raw_pressed;
        controller->button_raw_since_us = now_us;
    }
    if (raw_pressed != controller->button_pressed &&
        now_us - controller->button_raw_since_us >=
            milliseconds_to_us(PET_BUTTON_DEBOUNCE_MS)) {
        controller->button_pressed = raw_pressed;
        if (raw_pressed) {
            if (controller->state == PET_STATE_BOOT) {
                ESP_LOGI(TAG, "button held during boot; welcome keeps priority");
            } else {
                ESP_RETURN_ON_ERROR(begin_button(controller, now_us), TAG, "button down");
            }
        } else if (controller->state == PET_STATE_BUTTON) {
            ESP_RETURN_ON_ERROR(end_button(controller, now_us), TAG, "button up");
        }
    }

    /* If GPIO0 was already held while the welcome animation ended, start the
     * jump on the first post-boot tick without requiring a release/repress. */
    if (controller->button_pressed && controller->state != PET_STATE_BOOT &&
        controller->state != PET_STATE_BUTTON) {
        ESP_RETURN_ON_ERROR(begin_button(controller, now_us), TAG, "button hold");
    }
    return ESP_OK;
}

static bool interaction_has_priority(const pet_controller_t *controller)
{
    return controller->button_pressed || controller->state == PET_STATE_BUTTON ||
           controller->touch_pressed || controller->gesture.active ||
           controller->state == PET_STATE_TAP ||
           controller->state == PET_STATE_LONG_PRESS ||
           controller->state == PET_STATE_GAZE;
}

static esp_err_t update_motion(pet_controller_t *controller, int64_t now_us)
{
    pet_motion_sample_t latest;
    bool received = false;
    bool was_moving = controller->motion.moving;
    while (xQueueReceive(controller->motion_queue, &latest, 0) == pdTRUE) {
        controller->motion = latest;
        received = true;
    }
    if (!received || !latest.calibrated || controller->state == PET_STATE_BOOT) {
        return ESP_OK;
    }

    if (latest.moving && !was_moving) {
        controller->motion_offset_origin = latest.offset_x;
    }

    if (controller->suppress_motion_until_stationary) {
        if (latest.moving) {
            controller->motion_offset_origin = latest.offset_x;
        } else {
            controller->suppress_motion_until_stationary = false;
            ESP_LOGI(TAG, "button IMU suppression cleared after stationary sample");
        }
        return ESP_OK;
    }

    if (interaction_has_priority(controller)) {
        /* Keep rebasing while button/touch owns the state.  Once the
         * interaction finishes, IMU resumes from the then-current position
         * with only new displacement, never the displacement accumulated
         * under the higher-priority input. */
        if (latest.moving) {
            controller->motion_offset_origin = latest.offset_x;
        }
        return ESP_OK;
    }

    if (latest.moving) {
        note_activity(controller, now_us);
        controller->returning = false;
        pet_row_t motion_row = latest.direction >= 0 ? PET_ROW_DRAG_RIGHT : PET_ROW_DRAG_LEFT;
        if (controller->state != PET_STATE_IMU || controller->row != motion_row) {
            ESP_RETURN_ON_ERROR(set_animation(controller, PET_STATE_IMU, motion_row, now_us),
                                TAG, "IMU animation");
        }
        ESP_RETURN_ON_ERROR(
            commit_position(controller,
                            controller->rest_x + latest.offset_x - controller->motion_offset_origin,
                            controller->rest_y, 4, now_us),
            TAG,
            "IMU position");
    } else if (controller->state == PET_STATE_IMU) {
        if (latest.park_at_current) {
            controller->returning = false;
            controller->rest_x = controller->current_x;
            controller->rest_y = controller->current_y;
            ESP_LOGI(TAG,
                     "A12: tilt below 10deg; idle parked at current position (%d,%d)",
                     controller->rest_x,
                     controller->rest_y);
        } else {
            controller->returning = true;
            controller->return_start_x = controller->current_x;
            controller->return_start_y = controller->current_y;
            controller->return_start_us = now_us;
            ESP_LOGI(TAG, "A12: placed while tilted; returning to center over %dms",
                     PET_RETURN_DURATION_MS);
        }
        ESP_RETURN_ON_ERROR(enter_idle(controller, now_us), TAG, "placed idle");
    }
    return ESP_OK;
}

static esp_err_t update_return(pet_controller_t *controller, int64_t now_us)
{
    if (!controller->returning) {
        return ESP_OK;
    }
    float progress = (float)(now_us - controller->return_start_us) /
                     milliseconds_to_us(PET_RETURN_DURATION_MS);
    if (progress >= 1.0f) {
        progress = 1.0f;
    }
    float eased = 1.0f - (1.0f - progress) * (1.0f - progress);
    int new_x = lroundf(controller->return_start_x +
                        (PET_DEFAULT_X - controller->return_start_x) * eased);
    int new_y = lroundf(controller->return_start_y +
                        (PET_DEFAULT_Y - controller->return_start_y) * eased);
    ESP_RETURN_ON_ERROR(
        commit_position(controller, new_x, new_y, 6, now_us),
        TAG,
        "return position");
    if (progress >= 1.0f && controller->current_x == PET_DEFAULT_X &&
        controller->current_y == PET_DEFAULT_Y) {
        controller->returning = false;
        controller->rest_x = PET_DEFAULT_X;
        controller->rest_y = PET_DEFAULT_Y;
    }
    return ESP_OK;
}

static esp_err_t update_gaze_release(pet_controller_t *controller, int64_t now_us)
{
    if (controller->state == PET_STATE_GAZE && !controller->touch_pressed &&
        controller->gaze_release_us > 0 && now_us >= controller->gaze_release_us) {
        return enter_idle(controller, now_us);
    }
    return ESP_OK;
}

static esp_err_t update_pixel_shift(pet_controller_t *controller, int64_t now_us)
{
    static const int8_t shifts[][2] = {
        {0, 0}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1},
    };
    if (controller->state != PET_STATE_IDLE || controller->returning ||
        controller->touch_pressed || controller->motion.moving ||
        now_us - controller->last_pixel_shift_us <
        milliseconds_to_us(PET_PIXEL_SHIFT_PERIOD_MS)) {
        return ESP_OK;
    }
    controller->last_pixel_shift_us = now_us;
    controller->pixel_shift_step = (controller->pixel_shift_step + 1) %
                                   (sizeof(shifts) / sizeof(shifts[0]));
    int target_x = clamp_x(controller->rest_x + shifts[controller->pixel_shift_step][0]);
    int target_y = clamp_y(controller->rest_y + shifts[controller->pixel_shift_step][1]);
    ESP_RETURN_ON_ERROR(commit_position(controller, target_x, target_y, 1, now_us),
                        TAG, "pixel shift position");
    ESP_LOGI(TAG, "AMOLED pixel shift: x=%d y=%d", controller->current_x, controller->current_y);
    return ESP_OK;
}

static void update_power(pet_controller_t *controller, int64_t now_us)
{
    int64_t idle_us = now_us - controller->last_activity_us;
    if (!controller->sleeping && idle_us >= milliseconds_to_us(PET_OFF_AFTER_MS)) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(pet_board_set_display_on(controller->board, false));
        controller->sleeping = true;
        ESP_LOGI(TAG, "AMOLED off after 30 minutes inactivity; touch/IMU remain awake");
    } else if (!controller->dimmed && idle_us >= milliseconds_to_us(PET_DIM_AFTER_MS)) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(pet_board_set_brightness(controller->board, 20));
        controller->dimmed = true;
        ESP_LOGI(TAG, "AMOLED dimmed to 20%% after 5 minutes inactivity");
    }
}

static void log_health(pet_controller_t *controller, int64_t now_us)
{
    if (now_us - controller->last_health_log_us <
        milliseconds_to_us(PET_HEALTH_LOG_PERIOD_MS)) {
        return;
    }
    controller->last_health_log_us = now_us;
    ESP_LOGI(TAG,
             "health: state=%s tilt=%.1fdeg horizontal=%+.1fdeg offset=%d internal_free=%u internal_min=%u psram_free=%u psram_min=%u stack_hwm=%u",
             state_name(controller->state),
             controller->motion.tilt_degrees,
             controller->motion.horizontal_tilt_degrees,
             controller->motion.offset_x,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM),
             (unsigned)uxTaskGetStackHighWaterMark(NULL));
}

static void controller_task(void *argument)
{
    pet_controller_t *controller = (pet_controller_t *)argument;
    int64_t now_us = esp_timer_get_time();
    controller->last_activity_us = now_us;
    controller->last_pixel_shift_us = now_us;
    controller->last_health_log_us = now_us;
    controller->last_position_commit_us = now_us;
    controller->current_x = PET_DEFAULT_X;
    controller->current_y = PET_DEFAULT_Y;
    controller->rest_x = PET_DEFAULT_X;
    controller->rest_y = PET_DEFAULT_Y;
    controller->last_tap_action = -1;
    controller->gaze_sector = -1;
    ESP_ERROR_CHECK(set_animation(controller, PET_STATE_BOOT, PET_ROW_BOOT_WELCOME, now_us));

    TickType_t wake_time = xTaskGetTickCount();
    uint32_t touch_errors = 0;
    while (true) {
        now_us = esp_timer_get_time();
        ESP_ERROR_CHECK_WITHOUT_ABORT(poll_button(controller, now_us));
        esp_err_t touch_err = poll_touch(controller, now_us);
        if (touch_err != ESP_OK && (++touch_errors % 100) == 1) {
            ESP_LOGW(TAG, "touch polling failed: %s", esp_err_to_name(touch_err));
        } else if (touch_err == ESP_OK) {
            touch_errors = 0;
        }
        ESP_ERROR_CHECK_WITHOUT_ABORT(update_motion(controller, now_us));
        ESP_ERROR_CHECK_WITHOUT_ABORT(update_gaze_release(controller, now_us));
        ESP_ERROR_CHECK_WITHOUT_ABORT(update_return(controller, now_us));
        ESP_ERROR_CHECK_WITHOUT_ABORT(update_pixel_shift(controller, now_us));
        ESP_ERROR_CHECK_WITHOUT_ABORT(advance_animation(controller, now_us));
        update_power(controller, now_us);
        log_health(controller, now_us);
        xTaskDelayUntil(&wake_time, pdMS_TO_TICKS(PET_CONTROLLER_PERIOD_MS));
    }
}

esp_err_t pet_controller_start(pet_board_t *board, QueueHandle_t motion_queue)
{
    if (board == NULL || motion_queue == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    pet_controller_t *controller = calloc(1, sizeof(*controller));
    if (controller == NULL) {
        return ESP_ERR_NO_MEM;
    }
    controller->board = board;
    controller->motion_queue = motion_queue;
    if (xTaskCreatePinnedToCore(
            controller_task, "pet_controller", 7168, controller, 7, NULL, 1) != pdPASS) {
        free(controller);
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG,
             "interaction task ready: 10ms tick, priority boot>button>touch(long/gaze/tap)>IMU>idle");
    return ESP_OK;
}
