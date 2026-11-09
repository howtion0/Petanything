#ifndef SPINE_LVGL_WIDGET_H
#define SPINE_LVGL_WIDGET_H
#include <lvgl.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct sl_player sl_player;
/* All calls on LVGL thread. JSON and binary skeletons supported. */
sl_player *sl_create(lv_obj_t *parent,int width,int height,const char *atlas,const char *skeleton,const char *animation,char *error,unsigned error_size);
/* Return 1 on success, 0 if player/skin is invalid. Call sl_update to redraw. */
int sl_set_skin(sl_player *,const char *name);
void sl_transform(sl_player *,float x,float y,float scale);
void sl_update(sl_player *,float dt);
void sl_destroy(sl_player *); /* Call before deleting parent/display. */
#ifdef __cplusplus
}
#endif
#endif
