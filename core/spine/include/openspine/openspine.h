#ifndef OPENSPINE_H
#define OPENSPINE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct osp_player osp_player;
typedef struct {const uint16_t *rgb565;const uint8_t *a8;int width,height;} osp_texture;
typedef struct {const void *skeleton;size_t skeleton_size;const char *atlas;size_t atlas_size;osp_texture texture;} osp_asset;
/* Configure once before creating players. The runtime allocator is process-wide. */
void osp_set_allocator(void *(*alloc)(size_t),void (*release)(void*));
osp_player *osp_create(const osp_asset *asset);
void osp_destroy(osp_player *p);
int osp_animation_count(const osp_player *p);
const char *osp_animation_name(const osp_player *p,int index);
float osp_animation_duration(const osp_player *p,int index);
int osp_play(osp_player *p,int index,int loop);
void osp_update(osp_player *p,float seconds);
void osp_render(osp_player *p,uint16_t *pixels,int width,int height,float x,float y,float scale,uint16_t background);
/* Draw onto caller-owned background without clearing. Same pixel/alpha semantics. */
void osp_render_over(osp_player *p,uint16_t *pixels,int width,int height,float x,float y,float scale);
void osp_bounds(osp_player *p,float bounds[4]);
#ifdef __cplusplus
}
#endif
#endif
