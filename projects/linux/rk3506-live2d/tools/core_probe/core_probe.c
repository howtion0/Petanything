#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Live2DCubismCore.h"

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

static int read_file(const char* path, void** out_buffer, size_t* out_size)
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

    void* buffer = aligned_malloc_local(csmAlignofMoc, (size_t)file_size);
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

static uint32_t hash_u32(uint32_t hash, uint32_t value)
{
    hash ^= value;
    hash *= 16777619u;
    return hash;
}

static uint32_t hash_float(uint32_t hash, float value)
{
    union
    {
        float f;
        uint32_t u;
    } bits;
    bits.f = value;
    return hash_u32(hash, bits.u);
}

static void print_drawables(csmModel* model)
{
    int drawable_count = csmGetDrawableCount(model);
    const int* render_orders = csmGetRenderOrders(model);
    const int* texture_indices = csmGetDrawableTextureIndices(model);
    const int* vertex_counts = csmGetDrawableVertexCounts(model);
    const int* index_counts = csmGetDrawableIndexCounts(model);
    const unsigned short** indices = csmGetDrawableIndices(model);
    const float* opacities = csmGetDrawableOpacities(model);
    const csmVector2** vertices = csmGetDrawableVertexPositions(model);
    const csmVector2** uvs = csmGetDrawableVertexUvs(model);
    const int* mask_counts = csmGetDrawableMaskCounts(model);
    const int** masks = csmGetDrawableMasks(model);
    const int* blend_modes = csmGetDrawableBlendModes(model);
    const csmVector4* multiply_colors = csmGetDrawableMultiplyColors(model);
    const csmVector4* screen_colors = csmGetDrawableScreenColors(model);
    const unsigned char* dynamic_flags = csmGetDrawableDynamicFlags(model);
    const unsigned char* constant_flags = csmGetDrawableConstantFlags(model);

    printf("drawable_count %d\n", drawable_count);

    uint32_t all_hash = 2166136261u;
    for (int i = 0; i < drawable_count; ++i)
    {
        float min_x = INFINITY;
        float min_y = INFINITY;
        float max_x = -INFINITY;
        float max_y = -INFINITY;
        uint32_t vertex_hash = 2166136261u;
        uint32_t uv_hash = 2166136261u;
        uint32_t index_hash = 2166136261u;
        uint32_t mask_hash = 2166136261u;

        for (int v = 0; v < vertex_counts[i]; ++v)
        {
            float x = vertices[i][v].X;
            float y = vertices[i][v].Y;
            float u = uvs[i][v].X;
            float vv = uvs[i][v].Y;
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
            vertex_hash = hash_float(vertex_hash, x);
            vertex_hash = hash_float(vertex_hash, y);
            uv_hash = hash_float(uv_hash, u);
            uv_hash = hash_float(uv_hash, vv);
        }

        for (int k = 0; k < index_counts[i]; ++k)
        {
            index_hash = hash_u32(index_hash, indices[i][k]);
        }

        for (int k = 0; k < mask_counts[i]; ++k)
        {
            mask_hash = hash_u32(mask_hash, (uint32_t)masks[i][k]);
        }

        all_hash = hash_u32(all_hash, vertex_hash);
        all_hash = hash_u32(all_hash, uv_hash);
        all_hash = hash_u32(all_hash, index_hash);
        all_hash = hash_u32(all_hash, mask_hash);
        all_hash = hash_float(all_hash, opacities[i]);
        all_hash = hash_u32(all_hash, (uint32_t)render_orders[i]);
        all_hash = hash_u32(all_hash, (uint32_t)blend_modes[i]);
        all_hash = hash_float(all_hash, multiply_colors[i].X);
        all_hash = hash_float(all_hash, multiply_colors[i].Y);
        all_hash = hash_float(all_hash, multiply_colors[i].Z);
        all_hash = hash_float(all_hash, multiply_colors[i].W);
        all_hash = hash_float(all_hash, screen_colors[i].X);
        all_hash = hash_float(all_hash, screen_colors[i].Y);
        all_hash = hash_float(all_hash, screen_colors[i].Z);
        all_hash = hash_float(all_hash, screen_colors[i].W);

        if (i < 16 || i == drawable_count - 1)
        {
            printf("d %03d ro %d tex %d vc %d ic %d op %.6f mask %d blend %d dyn 0x%02x const 0x%02x bbox %.6f %.6f %.6f %.6f mul %.6f %.6f %.6f %.6f scr %.6f %.6f %.6f %.6f vh %08x uvh %08x ih %08x mh %08x\n",
                i,
                render_orders[i],
                texture_indices[i],
                vertex_counts[i],
                index_counts[i],
                opacities[i],
                mask_counts[i],
                blend_modes[i],
                dynamic_flags[i],
                constant_flags[i],
                min_x,
                min_y,
                max_x,
                max_y,
                multiply_colors[i].X,
                multiply_colors[i].Y,
                multiply_colors[i].Z,
                multiply_colors[i].W,
                screen_colors[i].X,
                screen_colors[i].Y,
                screen_colors[i].Z,
                screen_colors[i].W,
                vertex_hash,
                uv_hash,
                index_hash,
                mask_hash);
        }
    }

    printf("drawable_all_hash %08x\n", all_hash);
}

int main(int argc, char** argv)
{
    int full_output = 0;
    int reset_before_update = 0;
    int reset_after_update = 0;
    while (argc >= 2 && strncmp(argv[1], "--", 2) == 0)
    {
        if (strcmp(argv[1], "--full") == 0)
        {
            full_output = 1;
        }
        else if (strcmp(argv[1], "--reset-before-update") == 0)
        {
            reset_before_update = 1;
        }
        else if (strcmp(argv[1], "--reset-after-update") == 0)
        {
            reset_after_update = 1;
        }
        else
        {
            fprintf(stderr, "unknown option: %s\n", argv[1]);
            return 2;
        }
        ++argv;
        --argc;
    }

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s [--full] [--reset-before-update] [--reset-after-update] model.moc3 [param=value ...]\n", argv[0]);
        return 2;
    }

    void* moc_buffer = NULL;
    size_t moc_size = 0;
    if (!read_file(argv[1], &moc_buffer, &moc_size))
    {
        return 1;
    }

    printf("core_version %08x\n", csmGetVersion());
    printf("moc_version %u\n", csmGetMocVersion(moc_buffer, (unsigned int)moc_size));
    printf("moc_consistency %d\n", csmHasMocConsistency(moc_buffer, (unsigned int)moc_size));

    csmMoc* moc = csmReviveMocInPlace(moc_buffer, (unsigned int)moc_size);
    if (!moc)
    {
        fprintf(stderr, "csmReviveMocInPlace failed\n");
        aligned_free_local(moc_buffer);
        return 1;
    }

    unsigned int model_size = csmGetSizeofModel(moc);
    void* model_buffer = aligned_malloc_local(csmAlignofModel, model_size);
    if (!model_buffer)
    {
        aligned_free_local(moc_buffer);
        return 1;
    }

    csmModel* model = csmInitializeModelInPlace(moc, model_buffer, model_size);
    if (!model)
    {
        fprintf(stderr, "csmInitializeModelInPlace failed\n");
        aligned_free_local(model_buffer);
        aligned_free_local(moc_buffer);
        return 1;
    }

    int parameter_count = csmGetParameterCount(model);
    const char** parameter_ids = csmGetParameterIds(model);
    float* parameter_values = csmGetParameterValues(model);
    const float* parameter_defaults = csmGetParameterDefaultValues(model);
    for (int i = 0; i < parameter_count; ++i)
    {
        parameter_values[i] = parameter_defaults[i];
    }

    for (int arg = 2; arg < argc; ++arg)
    {
        char* eq = strchr(argv[arg], '=');
        if (!eq)
        {
            continue;
        }
        *eq = '\0';
        float value = (float)atof(eq + 1);
        for (int i = 0; i < parameter_count; ++i)
        {
            if (strcmp(parameter_ids[i], argv[arg]) == 0)
            {
                parameter_values[i] = value;
                printf("set_param %s %.6f\n", argv[arg], value);
                break;
            }
        }
    }

    if (reset_before_update)
    {
        csmResetDrawableDynamicFlags(model);
    }

    csmUpdateModel(model);

    if (reset_after_update)
    {
        csmResetDrawableDynamicFlags(model);
    }

    csmVector2 canvas_size;
    csmVector2 canvas_origin;
    float pixels_per_unit = 0.0f;
    csmReadCanvasInfo(model, &canvas_size, &canvas_origin, &pixels_per_unit);
    printf("canvas %.6f %.6f origin %.6f %.6f ppu %.6f\n",
        canvas_size.X,
        canvas_size.Y,
        canvas_origin.X,
        canvas_origin.Y,
        pixels_per_unit);
    printf("parameters %d parts %d offscreens %d model_size %u\n",
        parameter_count,
        csmGetPartCount(model),
        csmGetOffscreenCount(model),
        model_size);

    if (full_output)
    {
        const float* parameter_minimums = csmGetParameterMinimumValues(model);
        const float* parameter_maximums = csmGetParameterMaximumValues(model);
        const float* parameter_defaults = csmGetParameterDefaultValues(model);
        printf("BEGIN_PARAMS\n");
        for (int i = 0; i < parameter_count; ++i)
        {
            printf("P %d %s %.9g %.9g %.9g %.9g\n",
                i,
                parameter_ids[i],
                parameter_minimums[i],
                parameter_maximums[i],
                parameter_defaults[i],
                parameter_values[i]);
        }
        printf("END_PARAMS\n");
    }

    print_drawables(model);

    if (full_output)
    {
        int drawable_count = csmGetDrawableCount(model);
        const int* vertex_counts = csmGetDrawableVertexCounts(model);
        const csmVector2** vertices = csmGetDrawableVertexPositions(model);
        const float* opacities = csmGetDrawableOpacities(model);
        const int* render_orders = csmGetRenderOrders(model);
        printf("BEGIN_FULL\n");
        for (int d = 0; d < drawable_count; ++d)
        {
            printf("F d %d ro %d op %.9g vc %d\n", d, render_orders[d], opacities[d], vertex_counts[d]);
            for (int v = 0; v < vertex_counts[d]; ++v)
            {
                printf("V %d %d %.9g %.9g\n", d, v, vertices[d][v].X, vertices[d][v].Y);
            }
        }
        printf("END_FULL\n");
    }

    aligned_free_local(model_buffer);
    aligned_free_local(moc_buffer);
    return 0;
}
