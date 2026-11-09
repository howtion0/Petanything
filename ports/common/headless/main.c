#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "openlive2d/display/lvgl_display.h"

static uint32_t g_flush_count;

static void flush_cb(lv_display_t* display, const lv_area_t* area, uint8_t* px_map)
{
    (void)area;
    (void)px_map;
    ++g_flush_count;
    lv_display_flush_ready(display);
}

int main(void)
{
    enum { width = 160, height = 96 };
    static uint8_t draw_buffer[width * height * 2];

    OpenLive2DLVGLDisplayConfig config = {
        width,
        height,
        1,
        OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB565,
        0
    };
    OpenLive2DLVGLDisplayInfo info = openlive2d_lvgl_display_estimate(&config);
    if (info.frame_bytes != sizeof(draw_buffer))
    {
        return 1;
    }

    lv_init();

    lv_display_t* display = lv_display_create(width, height);
    if (!display)
    {
        return 2;
    }
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, draw_buffer, NULL, sizeof(draw_buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush_cb);
    config.lv_display = display;

    lv_obj_t* label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "OpenLive2D LVGL");
    lv_obj_center(label);

    lv_obj_invalidate(lv_screen_active());
    for (int i = 0; i < 8; ++i)
    {
        lv_timer_handler();
        lv_tick_inc(16);
    }

    printf("lvgl_headless_flush_count %u\n", g_flush_count);
    printf("lvgl_headless_frame_bytes %u\n", info.frame_bytes);
    return g_flush_count > 0 ? 0 : 3;
}

