#define main original_smoke_main
#include "runtime_smoke.c"
#undef main

static void save_frame(const char* name, const uint16_t* frame) {
    FILE* out = fopen(name, "wb");
    assert(out);
    fprintf(out, "P6\n448 368\n255\n");
    for (size_t i = 0; i < ATRI_FRAME_PIXELS; ++i) {
        unsigned char rgb[] = {(frame[i] >> 11) * 255 / 31,
                               ((frame[i] >> 5) & 63) * 255 / 63,
                               (frame[i] & 31) * 255 / 31};
        fwrite(rgb, 1, 3, out);
    }
    fclose(out);
}

int main(void) {
    AtriRuntime* runtime = atri_runtime_create();
    assert(runtime);
    uint16_t* frame = malloc(ATRI_FRAME_PIXELS * 2);
    assert(frame);
    assert(atri_runtime_render(runtime, frame, NULL, true, 0));
    save_frame(".local/preview/klee-closed.ppm", frame);
    assert(atri_runtime_render(runtime, frame, NULL, true, 1));
    save_frame(".local/preview/klee-open.ppm", frame);
    AtriInput input = {.touch = {.x = 224, .y = 184}};
    for (unsigned i = 0; i < 14; ++i) {
        input.touch.pressed = false;
        now_us += 20000000;
        assert(atri_runtime_render(runtime, frame, &input, true, 0));
        input.touch.pressed = true;
        assert(atri_runtime_render(runtime, frame, &input, true, 0));
        now_us += 1500000;
        assert(atri_runtime_render(runtime, frame, &input, true, 0));
        assert(tap_actions == i + 1);
        now_us += 1000000;
        assert(atri_runtime_render(runtime, frame, &input, true, 0));
        char path[128];
        snprintf(path, sizeof(path), ".local/preview/klee-motion-%02u.ppm", i);
        save_frame(path, frame);
    }
    free(frame);
    atri_runtime_destroy(runtime);
    assert(allocations == 0);
    puts("Klee render and cleanup passed");
    return 0;
}
