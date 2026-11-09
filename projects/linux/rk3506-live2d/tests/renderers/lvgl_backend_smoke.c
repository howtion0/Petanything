#include "openlive2d/display/lvgl_display.h"
#include "openlive2d/renderers/lvgl_renderer.h"

int main(void)
{
    OpenLive2DLVGLDisplayConfig display = {
        480,
        272,
        2,
        OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB565,
        0
    };
    OpenLive2DLVGLDisplayInfo display_info = openlive2d_lvgl_display_estimate(&display);

    OpenLive2DLVGLRendererProfile renderer = {
        1024,
        480,
        272,
        2,
        1
    };
    OpenLive2DLVGLRendererEstimate renderer_info = openlive2d_lvgl_renderer_estimate(&renderer);

    if (display_info.frame_bytes != 261120u)
    {
        return 1;
    }
    if (display_info.recommended_draw_buffer_bytes != 522240u)
    {
        return 2;
    }
    if (renderer_info.texture_bytes_rgba8888 != 4194304u)
    {
        return 3;
    }
    if (renderer_info.working_bytes == 0u)
    {
        return 4;
    }
    return 0;
}

