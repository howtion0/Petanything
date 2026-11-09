#include "openlive2d/renderers/lvgl_renderer.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    OPENLIVE2D_LVGL_MAX_DRAWABLES = 512
};

typedef struct OpenLive2DLVGLDrawItem {
    int drawable_index;
    int render_order;
} OpenLive2DLVGLDrawItem;

static uint16_t pack_rgb565_u8(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((uint16_t)(r >> 3) << 11) | ((uint16_t)(g >> 2) << 5) | (uint16_t)(b >> 3));
}

static void rgb565_to_rgb888(uint16_t pixel, uint8_t* r, uint8_t* g, uint8_t* b)
{
    uint32_t rr = (pixel >> 11) & 0x1fu;
    uint32_t gg = (pixel >> 5) & 0x3fu;
    uint32_t bb = pixel & 0x1fu;
    *r = (uint8_t)(rr * 255u / 31u);
    *g = (uint8_t)(gg * 255u / 63u);
    *b = (uint8_t)(bb * 255u / 31u);
}

static void canvas_blend_rgba_fast(
    uint16_t* canvas,
    int width,
    int height,
    int x,
    int y,
    uint8_t r,
    uint8_t g,
    uint8_t b,
    uint8_t a,
    int opacity_u8)
{
    if (x < 0 || y < 0 || x >= width || y >= height)
    {
        return;
    }

    int alpha = ((int)a * opacity_u8 + 127) / 255;
    if (alpha <= 2)
    {
        return;
    }
    if (alpha >= 255)
    {
        canvas[(size_t)y * (size_t)width + (size_t)x] = pack_rgb565_u8(r, g, b);
        return;
    }

    uint16_t* dst = &canvas[(size_t)y * (size_t)width + (size_t)x];
    int inv = 255 - alpha;
    int sr = r >> 3;
    int sg = g >> 2;
    int sb = b >> 3;
    int dr = (*dst >> 11) & 0x1f;
    int dg = (*dst >> 5) & 0x3f;
    int db = *dst & 0x1f;
    int rr = (sr * alpha + dr * inv + 127) / 255;
    int gg = (sg * alpha + dg * inv + 127) / 255;
    int bb = (sb * alpha + db * inv + 127) / 255;
    *dst = (uint16_t)((rr << 11) | (gg << 5) | bb);
}

static inline uint16_t blend_rgb565_u8_fast(uint16_t src, uint16_t dst, int alpha_u8)
{
    if (alpha_u8 <= 0)
    {
        return dst;
    }
    if (alpha_u8 >= 255)
    {
        return src;
    }

    /* Use a 0..256 weight so both RGB565 lanes can be blended without
     * expanding to RGB888. The one-bit expansion also maps 255 to 256. */
    const uint32_t alpha_256 = (uint32_t)alpha_u8 + ((uint32_t)alpha_u8 >> 7);
    const uint32_t inverse_256 = 256u - alpha_256;
    const uint32_t rb =
        (((uint32_t)(src & 0xf81fu) * alpha_256 +
             (uint32_t)(dst & 0xf81fu) * inverse_256) >> 8) &
        0xf81fu;
    const uint32_t g =
        (((uint32_t)(src & 0x07e0u) * alpha_256 +
             (uint32_t)(dst & 0x07e0u) * inverse_256) >> 8) &
        0x07e0u;
    return (uint16_t)(rb | g);
}

static inline int combine_alpha_u8(uint8_t texture_alpha, int opacity_u8)
{
    const int product = (int)texture_alpha * opacity_u8;
    /* Exact divide-by-255 for the 0..65025 product range. */
    const int rounded = product + 128;
    return (rounded + (rounded >> 8)) >> 8;
}

static inline int nearest_texel_from_q16(int32_t coordinate_q16, int maximum)
{
    if (coordinate_q16 <= 0)
    {
        return 0;
    }
    const int32_t maximum_q16 = (int32_t)maximum << 16;
    if (coordinate_q16 >= maximum_q16)
    {
        return maximum;
    }
    return (coordinate_q16 + 0x8000) >> 16;
}

static void sample_texture_fast(
    const OpenLive2DLVGLTexture* texture,
    OpenLive2DLVGLTextureFilter filter,
    float u,
    float v,
    uint8_t* r,
    uint8_t* g,
    uint8_t* b,
    uint8_t* a)
{
    if (u <= 0.0f) u = 0.0f;
    else if (u >= 1.0f) u = 1.0f;
    if (v <= 0.0f) v = 0.0f;
    else if (v >= 1.0f) v = 1.0f;

    float fx = u * (float)(texture->width - 1);
    float fy = (1.0f - v) * (float)(texture->height - 1);

    if (filter == OPENLIVE2D_LVGL_TEXTURE_FILTER_NEAREST)
    {
        int x = (int)(fx + 0.5f);
        int y = (int)(fy + 0.5f);
        size_t index = (size_t)y * (size_t)texture->width + (size_t)x;
        if (texture->format == OPENLIVE2D_LVGL_TEXTURE_RGB565_A8)
        {
            rgb565_to_rgb888(texture->rgb565[index], r, g, b);
            *a = texture->a8[index];
        }
        else
        {
            const uint8_t* p = &texture->rgba8888[index * 4u];
            *r = p[0];
            *g = p[1];
            *b = p[2];
            *a = p[3];
        }
        return;
    }

    int x0 = (int)fx;
    int y0 = (int)fy;
    int x1 = x0 + 1;
    int y1 = y0 + 1;
    if (x1 >= texture->width) x1 = texture->width - 1;
    if (y1 >= texture->height) y1 = texture->height - 1;

    int tx = (int)((fx - (float)x0) * 256.0f);
    int ty = (int)((fy - (float)y0) * 256.0f);
    size_t i00 = (size_t)y0 * (size_t)texture->width + (size_t)x0;
    size_t i10 = (size_t)y0 * (size_t)texture->width + (size_t)x1;
    size_t i01 = (size_t)y1 * (size_t)texture->width + (size_t)x0;
    size_t i11 = (size_t)y1 * (size_t)texture->width + (size_t)x1;

    int wx00 = (256 - tx) * (256 - ty);
    int wx10 = tx * (256 - ty);
    int wx01 = (256 - tx) * ty;
    int wx11 = tx * ty;
    if (texture->format == OPENLIVE2D_LVGL_TEXTURE_RGB565_A8)
    {
        uint16_t c00 = texture->rgb565[i00];
        uint16_t c10 = texture->rgb565[i10];
        uint16_t c01 = texture->rgb565[i01];
        uint16_t c11 = texture->rgb565[i11];
        int r00 = (c00 >> 11) & 0x1f;
        int r10 = (c10 >> 11) & 0x1f;
        int r01 = (c01 >> 11) & 0x1f;
        int r11 = (c11 >> 11) & 0x1f;
        int g00 = (c00 >> 5) & 0x3f;
        int g10 = (c10 >> 5) & 0x3f;
        int g01 = (c01 >> 5) & 0x3f;
        int g11 = (c11 >> 5) & 0x3f;
        int b00 = c00 & 0x1f;
        int b10 = c10 & 0x1f;
        int b01 = c01 & 0x1f;
        int b11 = c11 & 0x1f;
        int rr = (r00 * wx00 + r10 * wx10 + r01 * wx01 + r11 * wx11 + 32768) >> 16;
        int gg = (g00 * wx00 + g10 * wx10 + g01 * wx01 + g11 * wx11 + 32768) >> 16;
        int bb = (b00 * wx00 + b10 * wx10 + b01 * wx01 + b11 * wx11 + 32768) >> 16;
        *r = (uint8_t)(rr * 255 / 31);
        *g = (uint8_t)(gg * 255 / 63);
        *b = (uint8_t)(bb * 255 / 31);
        *a = (uint8_t)((texture->a8[i00] * wx00 + texture->a8[i10] * wx10 +
            texture->a8[i01] * wx01 + texture->a8[i11] * wx11 + 32768) >> 16);
    }
    else
    {
        const uint8_t* p00 = &texture->rgba8888[i00 * 4u];
        const uint8_t* p10 = &texture->rgba8888[i10 * 4u];
        const uint8_t* p01 = &texture->rgba8888[i01 * 4u];
        const uint8_t* p11 = &texture->rgba8888[i11 * 4u];
        *r = (uint8_t)((p00[0] * wx00 + p10[0] * wx10 + p01[0] * wx01 + p11[0] * wx11 + 32768) >> 16);
        *g = (uint8_t)((p00[1] * wx00 + p10[1] * wx10 + p01[1] * wx01 + p11[1] * wx11 + 32768) >> 16);
        *b = (uint8_t)((p00[2] * wx00 + p10[2] * wx10 + p01[2] * wx01 + p11[2] * wx11 + 32768) >> 16);
        *a = (uint8_t)((p00[3] * wx00 + p10[3] * wx10 + p01[3] * wx01 + p11[3] * wx11 + 32768) >> 16);
    }
}

static float edge_function(float ax, float ay, float bx, float by, float px, float py)
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

static void draw_textured_triangle(
    uint16_t* canvas,
    int canvas_width,
    int canvas_height,
    int clip_x_start,
    int clip_x_end,
    int clip_y_start,
    int clip_y_end,
    const OpenLive2DLVGLTexture* texture,
    OpenLive2DLVGLTextureFilter filter,
    float ax, float ay, float au, float av,
    float bx, float by, float bu, float bv,
    float cx, float cy, float cu, float cv,
    float opacity)
{
    float area = edge_function(ax, ay, bx, by, cx, cy);
    if (fabsf(area) < 0.0001f)
    {
        return;
    }
    float sign = area < 0.0f ? -1.0f : 1.0f;
    area *= sign;
    float inv_area = 1.0f / area;

    int min_x = (int)floorf(fminf(ax, fminf(bx, cx)));
    int max_x = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
    int min_y = (int)floorf(fminf(ay, fminf(by, cy)));
    int max_y = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= canvas_width) max_x = canvas_width - 1;
    if (max_y >= canvas_height) max_y = canvas_height - 1;
    if (clip_x_start < 0) clip_x_start = 0;
    if (clip_x_end > canvas_width) clip_x_end = canvas_width;
    if (clip_y_start < 0) clip_y_start = 0;
    if (clip_y_end > canvas_height) clip_y_end = canvas_height;
    if (min_x < clip_x_start) min_x = clip_x_start;
    if (max_x >= clip_x_end) max_x = clip_x_end - 1;
    if (min_y < clip_y_start) min_y = clip_y_start;
    if (max_y >= clip_y_end) max_y = clip_y_end - 1;
    if (min_x > max_x || min_y > max_y)
    {
        return;
    }

    int opacity_u8 = (int)(opacity * 255.0f + 0.5f);
    if (opacity_u8 <= 2)
    {
        return;
    }
    if (opacity_u8 > 255)
    {
        opacity_u8 = 255;
    }

    float e0_dx = (cy - by) * sign;
    float e0_dy = (bx - cx) * sign;
    float e1_dx = (ay - cy) * sign;
    float e1_dy = (cx - ax) * sign;
    float e2_dx = (by - ay) * sign;
    float e2_dy = (ax - bx) * sign;

    float start_x = (float)min_x + 0.5f;
    float start_y = (float)min_y + 0.5f;
    float row_e0 = edge_function(bx, by, cx, cy, start_x, start_y) * sign;
    float row_e1 = edge_function(cx, cy, ax, ay, start_x, start_y) * sign;
    float row_e2 = edge_function(ax, ay, bx, by, start_x, start_y) * sign;

    const int native_rgb565_nearest =
        filter == OPENLIVE2D_LVGL_TEXTURE_FILTER_NEAREST &&
        texture->format == OPENLIVE2D_LVGL_TEXTURE_RGB565_A8;
    int32_t row_tex_x_q16 = 0;
    int32_t row_tex_y_q16 = 0;
    int32_t tex_x_dx_q16 = 0;
    int32_t tex_y_dx_q16 = 0;
    int32_t tex_x_dy_q16 = 0;
    int32_t tex_y_dy_q16 = 0;
    if (native_rgb565_nearest)
    {
        const float tex_x_scale = (float)(texture->width - 1) * 65536.0f;
        const float tex_y_scale = (float)(texture->height - 1) * 65536.0f;
        const float start_u = (row_e0 * au + row_e1 * bu + row_e2 * cu) * inv_area;
        const float start_v = (row_e0 * av + row_e1 * bv + row_e2 * cv) * inv_area;
        const float du_dx = (e0_dx * au + e1_dx * bu + e2_dx * cu) * inv_area;
        const float dv_dx = (e0_dx * av + e1_dx * bv + e2_dx * cv) * inv_area;
        const float du_dy = (e0_dy * au + e1_dy * bu + e2_dy * cu) * inv_area;
        const float dv_dy = (e0_dy * av + e1_dy * bv + e2_dy * cv) * inv_area;
        row_tex_x_q16 = (int32_t)(start_u * tex_x_scale);
        row_tex_y_q16 = (int32_t)((1.0f - start_v) * tex_y_scale);
        tex_x_dx_q16 = (int32_t)(du_dx * tex_x_scale);
        tex_y_dx_q16 = (int32_t)(-dv_dx * tex_y_scale);
        tex_x_dy_q16 = (int32_t)(du_dy * tex_x_scale);
        tex_y_dy_q16 = (int32_t)(-dv_dy * tex_y_scale);
    }

    for (int y = min_y; y <= max_y; ++y)
    {
        float e0 = row_e0;
        float e1 = row_e1;
        float e2 = row_e2;
        int32_t tex_x_q16 = row_tex_x_q16;
        int32_t tex_y_q16 = row_tex_y_q16;
        uint16_t* canvas_pixel =
            &canvas[(size_t)y * (size_t)canvas_width + (size_t)min_x];
        for (int x = min_x; x <= max_x; ++x)
        {
            if (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f)
            {
                if (native_rgb565_nearest)
                {
                    const int texture_x = nearest_texel_from_q16(tex_x_q16, texture->width - 1);
                    const int texture_y = nearest_texel_from_q16(tex_y_q16, texture->height - 1);
                    const size_t texture_index =
                        (size_t)texture_y * (size_t)texture->width + (size_t)texture_x;
                    uint16_t source_rgb565;
                    uint8_t source_alpha;
                    if (texture->rgb565a8)
                    {
                        const uint32_t packed = texture->rgb565a8[texture_index];
                        source_rgb565 = (uint16_t)packed;
                        source_alpha = (uint8_t)(packed >> 16);
                    }
                    else
                    {
                        source_rgb565 = texture->rgb565[texture_index];
                        source_alpha = texture->a8[texture_index];
                    }
                    const int alpha = combine_alpha_u8(source_alpha, opacity_u8);
                    if (alpha > 2)
                    {
                        *canvas_pixel = blend_rgb565_u8_fast(
                            source_rgb565, *canvas_pixel, alpha);
                    }
                }
                else
                {
                    float w0 = e0 * inv_area;
                    float w1 = e1 * inv_area;
                    float w2 = e2 * inv_area;
                    float u = w0 * au + w1 * bu + w2 * cu;
                    float v = w0 * av + w1 * bv + w2 * cv;

                    uint8_t r;
                    uint8_t g;
                    uint8_t b;
                    uint8_t a;
                    sample_texture_fast(texture, filter, u, v, &r, &g, &b, &a);
                    canvas_blend_rgba_fast(canvas, canvas_width, canvas_height, x, y, r, g, b, a, opacity_u8);
                }
            }
            e0 += e0_dx;
            e1 += e1_dx;
            e2 += e2_dx;
            tex_x_q16 += tex_x_dx_q16;
            tex_y_q16 += tex_y_dx_q16;
            ++canvas_pixel;
        }
        row_e0 += e0_dy;
        row_e1 += e1_dy;
        row_e2 += e2_dy;
        row_tex_x_q16 += tex_x_dy_q16;
        row_tex_y_q16 += tex_y_dy_q16;
    }
}

static uint16_t blend_rgb565(uint16_t src, uint16_t dst, float alpha)
{
    int a = (int)(alpha * 255.0f + 0.5f);
    if (a <= 0) return dst;
    if (a >= 255) return src;

    int inv = 255 - a;
    int sr = (src >> 11) & 0x1f;
    int sg = (src >> 5) & 0x3f;
    int sb = src & 0x1f;
    int dr = (dst >> 11) & 0x1f;
    int dg = (dst >> 5) & 0x3f;
    int db = dst & 0x1f;
    int rr = (sr * a + dr * inv + 127) / 255;
    int gg = (sg * a + dg * inv + 127) / 255;
    int bb = (sb * a + db * inv + 127) / 255;
    return (uint16_t)((rr << 11) | (gg << 5) | bb);
}

static void smooth_background_edges(uint16_t* canvas, uint16_t* scratch, int width, int height, uint16_t bg)
{
    size_t canvas_bytes = (size_t)width * (size_t)height * sizeof(canvas[0]);
    memcpy(scratch, canvas, canvas_bytes);

    for (int y = 1; y < height - 1; ++y)
    {
        size_t row = (size_t)y * (size_t)width;
        for (int x = 1; x < width - 1; ++x)
        {
            size_t index = row + (size_t)x;
            uint16_t current = canvas[index];
            if (current == bg)
            {
                continue;
            }

            int bg_neighbors =
                (canvas[index - 1] == bg) +
                (canvas[index + 1] == bg) +
                (canvas[index - (size_t)width] == bg) +
                (canvas[index + (size_t)width] == bg);
            if (bg_neighbors > 0)
            {
                float keep = bg_neighbors >= 2 ? 0.68f : 0.78f;
                scratch[index] = blend_rgb565(current, bg, keep);
            }
        }
    }

    memcpy(canvas, scratch, canvas_bytes);
}

static void apply_round_mask(uint16_t* canvas, int width, int height, uint16_t bg)
{
    float cx = ((float)width - 1.0f) * 0.5f;
    float cy = ((float)height - 1.0f) * 0.5f;
    float radius = (float)(width < height ? width : height) * 0.5f;
    float radius_sq = radius * radius;

    for (int y = 0; y < height; ++y)
    {
        float dy = (float)y - cy;
        for (int x = 0; x < width; ++x)
        {
            float dx = (float)x - cx;
            if (dx * dx + dy * dy > radius_sq)
            {
                canvas[(size_t)y * (size_t)width + (size_t)x] = bg;
            }
        }
    }
}

static int compare_draw_items(const void* left, const void* right)
{
    const OpenLive2DLVGLDrawItem* a = (const OpenLive2DLVGLDrawItem*)left;
    const OpenLive2DLVGLDrawItem* b = (const OpenLive2DLVGLDrawItem*)right;
    if (a->render_order < b->render_order) return -1;
    if (a->render_order > b->render_order) return 1;
    return a->drawable_index - b->drawable_index;
}

int openlive2d_lvgl_renderer_validate_profile(const OpenLive2DLVGLRendererProfile* profile)
{
    if (!profile)
    {
        return 0;
    }
    if (profile->texture_max_edge == 0 || profile->canvas_width == 0 || profile->canvas_height == 0)
    {
        return 0;
    }
    if (profile->bytes_per_pixel == 0)
    {
        return 0;
    }
    return 1;
}

OpenLive2DLVGLRendererEstimate openlive2d_lvgl_renderer_estimate(const OpenLive2DLVGLRendererProfile* profile)
{
    OpenLive2DLVGLRendererEstimate estimate = {0, 0, 0, 0};

    if (!openlive2d_lvgl_renderer_validate_profile(profile))
    {
        return estimate;
    }

    estimate.texture_bytes_rgba8888 =
        (uint32_t)profile->texture_max_edge * (uint32_t)profile->texture_max_edge * 4u;
    estimate.canvas_bytes =
        (uint32_t)profile->canvas_width * (uint32_t)profile->canvas_height * (uint32_t)profile->bytes_per_pixel;
    estimate.mask_bytes =
        (uint32_t)profile->canvas_width * (uint32_t)profile->canvas_height * (uint32_t)profile->mask_buffer_count;
    estimate.working_bytes = estimate.texture_bytes_rgba8888 + estimate.canvas_bytes + estimate.mask_bytes;
    return estimate;
}

int openlive2d_lvgl_renderer_draw_model_rgb565(
    csmModel* model,
    const OpenLive2DLVGLTexture* texture,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    uint16_t* scratch_rgb565)
{
    if (!openlive2d_lvgl_renderer_draw_model_rgb565_rows(
            model, texture, options, canvas_rgb565, 0, options ? options->canvas_height : 0))
    {
        return 0;
    }
    return openlive2d_lvgl_renderer_finish_rgb565(options, canvas_rgb565, scratch_rgb565);
}

int openlive2d_lvgl_renderer_draw_model_rgb565_rows(
    csmModel* model,
    const OpenLive2DLVGLTexture* texture,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int row_start,
    int row_end)
{
    return openlive2d_lvgl_renderer_draw_model_rgb565_rect(
        model,
        texture,
        options,
        canvas_rgb565,
        0,
        row_start,
        options ? options->canvas_width : 0,
        row_end);
}

int openlive2d_lvgl_renderer_draw_model_rgb565_rect(
    csmModel* model,
    const OpenLive2DLVGLTexture* texture,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int x_start,
    int y_start,
    int x_end,
    int y_end)
{
    return openlive2d_lvgl_renderer_draw_model_rgb565_rect_multi(
        model, texture, 1, options, canvas_rgb565,
        x_start, y_start, x_end, y_end);
}

int openlive2d_lvgl_renderer_draw_model_rgb565_rect_multi(
    csmModel* model,
    const OpenLive2DLVGLTexture* textures,
    int texture_count,
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    int x_start,
    int y_start,
    int x_end,
    int y_end)
{
    if (!model || !textures || texture_count <= 0 || !options || !canvas_rgb565)
    {
        return 0;
    }
    if (options->canvas_width <= 0 || options->canvas_height <= 0)
    {
        return 0;
    }
    for (int texture_index = 0; texture_index < texture_count; ++texture_index)
    {
        const OpenLive2DLVGLTexture* texture = &textures[texture_index];
        if (texture->width <= 0 || texture->height <= 0)
        {
            return 0;
        }
        if (texture->format == OPENLIVE2D_LVGL_TEXTURE_RGB565_A8)
        {
            const int packed_nearest_available =
                options->texture_filter == OPENLIVE2D_LVGL_TEXTURE_FILTER_NEAREST && texture->rgb565a8;
            if ((!texture->rgb565 || !texture->a8) && !packed_nearest_available)
            {
                return 0;
            }
        }
        else if (!texture->rgba8888)
        {
            return 0;
        }
    }
    if (x_start < 0)
    {
        x_start = 0;
    }
    if (y_start < 0)
    {
        y_start = 0;
    }
    if (x_end > options->canvas_width)
    {
        x_end = options->canvas_width;
    }
    if (y_end > options->canvas_height)
    {
        y_end = options->canvas_height;
    }
    if (x_start >= x_end || y_start >= y_end)
    {
        return 1;
    }

    if (options->background_rgb565_pixels)
    {
        const size_t row_pixels = (size_t)(x_end - x_start);
        for (int y = y_start; y < y_end; ++y)
        {
            uint16_t* dst = &canvas_rgb565[(size_t)y * (size_t)options->canvas_width + (size_t)x_start];
            const uint16_t* src =
                &options->background_rgb565_pixels[(size_t)y * (size_t)options->canvas_width + (size_t)x_start];
            memcpy(dst, src, row_pixels * sizeof(uint16_t));
        }
    }
    else
    {
        for (int y = y_start; y < y_end; ++y)
        {
            uint16_t* row = &canvas_rgb565[(size_t)y * (size_t)options->canvas_width];
            for (int x = x_start; x < x_end; ++x)
            {
                row[x] = options->background_rgb565;
            }
        }
    }

    int drawable_count = csmGetDrawableCount(model);
    if (drawable_count > OPENLIVE2D_LVGL_MAX_DRAWABLES) return 0;
    const int* vertex_counts = csmGetDrawableVertexCounts(model);
    const csmVector2** vertices = csmGetDrawableVertexPositions(model);
    const csmVector2** uvs = csmGetDrawableVertexUvs(model);
    const int* index_counts = csmGetDrawableIndexCounts(model);
    const unsigned short** indices = csmGetDrawableIndices(model);
    const float* opacities = csmGetDrawableOpacities(model);
    const int* render_orders = csmGetRenderOrders(model);
    const int* texture_indices = csmGetDrawableTextureIndices(model);
    for (int d=0; d<drawable_count; ++d) if (opacities[d] > 0.01f && texture_indices[d] >= texture_count) return 0;
    OpenLive2DLVGLDrawItem draw_items[OPENLIVE2D_LVGL_MAX_DRAWABLES];
    int draw_item_count = 0;

    float min_x = FLT_MAX;
    float min_y = FLT_MAX;
    float max_x = -FLT_MAX;
    float max_y = -FLT_MAX;
    for (int d = 0; d < drawable_count; ++d)
    {
        if (opacities[d] <= 0.01f || texture_indices[d] < 0 || texture_indices[d] >= texture_count)
        {
            continue;
        }
        if (draw_item_count < OPENLIVE2D_LVGL_MAX_DRAWABLES)
        {
            draw_items[draw_item_count].drawable_index = d;
            draw_items[draw_item_count].render_order = render_orders[d];
            ++draw_item_count;
        }
        for (int v = 0; v < vertex_counts[d]; ++v)
        {
            float x = vertices[d][v].X;
            float y = vertices[d][v].Y;
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
        }
    }

    if (min_x >= max_x || min_y >= max_y)
    {
        return 1;
    }
    qsort(draw_items, (size_t)draw_item_count, sizeof(draw_items[0]), compare_draw_items);

    float sx = (float)(options->canvas_width - 28) / (max_x - min_x);
    float sy = (float)(options->canvas_height - 28) / (max_y - min_y);
    float scale = sx < sy ? sx : sy;
    float view_scale = options->view_scale > 0.0f ? options->view_scale : 1.0f;
    float view_center_x = options->view_center_x;
    float view_center_y = options->view_center_y;
    if (view_center_x <= 0.0f)
    {
        view_center_x = 0.5f;
    }
    if (view_center_y <= 0.0f)
    {
        view_center_y = 0.5f;
    }
    scale *= view_scale;
    float center_x = min_x + (max_x - min_x) * view_center_x;
    float center_y = min_y + (max_y - min_y) * view_center_y;
    const float half_canvas_model_w = options->canvas_width * 0.5f / scale;
    const float min_center_x = max_x - half_canvas_model_w;
    const float max_center_x = min_x + half_canvas_model_w;
    if (min_center_x <= max_center_x)
    {
        if (center_x < min_center_x)
        {
            center_x = min_center_x;
        }
        else if (center_x > max_center_x)
        {
            center_x = max_center_x;
        }
    }

    for (int item_index = 0; item_index < draw_item_count; ++item_index)
    {
        int d = draw_items[item_index].drawable_index;
        if (opacities[d] <= 0.01f || texture_indices[d] < 0 || texture_indices[d] >= texture_count)
        {
            continue;
        }
        const OpenLive2DLVGLTexture* texture = &textures[texture_indices[d]];
        for (int i = 0; i + 2 < index_counts[d]; i += 3)
        {
            unsigned short ia = indices[d][i];
            unsigned short ib = indices[d][i + 1];
            unsigned short ic = indices[d][i + 2];
            if (ia >= vertex_counts[d] || ib >= vertex_counts[d] || ic >= vertex_counts[d])
            {
                continue;
            }

            float ax = (vertices[d][ia].X - center_x) * scale + options->canvas_width * 0.5f;
            float ay = options->canvas_height * 0.5f - (vertices[d][ia].Y - center_y) * scale;
            float bx = (vertices[d][ib].X - center_x) * scale + options->canvas_width * 0.5f;
            float by = options->canvas_height * 0.5f - (vertices[d][ib].Y - center_y) * scale;
            float cx = (vertices[d][ic].X - center_x) * scale + options->canvas_width * 0.5f;
            float cy = options->canvas_height * 0.5f - (vertices[d][ic].Y - center_y) * scale;

            draw_textured_triangle(
                canvas_rgb565,
                options->canvas_width,
                options->canvas_height,
                x_start,
                x_end,
                y_start,
                y_end,
                texture,
                options->texture_filter,
                ax, ay, uvs[d][ia].X, uvs[d][ia].Y,
                bx, by, uvs[d][ib].X, uvs[d][ib].Y,
                cx, cy, uvs[d][ic].X, uvs[d][ic].Y,
                opacities[d]);
        }
    }

    return 1;
}

int openlive2d_lvgl_renderer_finish_rgb565(
    const OpenLive2DLVGLDrawOptions* options,
    uint16_t* canvas_rgb565,
    uint16_t* scratch_rgb565)
{
    if (!options || !canvas_rgb565)
    {
        return 0;
    }
    if (options->canvas_width <= 0 || options->canvas_height <= 0)
    {
        return 0;
    }
    if (options->edge_aa == OPENLIVE2D_LVGL_EDGE_AA_SMOOTH && !scratch_rgb565)
    {
        return 0;
    }
    if (options->edge_aa == OPENLIVE2D_LVGL_EDGE_AA_SMOOTH)
    {
        smooth_background_edges(canvas_rgb565, scratch_rgb565, options->canvas_width, options->canvas_height,
            options->background_rgb565);
    }
    if (options->round_mask_enabled)
    {
        apply_round_mask(canvas_rgb565, options->canvas_width, options->canvas_height, options->background_rgb565);
    }
    return 1;
}
