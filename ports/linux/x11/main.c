#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <float.h>
#include <math.h>
#include <ctype.h>

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "lvgl.h"
#include "Live2DCubismCore.h"
#include "openlive2d/display/lvgl_display.h"
#include "openlive2d/renderers/lvgl_renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

enum {
    WINDOW_WIDTH = 1280,
    WINDOW_HEIGHT = 720,
    MODEL_CANVAS_WIDTH = 840,
    MODEL_CANVAS_HEIGHT = 520
};

enum {
    DEFAULT_MODEL_UPDATE_MS = 33,
    MAX_DRAWABLES = 512,
    MAX_CUSTOM_ACTION_TRACKS = 128,
    MAX_CUSTOM_ACTION_KEYS = 2048,
    MAX_MODEL_TEXTURES = 8
};

typedef struct X11DisplayState {
    Display* display;
    Window window;
    GC gc;
    Atom wm_delete;
    XImage* image;
    uint32_t* pixels;
    int width;
    int height;
    uint32_t flush_count;
    int close_requested;
    int mapped;
    int pointer_x;
    int pointer_y;
    int pointer_down;
    int pointer_physical_down;
    uint32_t pointer_down_until_ms;
    uint32_t pointer_click_count;
} X11DisplayState;

static X11DisplayState g_x11;
static uint8_t g_draw_buffer[WINDOW_WIDTH * WINDOW_HEIGHT * 2];
static uint16_t g_model_canvas_buffer[MODEL_CANVAS_WIDTH * MODEL_CANVAS_HEIGHT];
static uint16_t g_edge_smooth_buffer[MODEL_CANVAS_WIDTH * MODEL_CANVAS_HEIGHT];

typedef struct Live2DModel {
    void* moc_buffer;
    void* model_buffer;
    size_t moc_size;
    csmMoc* moc;
    csmModel* model;
    unsigned char* texture_rgba[MAX_MODEL_TEXTURES];
    uint16_t* texture_rgb565[MAX_MODEL_TEXTURES];
    uint8_t* texture_a8[MAX_MODEL_TEXTURES];
    int texture_width[MAX_MODEL_TEXTURES];
    int texture_height[MAX_MODEL_TEXTURES];
    int texture_uses_rgb565a8[MAX_MODEL_TEXTURES];
    int texture_count;
    char model_name[128];
    char moc_path[512];
    char texture_path[MAX_MODEL_TEXTURES][512];
    char texture_rgb565_path[MAX_MODEL_TEXTURES][512];
    char texture_a8_path[MAX_MODEL_TEXTURES][512];
} Live2DModel;

typedef enum Live2DAction {
    LIVE2D_ACTION_IDLE = 0,
    LIVE2D_ACTION_TALK = 1,
    LIVE2D_ACTION_WAVE = 2
} Live2DAction;

typedef enum TextureFilter {
    TEXTURE_FILTER_NEAREST = 0,
    TEXTURE_FILTER_BILINEAR = 1
} TextureFilter;

typedef enum EdgeAA {
    EDGE_AA_NONE = 0,
    EDGE_AA_EDGE_SMOOTH = 1
} EdgeAA;

typedef struct DrawableDrawItem {
    int drawable_index;
    int render_order;
} DrawableDrawItem;

typedef struct RuntimeStats {
    uint32_t model_updates;
    double render_ms_total;
    double render_ms_max;
} RuntimeStats;

typedef struct CustomActionKey {
    uint32_t time_ms;
    float value;
} CustomActionKey;

typedef struct CustomActionTrack {
    char id[96];
    int key_start;
    int key_count;
} CustomActionTrack;

typedef struct CustomAction {
    char path[512];
    char name[96];
    uint32_t duration_ms;
    int track_count;
    int key_count;
    CustomActionTrack tracks[MAX_CUSTOM_ACTION_TRACKS];
    CustomActionKey keys[MAX_CUSTOM_ACTION_KEYS];
} CustomAction;

static Live2DModel g_live2d;
static lv_obj_t* g_model_canvas;
static lv_obj_t* g_status_label;
static Live2DAction g_action = LIVE2D_ACTION_IDLE;
static TextureFilter g_texture_filter = TEXTURE_FILTER_BILINEAR;
static EdgeAA g_edge_aa = EDGE_AA_EDGE_SMOOTH;
static RuntimeStats g_stats;
static CustomAction g_custom_action;
static int g_custom_action_loaded;
static int g_last_status_pointer_x = -1;
static int g_last_status_pointer_y = -1;
static int g_last_status_pointer_down = -1;
static Live2DAction g_last_status_action = (Live2DAction)-1;

static const Live2DAction g_available_actions[] = {
    LIVE2D_ACTION_IDLE,
    LIVE2D_ACTION_TALK,
    LIVE2D_ACTION_WAVE
};

static uint32_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}

static double now_seconds(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
}

static uint32_t rgb565_to_xrgb8888(uint16_t pixel)
{
    uint32_t r = (pixel >> 11) & 0x1fu;
    uint32_t g = (pixel >> 5) & 0x3fu;
    uint32_t b = pixel & 0x1fu;
    r = (r * 255u + 15u) / 31u;
    g = (g * 255u + 31u) / 63u;
    b = (b * 255u + 15u) / 31u;
    return (r << 16) | (g << 8) | b;
}

static void* aligned_malloc_local(size_t align, size_t size)
{
    void* raw = malloc(size + align + sizeof(void*));
    if (!raw)
    {
        return NULL;
    }

    uintptr_t start = (uintptr_t)raw + sizeof(void*);
    uintptr_t aligned = (start + align - 1u) & ~(uintptr_t)(align - 1u);
    ((void**)aligned)[-1] = raw;
    return (void*)aligned;
}

static void aligned_free_local(void* ptr)
{
    if (ptr)
    {
        free(((void**)ptr)[-1]);
    }
}

static int read_file_aligned(const char* path, size_t align, void** out_buffer, size_t* out_size)
{
    FILE* file = fopen(path, "rb");
    if (!file)
    {
        perror(path);
        return 0;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return 0;
    }

    long file_size = ftell(file);
    if (file_size <= 0)
    {
        fclose(file);
        return 0;
    }
    rewind(file);

    void* buffer = aligned_malloc_local(align, (size_t)file_size);
    if (!buffer)
    {
        fclose(file);
        return 0;
    }

    if (fread(buffer, 1, (size_t)file_size, file) != (size_t)file_size)
    {
        aligned_free_local(buffer);
        fclose(file);
        return 0;
    }

    fclose(file);
    *out_buffer = buffer;
    *out_size = (size_t)file_size;
    return 1;
}

static int read_file_heap(const char* path, void** out_buffer, size_t* out_size)
{
    FILE* file = fopen(path, "rb");
    if (!file)
    {
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return 0;
    }
    long file_size = ftell(file);
    if (file_size <= 0)
    {
        fclose(file);
        return 0;
    }
    rewind(file);

    void* buffer = malloc((size_t)file_size);
    if (!buffer)
    {
        fclose(file);
        return 0;
    }
    if (fread(buffer, 1, (size_t)file_size, file) != (size_t)file_size)
    {
        free(buffer);
        fclose(file);
        return 0;
    }
    fclose(file);
    *out_buffer = buffer;
    *out_size = (size_t)file_size;
    return 1;
}

static int parse_texture_edge_from_model_name(const char* model_name)
{
    const char* suffix = strrchr(model_name, '_');
    if (!suffix || !suffix[1])
    {
        return 1024;
    }
    int edge = atoi(suffix + 1);
    return edge > 0 ? edge : 1024;
}

static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return lv_color_to_u16(lv_color_make(r, g, b));
}

static uint16_t model_bg_color(void)
{
    return rgb565(13, 22, 34);
}

static void canvas_clear(uint16_t color)
{
    for (size_t i = 0; i < sizeof(g_model_canvas_buffer) / sizeof(g_model_canvas_buffer[0]); ++i)
    {
        g_model_canvas_buffer[i] = color;
    }
}

static void canvas_set_px(int x, int y, uint16_t color)
{
    if (x < 0 || y < 0 || x >= MODEL_CANVAS_WIDTH || y >= MODEL_CANVAS_HEIGHT)
    {
        return;
    }
    g_model_canvas_buffer[y * MODEL_CANVAS_WIDTH + x] = color;
}

static void rgb565_to_rgb888(uint16_t pixel, uint8_t* r, uint8_t* g, uint8_t* b)
{
    uint32_t rr = (pixel >> 11) & 0x1fu;
    uint32_t gg = (pixel >> 5) & 0x3fu;
    uint32_t bb = pixel & 0x1fu;
    *r = (uint8_t)((rr * 255u + 15u) / 31u);
    *g = (uint8_t)((gg * 255u + 31u) / 63u);
    *b = (uint8_t)((bb * 255u + 15u) / 31u);
}

static uint16_t pack_rgb565_u8(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((uint16_t)(r >> 3) << 11) | ((uint16_t)(g >> 2) << 5) | (uint16_t)(b >> 3));
}

static void canvas_blend_rgba_fast(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a, int opacity_u8)
{
    if (x < 0 || y < 0 || x >= MODEL_CANVAS_WIDTH || y >= MODEL_CANVAS_HEIGHT)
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
        g_model_canvas_buffer[y * MODEL_CANVAS_WIDTH + x] = pack_rgb565_u8(r, g, b);
        return;
    }

    uint16_t* dst = &g_model_canvas_buffer[y * MODEL_CANVAS_WIDTH + x];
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

static float clamp01(float value)
{
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static const char* texture_filter_name(TextureFilter filter)
{
    return filter == TEXTURE_FILTER_BILINEAR ? "bilinear" : "nearest";
}

static const char* edge_aa_name(EdgeAA aa)
{
    return aa == EDGE_AA_EDGE_SMOOTH ? "edge-smooth" : "none";
}

static const char* texture_runtime_format_name(const Live2DModel* live2d)
{
    return live2d->texture_uses_rgb565a8[0] ? "rgb565+a8" : "rgba8888";
}

static size_t texture_runtime_bytes(const Live2DModel* live2d)
{
    size_t total = 0;
    for (int i = 0; i < live2d->texture_count; ++i)
    {
        size_t pixels = (size_t)live2d->texture_width[i] * (size_t)live2d->texture_height[i];
        total += live2d->texture_uses_rgb565a8[i] ? pixels * 3u : pixels * 4u;
    }
    return total;
}

static unsigned char lerp_u8(unsigned char a, unsigned char b, float t)
{
    return (unsigned char)((float)a + ((float)b - (float)a) * t + 0.5f);
}

static const unsigned char* texture_px(const Live2DModel* live2d, int x, int y)
{
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= live2d->texture_width[0]) x = live2d->texture_width[0] - 1;
    if (y >= live2d->texture_height[0]) y = live2d->texture_height[0] - 1;
    return &live2d->texture_rgba[0][(y * live2d->texture_width[0] + x) * 4];
}

static void sample_texture_nearest(const Live2DModel* live2d, float u, float v, unsigned char out_rgba[4])
{
    u = clamp01(u);
    v = clamp01(v);
    int tx = (int)(u * (float)(live2d->texture_width[0] - 1) + 0.5f);
    int ty = (int)((1.0f - v) * (float)(live2d->texture_height[0] - 1) + 0.5f);
    const unsigned char* sample = texture_px(live2d, tx, ty);
    out_rgba[0] = sample[0];
    out_rgba[1] = sample[1];
    out_rgba[2] = sample[2];
    out_rgba[3] = sample[3];
}

static void sample_texture_bilinear(const Live2DModel* live2d, float u, float v, unsigned char out_rgba[4])
{
    u = clamp01(u);
    v = clamp01(v);

    float fx = u * (float)(live2d->texture_width[0] - 1);
    float fy = (1.0f - v) * (float)(live2d->texture_height[0] - 1);
    int x0 = (int)floorf(fx);
    int y0 = (int)floorf(fy);
    int x1 = x0 + 1;
    int y1 = y0 + 1;
    float tx = fx - (float)x0;
    float ty = fy - (float)y0;

    const unsigned char* p00 = texture_px(live2d, x0, y0);
    const unsigned char* p10 = texture_px(live2d, x1, y0);
    const unsigned char* p01 = texture_px(live2d, x0, y1);
    const unsigned char* p11 = texture_px(live2d, x1, y1);

    for (int i = 0; i < 4; ++i)
    {
        unsigned char top = lerp_u8(p00[i], p10[i], tx);
        unsigned char bottom = lerp_u8(p01[i], p11[i], tx);
        out_rgba[i] = lerp_u8(top, bottom, ty);
    }
}

static void sample_texture(const Live2DModel* live2d, float u, float v, unsigned char out_rgba[4])
{
    if (g_texture_filter == TEXTURE_FILTER_BILINEAR)
    {
        sample_texture_bilinear(live2d, u, v, out_rgba);
    }
    else
    {
        sample_texture_nearest(live2d, u, v, out_rgba);
    }
}

static void sample_texture_fast(const Live2DModel* live2d, float u, float v, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* a)
{
    if (u <= 0.0f) u = 0.0f;
    else if (u >= 1.0f) u = 1.0f;
    if (v <= 0.0f) v = 0.0f;
    else if (v >= 1.0f) v = 1.0f;

    float fx = u * (float)(live2d->texture_width[0] - 1);
    float fy = (1.0f - v) * (float)(live2d->texture_height[0] - 1);

    if (g_texture_filter == TEXTURE_FILTER_NEAREST)
    {
        int x = (int)(fx + 0.5f);
        int y = (int)(fy + 0.5f);
        size_t index = (size_t)y * (size_t)live2d->texture_width[0] + (size_t)x;
        if (live2d->texture_uses_rgb565a8[0])
        {
            uint16_t pixel = live2d->texture_rgb565[0][index];
            *r = (uint8_t)((((uint32_t)pixel >> 11) & 0x1fu) * 255u / 31u);
            *g = (uint8_t)((((uint32_t)pixel >> 5) & 0x3fu) * 255u / 63u);
            *b = (uint8_t)(((uint32_t)pixel & 0x1fu) * 255u / 31u);
            *a = live2d->texture_a8[0][index];
        }
        else
        {
            const unsigned char* p = &live2d->texture_rgba[0][index * 4u];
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
    if (x1 >= live2d->texture_width[0]) x1 = live2d->texture_width[0] - 1;
    if (y1 >= live2d->texture_height[0]) y1 = live2d->texture_height[0] - 1;

    int tx = (int)((fx - (float)x0) * 256.0f);
    int ty = (int)((fy - (float)y0) * 256.0f);
    size_t i00 = (size_t)y0 * (size_t)live2d->texture_width[0] + (size_t)x0;
    size_t i10 = (size_t)y0 * (size_t)live2d->texture_width[0] + (size_t)x1;
    size_t i01 = (size_t)y1 * (size_t)live2d->texture_width[0] + (size_t)x0;
    size_t i11 = (size_t)y1 * (size_t)live2d->texture_width[0] + (size_t)x1;

    int wx00 = (256 - tx) * (256 - ty);
    int wx10 = tx * (256 - ty);
    int wx01 = (256 - tx) * ty;
    int wx11 = tx * ty;
    if (live2d->texture_uses_rgb565a8[0])
    {
        uint16_t c00 = live2d->texture_rgb565[0][i00];
        uint16_t c10 = live2d->texture_rgb565[0][i10];
        uint16_t c01 = live2d->texture_rgb565[0][i01];
        uint16_t c11 = live2d->texture_rgb565[0][i11];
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
        *a = (uint8_t)((live2d->texture_a8[0][i00] * wx00 + live2d->texture_a8[0][i10] * wx10 +
            live2d->texture_a8[0][i01] * wx01 + live2d->texture_a8[0][i11] * wx11 + 32768) >> 16);
    }
    else
    {
        const unsigned char* p00 = &live2d->texture_rgba[0][i00 * 4u];
        const unsigned char* p10 = &live2d->texture_rgba[0][i10 * 4u];
        const unsigned char* p01 = &live2d->texture_rgba[0][i01 * 4u];
        const unsigned char* p11 = &live2d->texture_rgba[0][i11 * 4u];
        *r = (uint8_t)((p00[0] * wx00 + p10[0] * wx10 + p01[0] * wx01 + p11[0] * wx11 + 32768) >> 16);
        *g = (uint8_t)((p00[1] * wx00 + p10[1] * wx10 + p01[1] * wx01 + p11[1] * wx11 + 32768) >> 16);
        *b = (uint8_t)((p00[2] * wx00 + p10[2] * wx10 + p01[2] * wx01 + p11[2] * wx11 + 32768) >> 16);
        *a = (uint8_t)((p00[3] * wx00 + p10[3] * wx10 + p01[3] * wx01 + p11[3] * wx11 + 32768) >> 16);
    }
}

static void canvas_line(int x0, int y0, int x1, int y1, uint16_t color)
{
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    for (;;)
    {
        canvas_set_px(x0, y0, color);
        if (x0 == x1 && y0 == y1)
        {
            break;
        }
        int e2 = 2 * err;
        if (e2 >= dy)
        {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

static int parse_model_arg(int argc, char** argv, char* model_name, size_t model_name_size, char* moc_path, size_t moc_path_size)
{
    const char* name = "ATRI_lvgl_1024";
    const char* explicit_moc = NULL;

    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--model") == 0)
        {
            name = argv[i + 1];
        }
        else if (strcmp(argv[i], "--moc") == 0)
        {
            explicit_moc = argv[i + 1];
        }
    }

    snprintf(model_name, model_name_size, "%s", name);
    if (explicit_moc)
    {
        snprintf(moc_path, moc_path_size, "%s", explicit_moc);
        return 1;
    }

    if (strncmp(name, "ATRI", 4) == 0)
    {
        snprintf(moc_path, moc_path_size, "assets/resources/%s/ATRI.moc3", name);
        return 1;
    }
    if (strncmp(name, "lian", 4) == 0)
    {
        snprintf(moc_path, moc_path_size, "assets/resources/%s/lian0.moc3", name);
        return 1;
    }
    if (strcmp(name, "Yachiyo_2048") == 0)
    {
        snprintf(moc_path, moc_path_size, "assets/resources/%s/yachiyo.moc3", name);
        return 1;
    }

    fprintf(stderr, "unknown model name, pass --moc explicitly: %s\n", name);
    return 0;
}

static int live2d_load(Live2DModel* live2d, const char* model_name, const char* moc_path)
{
    memset(live2d, 0, sizeof(*live2d));
    snprintf(live2d->model_name, sizeof(live2d->model_name), "%s", model_name);
    snprintf(live2d->moc_path, sizeof(live2d->moc_path), "%s", moc_path);
    int is_yachiyo = strcmp(model_name, "Yachiyo_2048") == 0;
    int texture_edge = is_yachiyo ? 2048 : parse_texture_edge_from_model_name(model_name);
    char texture_size[32];
    snprintf(texture_size, sizeof(texture_size), "%d", texture_edge);
    live2d->texture_count = is_yachiyo ? 2 : 1;
    for (int i = 0; i < live2d->texture_count; ++i)
    {
        if (is_yachiyo)
        {
            snprintf(live2d->texture_path[i], sizeof(live2d->texture_path[i]),
                "assets/resources/%s/textures_2048/texture_%02d.png", model_name, i);
            snprintf(live2d->texture_rgb565_path[i], sizeof(live2d->texture_rgb565_path[i]),
                "assets/resources/%s/textures_2048_rgb565a8/texture_%02d.rgb565", model_name, i);
            snprintf(live2d->texture_a8_path[i], sizeof(live2d->texture_a8_path[i]),
                "assets/resources/%s/textures_2048_rgb565a8/texture_%02d.a8", model_name, i);
        }
        else
        {
            snprintf(live2d->texture_path[i], sizeof(live2d->texture_path[i]),
                "assets/resources/%s/textures_%s/texture_00.png", model_name, texture_size);
            snprintf(live2d->texture_rgb565_path[i], sizeof(live2d->texture_rgb565_path[i]),
                "assets/resources/%s/textures_%s_rgb565a8/texture_00.rgb565", model_name, texture_size);
            snprintf(live2d->texture_a8_path[i], sizeof(live2d->texture_a8_path[i]),
                "assets/resources/%s/textures_%s_rgb565a8/texture_00.a8", model_name, texture_size);
        }
    }

    if (!read_file_aligned(moc_path, csmAlignofMoc, &live2d->moc_buffer, &live2d->moc_size))
    {
        return 0;
    }

    if (!csmHasMocConsistency(live2d->moc_buffer, (unsigned int)live2d->moc_size))
    {
        fprintf(stderr, "moc consistency check failed: %s\n", moc_path);
        return 0;
    }

    live2d->moc = csmReviveMocInPlace(live2d->moc_buffer, (unsigned int)live2d->moc_size);
    if (!live2d->moc)
    {
        fprintf(stderr, "csmReviveMocInPlace failed: %s\n", moc_path);
        return 0;
    }

    unsigned int model_size = csmGetSizeofModel(live2d->moc);
    live2d->model_buffer = aligned_malloc_local(csmAlignofModel, model_size);
    if (!live2d->model_buffer)
    {
        return 0;
    }

    live2d->model = csmInitializeModelInPlace(live2d->moc, live2d->model_buffer, model_size);
    if (!live2d->model)
    {
        fprintf(stderr, "csmInitializeModelInPlace failed: %s\n", moc_path);
        return 0;
    }

    int parameter_count = csmGetParameterCount(live2d->model);
    float* parameter_values = csmGetParameterValues(live2d->model);
    const float* defaults = csmGetParameterDefaultValues(live2d->model);
    for (int i = 0; i < parameter_count; ++i)
    {
        parameter_values[i] = defaults[i];
    }
    csmUpdateModel(live2d->model);

    for (int texture_index = 0; texture_index < live2d->texture_count; ++texture_index)
    {
        void* rgb565_buffer = NULL;
        void* a8_buffer = NULL;
        size_t rgb565_size = 0;
        size_t a8_size = 0;
        if (read_file_heap(live2d->texture_rgb565_path[texture_index], &rgb565_buffer, &rgb565_size) &&
            read_file_heap(live2d->texture_a8_path[texture_index], &a8_buffer, &a8_size))
        {
        size_t expected_pixels = (size_t)texture_edge * (size_t)texture_edge;
        if (rgb565_size == expected_pixels * 2u && a8_size == expected_pixels)
        {
            live2d->texture_rgb565[texture_index] = (uint16_t*)rgb565_buffer;
            live2d->texture_a8[texture_index] = (uint8_t*)a8_buffer;
            live2d->texture_width[texture_index] = texture_edge;
            live2d->texture_height[texture_index] = texture_edge;
            live2d->texture_uses_rgb565a8[texture_index] = 1;
            continue;
        }
        fprintf(stderr, "rgb565a8 texture size mismatch: %s / %s\n",
            live2d->texture_rgb565_path[texture_index], live2d->texture_a8_path[texture_index]);
        free(rgb565_buffer);
        free(a8_buffer);
        return 0;
        }
        free(rgb565_buffer);
        free(a8_buffer);

        live2d->texture_rgba[texture_index] = stbi_load(
            live2d->texture_path[texture_index],
            &live2d->texture_width[texture_index],
            &live2d->texture_height[texture_index],
            NULL, 4);
        if (!live2d->texture_rgba[texture_index])
        {
            fprintf(stderr, "texture load failed: %s\n", live2d->texture_path[texture_index]);
            return 0;
        }
    }
    return 1;
}

static void live2d_destroy(Live2DModel* live2d)
{
    aligned_free_local(live2d->model_buffer);
    aligned_free_local(live2d->moc_buffer);
    for (int i = 0; i < live2d->texture_count; ++i)
    {
        stbi_image_free(live2d->texture_rgba[i]);
        free(live2d->texture_rgb565[i]);
        free(live2d->texture_a8[i]);
    }
    memset(live2d, 0, sizeof(*live2d));
}

static void live2d_set_param_if_exists(Live2DModel* live2d, const char* id, float value)
{
    int count = csmGetParameterCount(live2d->model);
    const char** ids = csmGetParameterIds(live2d->model);
    float* values = csmGetParameterValues(live2d->model);
    const float* mins = csmGetParameterMinimumValues(live2d->model);
    const float* maxs = csmGetParameterMaximumValues(live2d->model);
    for (int i = 0; i < count; ++i)
    {
        if (strcmp(ids[i], id) == 0)
        {
            if (value < mins[i]) value = mins[i];
            if (value > maxs[i]) value = maxs[i];
            values[i] = value;
            return;
        }
    }
}

static void live2d_add_param_if_exists(Live2DModel* live2d, const char* id, float delta)
{
    int count = csmGetParameterCount(live2d->model);
    const char** ids = csmGetParameterIds(live2d->model);
    float* values = csmGetParameterValues(live2d->model);
    const float* mins = csmGetParameterMinimumValues(live2d->model);
    const float* maxs = csmGetParameterMaximumValues(live2d->model);
    for (int i = 0; i < count; ++i)
    {
        if (strcmp(ids[i], id) == 0)
        {
            float value = values[i] + delta;
            if (value < mins[i]) value = mins[i];
            if (value > maxs[i]) value = maxs[i];
            values[i] = value;
            return;
        }
    }
}

static const char* skip_ws(const char* p)
{
    while (*p && isspace((unsigned char)*p))
    {
        ++p;
    }
    return p;
}

static const char* parse_json_string_value(const char* p, char* out, size_t out_size)
{
    p = strchr(p, ':');
    if (!p) return NULL;
    p = skip_ws(p + 1);
    if (*p != '"') return NULL;
    ++p;
    size_t n = 0;
    while (*p && *p != '"')
    {
        if (*p == '\\' && p[1])
        {
            ++p;
        }
        if (n + 1 < out_size)
        {
            out[n++] = *p;
        }
        ++p;
    }
    if (*p != '"') return NULL;
    out[n] = '\0';
    return p + 1;
}

static uint32_t parse_json_uint_field(const char* json, const char* field, uint32_t fallback)
{
    const char* p = strstr(json, field);
    if (!p) return fallback;
    p = strchr(p, ':');
    if (!p) return fallback;
    return (uint32_t)strtoul(p + 1, NULL, 10);
}

static void parse_json_string_field(const char* json, const char* field, char* out, size_t out_size, const char* fallback)
{
    const char* p = strstr(json, field);
    if (!p || !parse_json_string_value(p, out, out_size))
    {
        snprintf(out, out_size, "%s", fallback);
    }
}

static const char* parse_action_key(const char* p, CustomActionKey* key)
{
    p = skip_ws(p);
    if (*p != '[') return NULL;
    ++p;
    p = skip_ws(p);
    char* end = NULL;
    unsigned long time_ms = strtoul(p, &end, 10);
    if (end == p) return NULL;
    p = skip_ws(end);
    if (*p != ',') return NULL;
    p = skip_ws(p + 1);
    float value = strtof(p, &end);
    if (end == p) return NULL;
    p = skip_ws(end);
    if (*p != ']') return NULL;
    key->time_ms = (uint32_t)time_ms;
    key->value = value;
    return p + 1;
}

static int load_custom_action_file(const char* path, CustomAction* action)
{
    void* file_data = NULL;
    size_t file_size = 0;
    if (!read_file_heap(path, &file_data, &file_size))
    {
        return 0;
    }

    char* json = (char*)malloc(file_size + 1u);
    if (!json)
    {
        free(file_data);
        return 0;
    }
    memcpy(json, file_data, file_size);
    json[file_size] = '\0';
    free(file_data);

    memset(action, 0, sizeof(*action));
    snprintf(action->path, sizeof(action->path), "%s", path);
    parse_json_string_field(json, "\"name\"", action->name, sizeof(action->name), "custom_action");
    action->duration_ms = parse_json_uint_field(json, "\"duration_ms\"", 1600);
    if (action->duration_ms == 0)
    {
        action->duration_ms = 1600;
    }

    const char* p = json;
    while ((p = strstr(p, "\"id\"")) != NULL)
    {
        if (action->track_count >= MAX_CUSTOM_ACTION_TRACKS)
        {
            break;
        }

        CustomActionTrack* track = &action->tracks[action->track_count];
        if (!parse_json_string_value(p, track->id, sizeof(track->id)))
        {
            ++p;
            continue;
        }

        const char* keys = strstr(p, "\"keys\"");
        const char* next_id = strstr(p + 4, "\"id\"");
        if (!keys || (next_id && next_id < keys))
        {
            ++p;
            continue;
        }
        keys = strchr(keys, '[');
        if (!keys) break;
        ++keys;

        track->key_start = action->key_count;
        track->key_count = 0;
        const char* q = keys;
        while (*q)
        {
            q = skip_ws(q);
            if (*q == ',')
            {
                ++q;
                continue;
            }
            if (*q == ']')
            {
                ++q;
                break;
            }
            if (action->key_count >= MAX_CUSTOM_ACTION_KEYS)
            {
                break;
            }
            CustomActionKey key;
            const char* after_key = parse_action_key(q, &key);
            if (!after_key)
            {
                break;
            }
            action->keys[action->key_count++] = key;
            ++track->key_count;
            q = after_key;
        }

        if (track->key_count > 0)
        {
            ++action->track_count;
        }
        p = q;
    }

    free(json);
    if (action->track_count == 0)
    {
        fprintf(stderr, "no action tracks loaded: %s\n", path);
        return 0;
    }
    printf("custom_action_file %s\n", action->path);
    printf("custom_action_name %s\n", action->name);
    printf("custom_action_duration_ms %u\n", action->duration_ms);
    printf("custom_action_tracks %d\n", action->track_count);
    printf("custom_action_keys %d\n", action->key_count);
    return 1;
}

static float smoothstep01(float x)
{
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    return x * x * (3.0f - 2.0f * x);
}

static float custom_track_value(const CustomAction* action, const CustomActionTrack* track, uint32_t time_ms)
{
    const CustomActionKey* keys = &action->keys[track->key_start];
    if (track->key_count <= 0)
    {
        return 0.0f;
    }
    if (time_ms <= keys[0].time_ms)
    {
        return keys[0].value;
    }
    if (time_ms >= keys[track->key_count - 1].time_ms)
    {
        return keys[track->key_count - 1].value;
    }
    for (int i = 0; i + 1 < track->key_count; ++i)
    {
        const CustomActionKey* a = &keys[i];
        const CustomActionKey* b = &keys[i + 1];
        if (time_ms >= a->time_ms && time_ms <= b->time_ms)
        {
            uint32_t span = b->time_ms - a->time_ms;
            float t = span > 0 ? (float)(time_ms - a->time_ms) / (float)span : 1.0f;
            t = smoothstep01(t);
            return a->value + (b->value - a->value) * t;
        }
    }
    return keys[track->key_count - 1].value;
}

static void live2d_apply_custom_action(Live2DModel* live2d, uint32_t time_ms)
{
    uint32_t local_ms = g_custom_action.duration_ms > 0 ? time_ms % g_custom_action.duration_ms : time_ms;
    for (int i = 0; i < g_custom_action.track_count; ++i)
    {
        const CustomActionTrack* track = &g_custom_action.tracks[i];
        live2d_set_param_if_exists(live2d, track->id, custom_track_value(&g_custom_action, track, local_ms));
    }
}

static const char* action_name(Live2DAction action)
{
    switch (action)
    {
    case LIVE2D_ACTION_TALK:
        return "talk";
    case LIVE2D_ACTION_WAVE:
        return "wave";
    case LIVE2D_ACTION_IDLE:
    default:
        return "idle";
    }
}

static Live2DAction parse_action_name(const char* name)
{
    if (strcmp(name, "talk") == 0)
    {
        return LIVE2D_ACTION_TALK;
    }
    if (strcmp(name, "wave") == 0)
    {
        return LIVE2D_ACTION_WAVE;
    }
    return LIVE2D_ACTION_IDLE;
}

static void live2d_apply_idle(Live2DModel* live2d, float t)
{
    live2d_set_param_if_exists(live2d, "ParamAngleX", sinf(t * 1.2f) * 18.0f);
    live2d_set_param_if_exists(live2d, "ParamAngleY", sinf(t * 0.8f) * 8.0f);
    live2d_set_param_if_exists(live2d, "ParamAngleZ", sinf(t * 1.0f) * 6.0f);
    live2d_set_param_if_exists(live2d, "ParamEyeLOpen", 0.75f + 0.25f * sinf(t * 2.3f));
    live2d_set_param_if_exists(live2d, "ParamEyeROpen", 0.75f + 0.25f * sinf(t * 2.3f));
    live2d_set_param_if_exists(live2d, "ParamMouthOpenY", 0.25f + 0.20f * sinf(t * 5.0f));
    live2d_set_param_if_exists(live2d, "ParamBodyAngleX", sinf(t * 0.8f) * 4.0f);
    live2d_set_param_if_exists(live2d, "ParamBodyAngleZ", sinf(t * 0.7f) * 3.0f);
    live2d_set_param_if_exists(live2d, "ParamBreath", 0.5f + 0.5f * sinf(t * 1.3f));
    live2d_set_param_if_exists(live2d, "ParamHairFront", sinf(t * 1.5f) * 0.35f);
    live2d_set_param_if_exists(live2d, "ParamHairSide", sinf(t * 1.2f) * 0.35f);
    live2d_set_param_if_exists(live2d, "ParamHairBack", sinf(t * 1.0f) * 0.35f);
}

static void live2d_apply_talk(Live2DModel* live2d, float t)
{
    live2d_apply_idle(live2d, t);
    live2d_set_param_if_exists(live2d, "ParamAngleX", sinf(t * 2.0f) * 10.0f);
    live2d_set_param_if_exists(live2d, "ParamMouthOpenY", 0.45f + 0.45f * fabsf(sinf(t * 8.0f)));
    live2d_set_param_if_exists(live2d, "ParamMouthForm", sinf(t * 5.5f) * 0.6f);
    live2d_set_param_if_exists(live2d, "ParamBrowLY", 0.2f + 0.2f * sinf(t * 3.0f));
    live2d_set_param_if_exists(live2d, "ParamBrowRY", 0.2f + 0.2f * sinf(t * 3.0f));
}

static void live2d_apply_wave(Live2DModel* live2d, float t)
{
    live2d_apply_idle(live2d, t);
    float wave = sinf(t * 5.5f);
    float slow = sinf(t * 1.6f);
    live2d_set_param_if_exists(live2d, "ParamAngleX", slow * 16.0f);
    live2d_set_param_if_exists(live2d, "ParamBodyAngleZ", slow * 7.0f);
    live2d_set_param_if_exists(live2d, "ParamMouthOpenY", 0.15f + 0.12f * fabsf(wave));

    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_1_hand_right", 28.0f + wave * 16.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_2_hand_right", 18.0f + wave * 20.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_3_hand_right", wave * 24.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_1_hand_left_1", -12.0f + wave * 8.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_2_hand_left_1", wave * 10.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_3_hand_left_1", wave * 14.0f);

    live2d_set_param_if_exists(live2d, "Param10", wave * 18.0f);
    live2d_set_param_if_exists(live2d, "Param11", -wave * 18.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_1_ArtMesh", wave * 18.0f);
    live2d_set_param_if_exists(live2d, "Param_Angle_Rotation_2_ArtMesh", -wave * 14.0f);
}

static void live2d_apply_pointer(Live2DModel* live2d, float pointer_x, float pointer_y, int pointer_down)
{
    live2d_set_param_if_exists(live2d, "ParamEyeBallX", pointer_x);
    live2d_set_param_if_exists(live2d, "ParamEyeBallY", pointer_y);
    live2d_add_param_if_exists(live2d, "ParamAngleX", pointer_x * 14.0f);
    live2d_add_param_if_exists(live2d, "ParamAngleY", pointer_y * 10.0f);
    live2d_add_param_if_exists(live2d, "ParamBodyAngleX", pointer_x * 4.0f);
    live2d_add_param_if_exists(live2d, "ParamBodyAngleY", pointer_y * 2.0f);

    if (pointer_down)
    {
        live2d_add_param_if_exists(live2d, "ParamAngleZ", pointer_x * 4.0f);
        live2d_set_param_if_exists(live2d, "ParamMouthOpenY", 0.72f);
        live2d_set_param_if_exists(live2d, "ParamCheek", 0.65f);
    }
}

static void live2d_animate(Live2DModel* live2d, uint32_t time_ms, Live2DAction action, float pointer_x, float pointer_y, int pointer_down)
{
    float t = (float)time_ms / 1000.0f;
    if (g_custom_action_loaded)
    {
        live2d_apply_idle(live2d, t);
        live2d_apply_custom_action(live2d, time_ms);
        live2d_apply_pointer(live2d, pointer_x, pointer_y, pointer_down);
        csmUpdateModel(live2d->model);
        return;
    }
    switch (action)
    {
    case LIVE2D_ACTION_TALK:
        live2d_apply_talk(live2d, t);
        break;
    case LIVE2D_ACTION_WAVE:
        live2d_apply_wave(live2d, t);
        break;
    case LIVE2D_ACTION_IDLE:
    default:
        live2d_apply_idle(live2d, t);
        break;
    }
    live2d_apply_pointer(live2d, pointer_x, pointer_y, pointer_down);
    csmUpdateModel(live2d->model);
}

static uint16_t drawable_color(int drawable_index)
{
    static const uint16_t colors[] = {
        0xffff, 0x7dff, 0x07ff, 0xffe0, 0xf81f, 0x07e0, 0xfd20, 0x867f
    };
    return colors[drawable_index % (int)(sizeof(colors) / sizeof(colors[0]))];
}

static void live2d_draw_wireframe(Live2DModel* live2d)
{
    canvas_clear(rgb565(13, 22, 34));

    int drawable_count = csmGetDrawableCount(live2d->model);
    const int* vertex_counts = csmGetDrawableVertexCounts(live2d->model);
    const csmVector2** vertices = csmGetDrawableVertexPositions(live2d->model);
    const int* index_counts = csmGetDrawableIndexCounts(live2d->model);
    const unsigned short** indices = csmGetDrawableIndices(live2d->model);
    const float* opacities = csmGetDrawableOpacities(live2d->model);

    float min_x = FLT_MAX;
    float min_y = FLT_MAX;
    float max_x = -FLT_MAX;
    float max_y = -FLT_MAX;
    for (int d = 0; d < drawable_count; ++d)
    {
        if (opacities[d] <= 0.01f)
        {
            continue;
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
        return;
    }

    float sx = (float)(MODEL_CANVAS_WIDTH - 28) / (max_x - min_x);
    float sy = (float)(MODEL_CANVAS_HEIGHT - 28) / (max_y - min_y);
    float scale = sx < sy ? sx : sy;
    float center_x = (min_x + max_x) * 0.5f;
    float center_y = (min_y + max_y) * 0.5f;

    for (int d = 0; d < drawable_count; ++d)
    {
        if (opacities[d] <= 0.01f)
        {
            continue;
        }

        uint16_t color = drawable_color(d);
        for (int i = 0; i + 2 < index_counts[d]; i += 3)
        {
            unsigned short ia = indices[d][i];
            unsigned short ib = indices[d][i + 1];
            unsigned short ic = indices[d][i + 2];
            if (ia >= vertex_counts[d] || ib >= vertex_counts[d] || ic >= vertex_counts[d])
            {
                continue;
            }

            int ax = (int)((vertices[d][ia].X - center_x) * scale + MODEL_CANVAS_WIDTH * 0.5f);
            int ay = (int)(MODEL_CANVAS_HEIGHT * 0.5f - (vertices[d][ia].Y - center_y) * scale);
            int bx = (int)((vertices[d][ib].X - center_x) * scale + MODEL_CANVAS_WIDTH * 0.5f);
            int by = (int)(MODEL_CANVAS_HEIGHT * 0.5f - (vertices[d][ib].Y - center_y) * scale);
            int cx = (int)((vertices[d][ic].X - center_x) * scale + MODEL_CANVAS_WIDTH * 0.5f);
            int cy = (int)(MODEL_CANVAS_HEIGHT * 0.5f - (vertices[d][ic].Y - center_y) * scale);

            canvas_line(ax, ay, bx, by, color);
            canvas_line(bx, by, cx, cy, color);
            canvas_line(cx, cy, ax, ay, color);
        }
    }
}

static float edge_function(float ax, float ay, float bx, float by, float px, float py)
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

static void live2d_draw_textured_triangle(
    Live2DModel* live2d,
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
    if (max_x >= MODEL_CANVAS_WIDTH) max_x = MODEL_CANVAS_WIDTH - 1;
    if (max_y >= MODEL_CANVAS_HEIGHT) max_y = MODEL_CANVAS_HEIGHT - 1;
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

    for (int y = min_y; y <= max_y; ++y)
    {
        float e0 = row_e0;
        float e1 = row_e1;
        float e2 = row_e2;
        for (int x = min_x; x <= max_x; ++x)
        {
            if (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f)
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
                sample_texture_fast(live2d, u, v, &r, &g, &b, &a);
                canvas_blend_rgba_fast(x, y, r, g, b, a, opacity_u8);
            }
            e0 += e0_dx;
            e1 += e1_dx;
            e2 += e2_dx;
        }
        row_e0 += e0_dy;
        row_e1 += e1_dy;
        row_e2 += e2_dy;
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

static int is_bg_px(int x, int y, uint16_t bg)
{
    if (x < 0 || y < 0 || x >= MODEL_CANVAS_WIDTH || y >= MODEL_CANVAS_HEIGHT)
    {
        return 1;
    }
    return g_model_canvas_buffer[y * MODEL_CANVAS_WIDTH + x] == bg;
}

static void canvas_smooth_background_edges(uint16_t bg)
{
    memcpy(g_edge_smooth_buffer, g_model_canvas_buffer, sizeof(g_edge_smooth_buffer));

    for (int y = 1; y < MODEL_CANVAS_HEIGHT - 1; ++y)
    {
        size_t row = (size_t)y * MODEL_CANVAS_WIDTH;
        for (int x = 1; x < MODEL_CANVAS_WIDTH - 1; ++x)
        {
            size_t index = row + (size_t)x;
            uint16_t current = g_model_canvas_buffer[index];
            if (current == bg)
            {
                continue;
            }

            int bg_neighbors =
                (g_model_canvas_buffer[index - 1] == bg) +
                (g_model_canvas_buffer[index + 1] == bg) +
                (g_model_canvas_buffer[index - MODEL_CANVAS_WIDTH] == bg) +
                (g_model_canvas_buffer[index + MODEL_CANVAS_WIDTH] == bg);
            if (bg_neighbors > 0)
            {
                float keep = bg_neighbors >= 2 ? 0.68f : 0.78f;
                g_edge_smooth_buffer[index] = blend_rgb565(current, bg, keep);
            }
        }
    }

    memcpy(g_model_canvas_buffer, g_edge_smooth_buffer, sizeof(g_model_canvas_buffer));
}

static int compare_draw_items(const void* left, const void* right)
{
    const DrawableDrawItem* a = (const DrawableDrawItem*)left;
    const DrawableDrawItem* b = (const DrawableDrawItem*)right;
    if (a->render_order < b->render_order) return -1;
    if (a->render_order > b->render_order) return 1;
    return a->drawable_index - b->drawable_index;
}

static void live2d_draw_textured(Live2DModel* live2d)
{
    uint16_t bg = model_bg_color();
    OpenLive2DLVGLTexture textures[MAX_MODEL_TEXTURES] = {0};
    for (int i = 0; i < live2d->texture_count; ++i)
    {
        textures[i].rgba8888 = live2d->texture_rgba[i];
        textures[i].rgb565 = live2d->texture_rgb565[i];
        textures[i].a8 = live2d->texture_a8[i];
        textures[i].width = live2d->texture_width[i];
        textures[i].height = live2d->texture_height[i];
        textures[i].format = live2d->texture_uses_rgb565a8[i]
            ? OPENLIVE2D_LVGL_TEXTURE_RGB565_A8
            : OPENLIVE2D_LVGL_TEXTURE_RGBA8888;
    }
    OpenLive2DLVGLDrawOptions options = {
        .canvas_width = MODEL_CANVAS_WIDTH,
        .canvas_height = MODEL_CANVAS_HEIGHT,
        .background_rgb565 = bg,
        .background_rgb565_pixels = NULL,
        .texture_filter = g_texture_filter == TEXTURE_FILTER_BILINEAR ? OPENLIVE2D_LVGL_TEXTURE_FILTER_BILINEAR : OPENLIVE2D_LVGL_TEXTURE_FILTER_NEAREST,
        .edge_aa = g_edge_aa == EDGE_AA_EDGE_SMOOTH ? OPENLIVE2D_LVGL_EDGE_AA_SMOOTH : OPENLIVE2D_LVGL_EDGE_AA_NONE,
        .round_mask_enabled = 0,
        .view_scale = 1.0f,
        .view_center_y = 0.5f
    };
    openlive2d_lvgl_renderer_draw_model_rgb565_multi(
        live2d->model,
        textures,
        live2d->texture_count,
        &options,
        g_model_canvas_buffer,
        g_edge_smooth_buffer);
}

static int x11_init(X11DisplayState* state, int width, int height)
{
    memset(state, 0, sizeof(*state));
    state->width = width;
    state->height = height;
    state->pointer_x = width / 2;
    state->pointer_y = height / 2;
    state->display = XOpenDisplay(NULL);
    if (!state->display)
    {
        fprintf(stderr, "XOpenDisplay failed. Check DISPLAY.\n");
        return 0;
    }

    int screen = DefaultScreen(state->display);
    state->window = XCreateSimpleWindow(
        state->display,
        RootWindow(state->display, screen),
        0,
        0,
        (unsigned int)width,
        (unsigned int)height,
        1,
        BlackPixel(state->display, screen),
        WhitePixel(state->display, screen));
    XStoreName(state->display, state->window, "OpenLive2D LVGL X11");
    XSelectInput(state->display, state->window,
        ExposureMask | StructureNotifyMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask);

    state->wm_delete = XInternAtom(state->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(state->display, state->window, &state->wm_delete, 1);
    state->gc = XCreateGC(state->display, state->window, 0, NULL);

    state->pixels = (uint32_t*)calloc((size_t)width * (size_t)height, sizeof(uint32_t));
    if (!state->pixels)
    {
        return 0;
    }

    state->image = XCreateImage(
        state->display,
        DefaultVisual(state->display, screen),
        (unsigned int)DefaultDepth(state->display, screen),
        ZPixmap,
        0,
        (char*)state->pixels,
        (unsigned int)width,
        (unsigned int)height,
        32,
        0);
    if (!state->image)
    {
        return 0;
    }

    XMapWindow(state->display, state->window);
    XFlush(state->display);

    while (!state->mapped)
    {
        XEvent event;
        XNextEvent(state->display, &event);
        if (event.type == MapNotify && event.xmap.window == state->window)
        {
            state->mapped = 1;
        }
    }
    return 1;
}

static void x11_poll(X11DisplayState* state)
{
    uint32_t current_ms = now_ms();
    if (state->pointer_down && !state->pointer_physical_down &&
        state->pointer_down_until_ms > 0 && current_ms >= state->pointer_down_until_ms)
    {
        state->pointer_down = 0;
        state->pointer_down_until_ms = 0;
    }

    while (XPending(state->display) > 0)
    {
        XEvent event;
        XNextEvent(state->display, &event);
        current_ms = now_ms();
        if (event.type == ClientMessage && (Atom)event.xclient.data.l[0] == state->wm_delete)
        {
            state->close_requested = 1;
        }
        else if (event.type == DestroyNotify)
        {
            state->close_requested = 1;
        }
        else if (event.type == Expose)
        {
            XPutImage(state->display, state->window, state->gc, state->image, 0, 0, 0, 0,
                (unsigned int)state->width, (unsigned int)state->height);
            XFlush(state->display);
        }
        else if (event.type == MotionNotify)
        {
            state->pointer_x = event.xmotion.x;
            state->pointer_y = event.xmotion.y;
        }
        else if (event.type == ButtonPress)
        {
            state->pointer_x = event.xbutton.x;
            state->pointer_y = event.xbutton.y;
            state->pointer_down = 1;
            state->pointer_physical_down = 1;
            state->pointer_down_until_ms = 0;
            ++state->pointer_click_count;
        }
        else if (event.type == ButtonRelease)
        {
            state->pointer_x = event.xbutton.x;
            state->pointer_y = event.xbutton.y;
            state->pointer_physical_down = 0;
            state->pointer_down_until_ms = current_ms + 140u;
        }
    }
}

static void x11_destroy(X11DisplayState* state)
{
    if (state->image)
    {
        state->image->data = NULL;
        XDestroyImage(state->image);
    }
    free(state->pixels);
    if (state->display && state->gc)
    {
        XFreeGC(state->display, state->gc);
    }
    if (state->display && state->window)
    {
        XDestroyWindow(state->display, state->window);
    }
    if (state->display)
    {
        XCloseDisplay(state->display);
    }
}

static void flush_cb(lv_display_t* display, const lv_area_t* area, uint8_t* px_map)
{
    X11DisplayState* state = &g_x11;
    int area_width = area->x2 - area->x1 + 1;
    int area_height = area->y2 - area->y1 + 1;
    const uint16_t* src = (const uint16_t*)px_map;

    for (int y = 0; y < area_height; ++y)
    {
        int dst_y = area->y1 + y;
        if (dst_y < 0 || dst_y >= state->height)
        {
            continue;
        }
        for (int x = 0; x < area_width; ++x)
        {
            int dst_x = area->x1 + x;
            if (dst_x < 0 || dst_x >= state->width)
            {
                continue;
            }
            state->pixels[dst_y * state->width + dst_x] = rgb565_to_xrgb8888(src[y * area_width + x]);
        }
    }

    XPutImage(state->display, state->window, state->gc, state->image, area->x1, area->y1, area->x1, area->y1,
        (unsigned int)area_width, (unsigned int)area_height);
    XFlush(state->display);
    ++state->flush_count;
    lv_display_flush_ready(display);
}

static void pointer_read_cb(lv_indev_t* indev, lv_indev_data_t* data)
{
    (void)indev;
    data->point.x = (lv_coord_t)g_x11.pointer_x;
    data->point.y = (lv_coord_t)g_x11.pointer_y;
    data->state = g_x11.pointer_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void update_status_label(void)
{
    if (!g_status_label || !g_live2d.model)
    {
        return;
    }

    g_last_status_pointer_x = g_x11.pointer_x;
    g_last_status_pointer_y = g_x11.pointer_y;
    g_last_status_pointer_down = g_x11.pointer_down;
    g_last_status_action = g_action;

    char status[512];
    snprintf(status, sizeof(status),
        "model: %s\n"
        "moc: %s\n"
        "drawables: %d\n"
        "action: %s\n"
        "pointer: x=%d y=%d down=%s\n"
        "filter: %s\n"
        "texture: %s %dx%d %.2f MB\n"
        "edge-aa: %s\n"
        "display: LVGL RGB565 -> X11\n"
        "mode: Core textured mesh",
        g_live2d.model_name,
        g_live2d.moc_path,
        csmGetDrawableCount(g_live2d.model),
        action_name(g_action),
        g_x11.pointer_x,
        g_x11.pointer_y,
        g_x11.pointer_down ? "yes" : "no",
        texture_filter_name(g_texture_filter),
        texture_runtime_format_name(&g_live2d),
        g_live2d.texture_width[0],
        g_live2d.texture_height[0],
        (double)texture_runtime_bytes(&g_live2d) / (1024.0 * 1024.0),
        edge_aa_name(g_edge_aa));
    lv_label_set_text(g_status_label, status);
}

static int status_label_needs_update(void)
{
    return g_last_status_action != g_action ||
        g_last_status_pointer_x != g_x11.pointer_x ||
        g_last_status_pointer_y != g_x11.pointer_y ||
        g_last_status_pointer_down != g_x11.pointer_down;
}

static void action_button_event_cb(lv_event_t* event)
{
    if (lv_event_get_code(event) != LV_EVENT_CLICKED)
    {
        return;
    }

    uintptr_t action_value = (uintptr_t)lv_event_get_user_data(event);
    g_action = (Live2DAction)action_value;
    update_status_label();
}

static lv_obj_t* create_action_button(lv_obj_t* parent, Live2DAction action)
{
    lv_obj_t* button = lv_button_create(parent);
    lv_obj_set_size(button, 92, 42);
    lv_obj_set_style_radius(button, 6, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x2563eb), 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x1d4ed8), LV_STATE_PRESSED);
    lv_obj_add_event_cb(button, action_button_event_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)action);

    lv_obj_t* label = lv_label_create(button);
    lv_label_set_text(label, action_name(action));
    lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
    lv_obj_center(label);
    return button;
}

static void build_ui(const Live2DModel* live2d)
{
    lv_obj_t* screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x111827), 0);

    lv_obj_t* title = lv_label_create(screen);
    lv_label_set_text(title, "OpenLive2D Live2D on LVGL");
    lv_obj_set_style_text_color(title, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 22);

    lv_obj_t* sub = lv_label_create(screen);
    lv_label_set_text(sub, "Mouse controls gaze. Buttons switch built-in actions.");
    lv_obj_set_style_text_color(sub, lv_color_hex(0xcbd5e1), 0);
    lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, 52);

    g_model_canvas = lv_canvas_create(screen);
    lv_canvas_set_buffer(g_model_canvas, g_model_canvas_buffer, MODEL_CANVAS_WIDTH, MODEL_CANVAS_HEIGHT, LV_COLOR_FORMAT_RGB565);
    lv_obj_align(g_model_canvas, LV_ALIGN_LEFT_MID, 32, 36);
    lv_obj_set_style_border_width(g_model_canvas, 1, 0);
    lv_obj_set_style_border_color(g_model_canvas, lv_color_hex(0x334155), 0);

    g_status_label = lv_label_create(screen);
    (void)live2d;
    lv_obj_set_width(g_status_label, 330);
    lv_label_set_long_mode(g_status_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(g_status_label, lv_color_hex(0xe5e7eb), 0);
    lv_obj_align(g_status_label, LV_ALIGN_RIGHT_MID, -42, -116);
    update_status_label();

    lv_obj_t* actions_label = lv_label_create(screen);
    lv_label_set_text(actions_label, "actions");
    lv_obj_set_style_text_color(actions_label, lv_color_hex(0x93c5fd), 0);
    lv_obj_align(actions_label, LV_ALIGN_RIGHT_MID, -292, 96);

    lv_obj_t* actions = lv_obj_create(screen);
    lv_obj_set_size(actions, 330, 58);
    lv_obj_align(actions, LV_ALIGN_RIGHT_MID, -40, 144);
    lv_obj_set_style_bg_opa(actions, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_opa(actions, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(actions, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < (int)(sizeof(g_available_actions) / sizeof(g_available_actions[0])); ++i)
    {
        lv_obj_t* button = create_action_button(actions, g_available_actions[i]);
        lv_obj_align(button, LV_ALIGN_LEFT_MID, 4 + i * 108, 0);
    }

    lv_obj_t* chips = lv_label_create(screen);
    lv_label_set_text(chips, "Live2D Core   LVGL canvas   X11 visible   textured");
    lv_obj_set_style_text_color(chips, lv_color_hex(0x93c5fd), 0);
    lv_obj_align(chips, LV_ALIGN_BOTTOM_MID, 0, -24);
}

static int parse_seconds(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--seconds") == 0)
        {
            return atoi(argv[i + 1]);
        }
    }
    return 0;
}

static Live2DAction parse_action_arg(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--action") == 0)
        {
            return parse_action_name(argv[i + 1]);
        }
    }
    return LIVE2D_ACTION_IDLE;
}

static TextureFilter parse_filter_arg(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--filter") == 0)
        {
            if (strcmp(argv[i + 1], "nearest") == 0)
            {
                return TEXTURE_FILTER_NEAREST;
            }
            if (strcmp(argv[i + 1], "bilinear") == 0)
            {
                return TEXTURE_FILTER_BILINEAR;
            }
        }
    }
    return TEXTURE_FILTER_BILINEAR;
}

static EdgeAA parse_edge_aa_arg(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--aa") == 0)
        {
            if (strcmp(argv[i + 1], "none") == 0)
            {
                return EDGE_AA_NONE;
            }
            if (strcmp(argv[i + 1], "edge") == 0 || strcmp(argv[i + 1], "edge-smooth") == 0)
            {
                return EDGE_AA_EDGE_SMOOTH;
            }
        }
    }
    return EDGE_AA_EDGE_SMOOTH;
}

static int parse_update_ms_arg(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--update-ms") == 0)
        {
            int value = atoi(argv[i + 1]);
            if (value < 16) value = 16;
            if (value > 1000) value = 1000;
            return value;
        }
    }
    return DEFAULT_MODEL_UPDATE_MS;
}

static const char* parse_action_file_arg(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (strcmp(argv[i], "--action-file") == 0)
        {
            return argv[i + 1];
        }
    }
    return NULL;
}

int main(int argc, char** argv)
{
    int seconds = parse_seconds(argc, argv);
    int model_update_ms = parse_update_ms_arg(argc, argv);
    const char* action_file = parse_action_file_arg(argc, argv);
    g_action = parse_action_arg(argc, argv);
    g_texture_filter = parse_filter_arg(argc, argv);
    g_edge_aa = parse_edge_aa_arg(argc, argv);
    char model_name[128];
    char moc_path[512];

    if (!parse_model_arg(argc, argv, model_name, sizeof(model_name), moc_path, sizeof(moc_path)))
    {
        return 1;
    }

    if (!live2d_load(&g_live2d, model_name, moc_path))
    {
        live2d_destroy(&g_live2d);
        return 1;
    }

    if (action_file)
    {
        g_custom_action_loaded = load_custom_action_file(action_file, &g_custom_action);
        if (!g_custom_action_loaded)
        {
            live2d_destroy(&g_live2d);
            return 1;
        }
    }

    if (!x11_init(&g_x11, WINDOW_WIDTH, WINDOW_HEIGHT))
    {
        live2d_destroy(&g_live2d);
        x11_destroy(&g_x11);
        return 1;
    }

    OpenLive2DLVGLDisplayConfig config = {
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        1,
        OPENLIVE2D_LVGL_PIXEL_FORMAT_RGB565,
        0
    };
    OpenLive2DLVGLDisplayInfo info = openlive2d_lvgl_display_estimate(&config);

    lv_init();
    lv_display_t* display = lv_display_create(WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!display)
    {
        live2d_destroy(&g_live2d);
        return 2;
    }
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, g_draw_buffer, NULL, sizeof(g_draw_buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush_cb);
    config.lv_display = display;

    lv_indev_t* pointer = lv_indev_create();
    if (pointer)
    {
        lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(pointer, pointer_read_cb);
    }

    live2d_draw_textured(&g_live2d);
    build_ui(&g_live2d);
    lv_obj_invalidate(lv_screen_active());

    uint32_t last_tick = now_ms();
    uint32_t start = last_tick;
    uint32_t last_model_update = 0;
    uint32_t last_status_update = start;
    while (!g_x11.close_requested)
    {
        uint32_t now = now_ms();
        uint32_t elapsed = now - last_tick;
        if (elapsed > 0)
        {
            lv_tick_inc(elapsed);
            last_tick = now;
        }
        if (now - last_model_update >= (uint32_t)model_update_ms)
        {
            float pointer_x = ((float)g_x11.pointer_x / (float)(WINDOW_WIDTH - 1)) * 2.0f - 1.0f;
            float pointer_y = 1.0f - ((float)g_x11.pointer_y / (float)(WINDOW_HEIGHT - 1)) * 2.0f;
            if (pointer_x < -1.0f) pointer_x = -1.0f;
            if (pointer_x > 1.0f) pointer_x = 1.0f;
            if (pointer_y < -1.0f) pointer_y = -1.0f;
            if (pointer_y > 1.0f) pointer_y = 1.0f;
            live2d_animate(&g_live2d, now - start, g_action, pointer_x, pointer_y, g_x11.pointer_down);
            double render_start = now_seconds();
            live2d_draw_textured(&g_live2d);
            double render_ms = (now_seconds() - render_start) * 1000.0;
            g_stats.render_ms_total += render_ms;
            if (render_ms > g_stats.render_ms_max)
            {
                g_stats.render_ms_max = render_ms;
            }
            ++g_stats.model_updates;
            lv_obj_invalidate(g_model_canvas);
            last_model_update = now;
        }
        x11_poll(&g_x11);
        if (status_label_needs_update() && now - last_status_update >= 250)
        {
            update_status_label();
            last_status_update = now;
        }
        lv_timer_handler();
        if (seconds > 0 && now - start >= (uint32_t)seconds * 1000u)
        {
            break;
        }
        usleep(5000);
    }

    printf("lvgl_x11_flush_count %u\n", g_x11.flush_count);
    printf("lvgl_x11_frame_bytes %u\n", info.frame_bytes);
    printf("live2d_model %s\n", g_live2d.model_name);
    printf("live2d_moc %s\n", g_live2d.moc_path);
    printf("live2d_drawables %d\n", csmGetDrawableCount(g_live2d.model));
    printf("live2d_action %s\n", action_name(g_action));
    if (g_custom_action_loaded)
    {
        printf("live2d_action_file %s\n", g_custom_action.path);
        printf("live2d_custom_action %s\n", g_custom_action.name);
    }
    printf("live2d_filter %s\n", texture_filter_name(g_texture_filter));
    printf("live2d_texture_format %s\n", texture_runtime_format_name(&g_live2d));
    printf("live2d_texture_count %d\n", g_live2d.texture_count);
    printf("live2d_texture_width %d\n", g_live2d.texture_width[0]);
    printf("live2d_texture_height %d\n", g_live2d.texture_height[0]);
    printf("live2d_texture_runtime_bytes %zu\n", texture_runtime_bytes(&g_live2d));
    printf("live2d_edge_aa %s\n", edge_aa_name(g_edge_aa));
    printf("live2d_update_ms %d\n", model_update_ms);
    printf("live2d_model_updates %u\n", g_stats.model_updates);
    printf("live2d_render_avg_ms %.3f\n", g_stats.model_updates > 0 ? g_stats.render_ms_total / (double)g_stats.model_updates : 0.0);
    printf("live2d_render_max_ms %.3f\n", g_stats.render_ms_max);
    x11_destroy(&g_x11);
    live2d_destroy(&g_live2d);
    return g_x11.flush_count > 0 ? 0 : 3;
}
