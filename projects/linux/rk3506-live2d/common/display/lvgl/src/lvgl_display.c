#include "openlive2d/display/lvgl_display.h"

static uint32_t bytes_per_pixel(OpenLive2DLVGLPixelFormat format)
{
    switch (format)
    {
    case OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB565:
        return 2;
    case OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB888:
        return 3;
    case OPENLIVE2D_LVGL_PIXEL_FORMAT_ARGB8888:
        return 4;
    default:
        return 0;
    }
}

int openlive2d_lvgl_display_validate(const OpenLive2DLVGLDisplayConfig* config)
{
    if (!config)
    {
        return 0;
    }
    if (config->width == 0 || config->height == 0 || config->buffer_count == 0)
    {
        return 0;
    }
    return bytes_per_pixel(config->pixel_format) != 0;
}

OpenLive2DLVGLDisplayInfo openlive2d_lvgl_display_estimate(const OpenLive2DLVGLDisplayConfig* config)
{
    OpenLive2DLVGLDisplayInfo info = {0, 0, 0, 0};

    if (!openlive2d_lvgl_display_validate(config))
    {
        return info;
    }

    info.frame_pixels = (uint32_t)config->width * (uint32_t)config->height;
    info.bytes_per_pixel = bytes_per_pixel(config->pixel_format);
    info.frame_bytes = info.frame_pixels * info.bytes_per_pixel;
    info.recommended_draw_buffer_bytes = info.frame_bytes * (uint32_t)config->buffer_count;
    return info;
}

