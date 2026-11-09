#include "pet_model.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "frame contract failed at line %d: %s\n", __LINE__, #condition); \
    return EXIT_FAILURE; } } while (0)

int main(void)
{
    const int expected[] = {6, 8, 8, 4, 5, 8, 6, 6, 6, 8, 8};
    int next = 0;
    for (int row = 0; row < PET_ROW_COUNT; ++row) {
        CHECK(pet_row_frame_count((pet_row_t)row) == expected[row]);
        for (int frame = 0; frame < expected[row]; ++frame) {
            CHECK(pet_row_global_frame((pet_row_t)row, frame) == next++);
            CHECK(pet_row_frame_duration_ms((pet_row_t)row, frame) > 0);
        }
        CHECK(pet_row_global_frame((pet_row_t)row, -1) == -1);
        CHECK(pet_row_global_frame((pet_row_t)row, expected[row]) == -1);
        CHECK(pet_row_frame_duration_ms((pet_row_t)row, expected[row]) == 0);
    }
    CHECK(next == PET_TOTAL_FRAMES && next == 73);
    CHECK(pet_row_frame_count((pet_row_t)-1) == 0);
    CHECK(pet_row_frame_count(PET_ROW_COUNT) == 0);
    CHECK(pet_row_frame_duration_ms(PET_ROW_IDLE, 3) == 160);
    CHECK(pet_row_frame_duration_ms(PET_ROW_DRAG_RIGHT, 0) == 120);
    CHECK(pet_row_frame_duration_ms(PET_ROW_BOOT_WELCOME, 0) == 280);
    puts("73 frames / 11 rows: indexing, bounds and tuned timings OK");
    return EXIT_SUCCESS;
}

