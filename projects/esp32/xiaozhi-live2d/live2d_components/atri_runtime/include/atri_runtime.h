#ifndef ATRI_RUNTIME_H
#define ATRI_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ATRI_DISPLAY_WIDTH 448
#define ATRI_DISPLAY_HEIGHT 368
#define ATRI_RENDER_WIDTH 224
#define ATRI_RENDER_HEIGHT 184
#define ATRI_FRAME_PIXELS (ATRI_DISPLAY_WIDTH * ATRI_DISPLAY_HEIGHT)

typedef struct AtriRuntime AtriRuntime;

typedef struct {
    bool pressed;
    uint16_t x;
    uint16_t y;
} AtriTouchState;

typedef struct {
    bool available;
    uint32_t sample_count;
    float acc_x_g;
    float acc_y_g;
    float acc_z_g;
    float gyro_x_dps;
    float gyro_y_dps;
    float gyro_z_dps;
    float angle_x_deg;
    float angle_y_deg;
    float angle_z_deg;
} AtriImuState;

typedef struct {
    AtriTouchState touch;
    AtriImuState imu;
} AtriInput;

/* Allocates the model and working buffers in PSRAM. Returns NULL on failure.
 * A runtime has one owning render task; calls are not internally synchronized. */
AtriRuntime* atri_runtime_create(void);
/* External package memory must remain alive until destroy. Background is copied.
 * profile 1: Klee native curves; profile 2: generic parameter tracking (no Klee curves).
 * An optional second RGB565+A8 texture is used by DS whale. */
typedef struct {
    const void* moc;
    size_t moc_size;
    const uint16_t* rgb565;
    const uint8_t* a8;
    uint32_t texture_width, texture_height;
    bool klee_motions;
    const uint16_t* rgb565_second;
    const uint8_t* a8_second;
    uint32_t second_width, second_height;
} AtriAssets;
AtriRuntime* atri_runtime_create_assets(const AtriAssets* assets, const uint16_t* background);
void atri_runtime_set_background(AtriRuntime* runtime, const uint16_t* background);
void atri_runtime_default_background(uint16_t* background);
void atri_runtime_destroy(AtriRuntime* runtime);

/* Writes ATRI_FRAME_PIXELS native-endian RGB565 pixels in landscape order.
 * Touch coordinates use this same 448 x 368 landscape space. For the original
 * portrait panel: logical_x = 447 - physical_y, logical_y = physical_x.
 * The caller owns full_frame, panel rotation, byte swapping and presentation.
 * input may be NULL (no touch/IMU). In dialogue, touch and its original tap
 * feedback remain active, while IMU input is ignored; normalized mouth opening
 * (0..1) is applied after touch feedback. Leaving dialogue does not turn an
 * already held touch into a new tap. */
bool atri_runtime_render(AtriRuntime* runtime, uint16_t* full_frame, const AtriInput* input,
                         bool dialogue, float mouth);

#ifdef __cplusplus
}
#endif

#endif
