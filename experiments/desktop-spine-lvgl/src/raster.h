#ifndef SPINE_LVGL_RASTER_H
#define SPINE_LVGL_RASTER_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { int width, height, pma; const unsigned char *rgba; } sl_texture;
typedef struct { float x,y,u,v; uint32_t light,dark; } sl_vertex;
/* Opaque native 0xFFRRGGBB target. blend: normal=0, additive=1, multiply=2, screen=3. */
void sl_triangle(uint32_t *dst,int width,int height,const sl_texture *tex,const sl_vertex vertices[3],int blend);
#ifdef __cplusplus
}
#endif
#endif
