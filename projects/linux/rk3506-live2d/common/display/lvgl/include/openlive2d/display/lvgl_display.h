#ifndef OPENLIVE2D_DISPLAY_LVGL_DISPLAY_H
#define OPENLIVE2D_DISPLAY_LVGL_DISPLAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum OpenLive2DLVGLPixelFormat {
    OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB565 = 0,
    OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB888 = 1,
    OPENLIVE2D_LVGL_PIXEL_FORMAT_ARGB8888 = 2
} OpenLive2DLVGLPixelFormat;

typedef struct OpenLive2DLVGLDisplayConfig {
    uint16_t width;
    uint16_t height;
    uint8_t buffer_count;
    OpenLive2DLVGLPixelFormat pixel_format;
    void* lv_display;
} OpenLive2DLVGLDisplayConfig;

typedef struct OpenLive2DLVGLDisplayInfo {
    uint32_t frame_pixels;
    uint32_t bytes_per_pixel;
    uint32_t frame_bytes;
    uint32_t recommended_draw_buffer_bytes;
} OpenLive2DLVGLDisplayInfo;

int openlive2d_lvgl_display_validate(const OpenLive2DLVGLDisplayConfig* config);
OpenLive2DLVGLDisplayInfo openlive2d_lvgl_display_estimate(const OpenLive2DLVGLDisplayConfig* config);

#ifdef __cplusplus
}
#endif

#endif

