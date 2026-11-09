#include "atri_runtime.h"

#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"

static int64_t now_us = 10000000;
static unsigned allocations;
static unsigned attempts;
static unsigned fail_attempt;
static unsigned tap_actions;

int64_t esp_timer_get_time(void) { return now_us; }

void test_log(const char* tag, const char* format, ...) {
    (void)tag;
    char message[256];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (strstr(message, "tap action ")) {
        ++tap_actions;
    }
}

static bool allow_allocation(uint32_t caps) {
    assert(caps == (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    ++attempts;
    return attempts != fail_attempt;
}

void* heap_caps_malloc(size_t size, uint32_t caps) {
    if (!allow_allocation(caps)) {
        return NULL;
    }
    void* ptr = malloc(size);
    allocations += ptr != NULL;
    return ptr;
}

void* heap_caps_calloc(size_t count, size_t size, uint32_t caps) {
    if (!allow_allocation(caps)) {
        return NULL;
    }
    void* ptr = calloc(count, size);
    allocations += ptr != NULL;
    return ptr;
}

void* heap_caps_aligned_alloc(size_t alignment, size_t size, uint32_t caps) {
    if (!allow_allocation(caps)) {
        return NULL;
    }
    if (alignment < sizeof(void*)) {
        alignment = sizeof(void*);
    }
    void* ptr = NULL;
    if (posix_memalign(&ptr, alignment, size) != 0) {
        return NULL;
    }
    ++allocations;
    return ptr;
}

void heap_caps_free(void* ptr) {
    if (ptr) {
        assert(allocations > 0);
        --allocations;
        free(ptr);
    }
}

static size_t changed_pixels(const uint16_t* first, const uint16_t* second) {
    size_t count = 0;
    for (size_t i = 0; i < ATRI_FRAME_PIXELS; ++i) {
        count += first[i] != second[i];
    }
    return count;
}

int main(void) {
    const size_t frame_bytes = ATRI_FRAME_PIXELS * sizeof(uint16_t);
    uint16_t* frame = malloc(frame_bytes);
    uint16_t* reference = malloc(frame_bytes);
    uint16_t* closed_mouth = malloc(frame_bytes);
    assert(frame && reference && closed_mouth);

    assert(!atri_runtime_render(NULL, frame, NULL, false, 0));
    atri_runtime_destroy(NULL);

    AtriRuntime* runtime = atri_runtime_create();
    assert(runtime);
    const unsigned successful_attempts = attempts;
    assert(!atri_runtime_render(runtime, NULL, NULL, false, 0));
    assert(atri_runtime_render(runtime, frame, NULL, false, 0));
    memcpy(reference, frame, frame_bytes);

    AtriInput input = {.touch = {.pressed = true, .x = 350, .y = 140}};
    now_us += 180000;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    assert(tap_actions == 0);
    now_us += 1500000;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    assert(tap_actions == 1);
    now_us += 800000;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    const size_t action_changes = changed_pixels(reference, frame);
    assert(action_changes > 100);

    /* Dialogue keeps touch feedback but ignores all IMU changes. */
    input.touch.pressed = false;
    input.imu.available = true;
    input.imu.sample_count = 123;
    input.imu.angle_x_deg = 70.0f;
    input.imu.angle_y_deg = -80.0f;
    input.imu.gyro_z_dps = 200.0f;
    assert(atri_runtime_render(runtime, closed_mouth, &input, true, 0));
    memcpy(reference, closed_mouth, frame_bytes);
    for (int i = 0; i < 8; ++i) {
        now_us += 180000;
        input.imu.angle_y_deg = -input.imu.angle_y_deg;
        assert(atri_runtime_render(runtime, frame, &input, true, 0));
        assert(memcmp(frame, reference, frame_bytes) == 0);
    }
    assert(atri_runtime_render(runtime, frame, &input, true, 1));
    const size_t mouth_changes = changed_pixels(closed_mouth, frame);
    assert(mouth_changes > 0);
    memcpy(reference, frame, frame_bytes);
    assert(atri_runtime_render(runtime, frame, &input, true, 2));
    assert(memcmp(frame, reference, frame_bytes) == 0);
    assert(atri_runtime_render(runtime, frame, &input, true, NAN));
    assert(memcmp(frame, closed_mouth, frame_bytes) == 0);
    assert(atri_runtime_render(runtime, frame, &input, true, -1));
    assert(memcmp(frame, closed_mouth, frame_bytes) == 0);

    input.touch.pressed = true;
    input.touch.x = 0;
    input.touch.y = 367;
    now_us += 180000;
    assert(atri_runtime_render(runtime, frame, &input, true, 0));
    assert(changed_pixels(closed_mouth, frame) > 100);

    /* A press carried across the mode boundary is tracking, not a new action. */
    input.imu.available = false;
    input.touch.pressed = true;
    unsigned before_exit = tap_actions;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    assert(tap_actions == before_exit);
    input.touch.pressed = false;
    now_us += 180000;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    input.touch.pressed = true;
    now_us += 180000;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    assert(tap_actions == before_exit);
    input.touch.x += 30;
    now_us += 2000000;
    assert(atri_runtime_render(runtime, frame, &input, false, 0));
    assert(tap_actions == before_exit); /* Dragging must never trigger a motion. */

    /* Ordinary mode still consumes the original IMU view mapping. */
    input.touch.pressed = false;
    input.imu = (AtriImuState){.available = true};
    now_us += 4000000;
    for (int i = 0; i < 60; ++i) {
        now_us += 180000;
        assert(atri_runtime_render(runtime, frame, &input, false, 0));
    }
    memcpy(reference, frame, frame_bytes);
    input.imu.angle_y_deg = 12.0f;
    for (int i = 0; i < 20; ++i) {
        now_us += 180000;
        assert(atri_runtime_render(runtime, frame, &input, false, 0));
    }
    const size_t imu_changes = changed_pixels(reference, frame);
    assert(imu_changes > 100);
    assert(attempts == successful_attempts); /* Rendering never allocates. */
    atri_runtime_destroy(runtime);
    assert(allocations == 0);

    /* The original ATRI model must also load and render from its own atlas. */
    attempts = 0;
    runtime = atri_runtime_create_model(ATRI_MODEL_ATRI);
    assert(runtime);
    assert(atri_runtime_render(runtime, frame, NULL, false, 0));
    assert(changed_pixels(reference, frame) > 0);
    atri_runtime_destroy(runtime);
    assert(allocations == 0);

    /* Every PSRAM allocation failure must clean up prior successful work. */
    for (unsigned fail = 1; fail <= successful_attempts; ++fail) {
        attempts = 0;
        fail_attempt = fail;
        runtime = atri_runtime_create();
        assert(!runtime);
        assert(allocations == 0);
    }
    free(closed_mouth);
    free(reference);
    free(frame);
    printf(
        "PASS: action=%zu changed pixels, mouth=%zu, IMU=%zu; "
        "dialogue isolation, held-touch transition, zero frame allocations, "
        "and %u allocation-failure paths verified.\n",
        action_changes, mouth_changes, imu_changes, successful_attempts);
    return 0;
}
