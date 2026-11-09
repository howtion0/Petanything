/* DESIGN CONTRACT ONLY: no implementation or public SDK is shipped here.
 * Source-level C99 contract; not a dynamic binary ABI or network struct.
 * See README.md for ownership, limits and callback ordering. */
#ifndef PETANYTHING_GAME_CONTRACT_V01_H
#define PETANYTHING_GAME_CONTRACT_V01_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

enum pa_result {
    PA_OK=0, PA_INVALID=-1, PA_UNSUPPORTED=-2, PA_BUSY=-3,
    PA_NO_MEMORY=-4, PA_LIMIT=-5, PA_IO=-6, PA_INCOMPATIBLE=-7
};
enum pa_action { PA_LEFT, PA_RIGHT, PA_UP, PA_DOWN,
                 PA_PRIMARY, PA_SECONDARY, PA_PAUSE, PA_ACTION_COUNT };
enum pa_event_kind { PA_ACTION_EVENT=1, PA_POINTER_DOWN, PA_POINTER_MOVE,
    PA_POINTER_UP, PA_POINTER_CANCEL, PA_INPUT_CANCEL, PA_SAVE_RESULT };
enum pa_pause_reason { PA_USER=1, PA_DIALOGUE, PA_DISCONNECT, PA_OVERLOAD,
                       PA_POWER, PA_BACKGROUND };
enum pa_pet_action { PA_PET_IDLE, PA_PET_HAPPY, PA_PET_SAD, PA_PET_JUMP };

typedef struct { int32_t x,y,w,h; } pa_rect;
/* ACTION: a=pa_action,b=0/1. POINTER: a=x,b=y,c=0.
 * CANCEL: a/b/c=0. SAVE_RESULT: a=pa_result,b=request token,c=0.
 * t_ms is a session-local monotonic timestamp, never wall clock. */
typedef struct { uint32_t kind; uint64_t t_ms; int32_t a,b,c; } pa_event;
typedef struct {
    uint32_t held; /* bit (1u << pa_action) */
    int16_t move_x,move_y; /* Q15, excludes -32768 */
    int32_t pointer_x,pointer_y;
    uint8_t pointer_down,accel_valid;
    int16_t accel_x_mg,accel_y_mg,accel_z_mg;
} pa_input;
typedef struct {
    uint32_t width,height,tick_ms,seed;
    void *scratch; size_t scratch_bytes;
} pa_start;

/* These functions enqueue effects; accepted does not mean completed.
 * ctx and this function table remain valid until stop finishes. */
typedef struct {
    void *ctx;
    int32_t (*capability)(void *ctx,const char *id); /* 1=yes,0=no */
    int32_t (*pet_react)(void *ctx,uint32_t action);
    int32_t (*sound)(void *ctx,uint32_t asset_id);
    int32_t (*request_save)(void *ctx,int32_t request_token);
    int32_t (*request_exit)(void *ctx);
} pa_host;

/* Valid only during render. Text is copied, <=63 UTF-8 bytes; no NUL needed.
 * Sprite assets are preloaded from manifest; rect sizes must be positive.
 * clear/rect/text colors are 0x00RRGGBB. pet requires pet.avatar capability. */
typedef struct {
    void *ctx;
    int32_t (*clear)(void *ctx,uint32_t rgb);
    int32_t (*rect)(void *ctx,pa_rect rect,uint32_t rgb);
    int32_t (*sprite)(void *ctx,uint32_t asset_id,pa_rect destination);
    int32_t (*text)(void *ctx,int32_t x,int32_t y,const char *utf8,
                    uint32_t length,uint32_t rgb);
    int32_t (*pet)(void *ctx,pa_rect destination);
} pa_canvas;

typedef struct {
    const char *id; /* must equal manifest ID */
    size_t state_bytes,scratch_bytes;
    int32_t (*init)(void *state,const pa_host *host,const pa_start *start);
    int32_t (*event)(void *state,const pa_event *event);
    int32_t (*update)(void *state,const pa_input *input,uint32_t dt_ms);
    int32_t (*render)(const void *state,const pa_canvas *canvas);
    void (*stop)(void *state);
    /* Optional callbacks; a NULL pause function pointer means no hook. */
    int32_t (*pause)(void *state,uint32_t reason,uint8_t paused);
    /* Return byte count >=0 or negative pa_result; <=capacity, no NUL.
     * Save payload is UTF-8 JSON object. Both callbacks must be present. */
    int32_t (*checkpoint)(const void *state,uint8_t *out,uint32_t capacity);
    int32_t (*restore)(void *state,const uint8_t *json,uint32_t length,
                       uint32_t source_save_version);
} pa_game_v01;

/* Each game exports its manifest symbol returning a static descriptor.
 * No shared-library loader is implied; the build generates a registry. */
typedef const pa_game_v01 *(*pa_game_entry_v01)(void);

#ifdef __cplusplus
}
#endif
#endif
