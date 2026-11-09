#ifndef OPENLIVE2D_RENDERERS_LVGL_RENDERER_H
#define OPENLIVE2D_RENDERERS_LVGL_RENDERER_H

#include <stdint.h>
#include <stddef.h>

#include "Live2DCubismCore.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OpenLive2DLVGLRendererProfile {
    uint16_t texture_max_edge;
    uint16_t canvas_width;
    uint16_t canvas_height;
    uint8_t bytes_per_pixel;
    uint8_t mask_buffer_count;
} OpenLive2DLVGLRendererProfile;

typedef struct OpenLive2DLVGLRendererEstimate {
    uint32_t texture_bytes_rgba8888;
    uint32_t canvas_bytes;
    uint32_t mask_bytes;
    uint32_t working_bytes;
} OpenLive2DLVGLRendererEstimate;

typedef enum OpenLive2DLVGLTextureFormat {
    OPENLIVE2D_LVGL_TEXTURE_RGBA8888 = 0,
    OPENLIVE2D_LVGL_TEXTURE_RGB565_A8 = 1
} OpenLive2DLVGLTextureFormat;

typedef enum OpenLive2DLVGLTextureFilter {
    OPENLIVE2D_LVGL_TEXTURE_FILTER_NEAREST = 0,
    OPENLIVE2D_LVGL_TEXTURE_FILTER_BILINEAR = 1
} OpenLive2DLVGLTextureFilter;

typedef enum OpenLive2DLVGLEdgeAA {
    OPENLIVE2D_LVGL_EDGE_AA_NONE = 0,
    OPENLIVE2D_LVGL_EDGE_AA_SMOOTH = 1
} OpenLive2DLVGLEdgeAA;

typedef struct OpenLive2DLVGLTexture {
    const uint8_t* rgba8888;
    const uint16_t* rgb565;
    const uint8_t* a8;
    int width;
    int height;
    OpenLive2DLVGLTextureFormat format;
} OpenLive2DLVGLTexture;

typedef struct OpenLive2DLVGLDrawOptions {
    int canvas_width;
    int canvas_height;
    uint16_t background_rgb565;
    const uint16_t* background_rgb565_pixels;
    OpenLive2DLVGLTextureFilter texture_filter;
    OpenLive2DLVGLEdgeAA edge_aa;
    int round_mask_enabled;
    float view_scale;
    float view_center_x;
    float view_center_y;
} OpenLive2DLVGLDrawOptions;

int openlive2d_lvgl_renderer_validate_profile(const OpenLive2DLVGLRendererProfile* profile);
OpenLive2DLVGLRendererEstimate openlive2d_lvgl_renderer_estimate(const OpenLive2DLVGLRendererProfile* profile);
int openlive2d_lvgl_renderer_draw_model_rgb565(
    csmModel* model,
    const OpenLive2DLVGLTexture* texture,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    uint16_t* scratch_rgb565);
int openlive2d_lvgl_renderer_draw_model_rgb565_multi(
    csmModel* model,
    const OpenLive2DLVGLTexture* textures,
    int texture_count,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    uint16_t* scratch_rgb565);
int openlive2d_lvgl_renderer_draw_model_rgb565_rows(
    csmModel* model,
    const OpenLive2DLVGLTexture* texture,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int row_start,
    int row_end);
int openlive2d_lvgl_renderer_draw_model_rgb565_rows_multi(
    csmModel* model,
    const OpenLive2DLVGLTexture* textures,
    int texture_count,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int row_start,
    int row_end);
int openlive2d_lvgl_renderer_draw_model_rgb565_rect(
    csmModel* model,
    const OpenLive2DLVGLTexture* texture,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int x_start,
    int y_start,
    int x_end,
    int y_end);
int openlive2d_lvgl_renderer_draw_model_rgb565_rect_multi(
    csmModel* model,
    const OpenLive2DLVGLTexture* textures,
    int texture_count,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int x_start,
    int y_start,
    int x_end,
    int y_end);
int openlive2d_lvgl_renderer_finish_rgb565(
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    uint16_t* scratch_rgb565);

#ifdef __cplusplus
}
#endif

#endif
