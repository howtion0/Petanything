#include "openspine/openspine.h"
#include "SkeletonBinary.h"
#include "raster.h"
#include <spine/extension.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
struct osp_player {spAtlas *atlas;spSkeletonData *data;spSkeleton *skeleton;spAnimation *animation;float time;int loop;osp_texture texture;float *vertices;size_t capacity;uint16_t *pixels;int width,height;float x,y,scale;int bounds_only;float *bounds_out;};
void osp_set_allocator(void *(*alloc)(size_t),void (*release)(void*)){_setMalloc(alloc);_setFree(release);}
void _spAtlasPage_createTexture(spAtlasPage *page,const char *path){(void)path;osp_texture *t=page->atlas->rendererObject;page->rendererObject=t;page->width=t->width;page->height=t->height;}
void _spAtlasPage_disposeTexture(spAtlasPage *page){(void)page;}
char *_spUtil_readFile(const char *path,int *length){(void)path;*length=0;return NULL;}
void osp_destroy(osp_player *p){if(!p)return;if(p->skeleton)spSkeleton_dispose(p->skeleton);if(p->data)spSkeletonData_dispose(p->data);if(p->atlas)spAtlas_dispose(p->atlas);FREE(p->vertices);FREE(p);}
osp_player *osp_create(const osp_asset *a){
 if(!a||!a->skeleton||a->skeleton_size<40||!a->atlas||!a->texture.rgb565||!a->texture.a8)return NULL;
 osp_player *p=CALLOC(osp_player,1);if(!p)return NULL;p->texture=a->texture;
 p->atlas=spAtlas_create(a->atlas,(int)a->atlas_size,"",&p->texture);if(!p->atlas)goto fail;
 if(((const unsigned char*)a->skeleton)[0]=='{'){
  char *json=MALLOC(char,a->skeleton_size+1);if(!json)goto fail;memcpy(json,a->skeleton,a->skeleton_size);json[a->skeleton_size]=0;
  spSkeletonJson *r=spSkeletonJson_create(p->atlas);p->data=spSkeletonJson_readSkeletonData(r,json);spSkeletonJson_dispose(r);FREE(json);
 }else{
 spSkeletonBinary *r=spSkeletonBinary_create(p->atlas);r->rawdata=(char*)a->skeleton;r->reader=r->rawdata;r->cache=CALLOC(char*,5120);r->cacheIndex=0;
 p->data=spSkeletonBinary_readSkeletonData(r);
 for(int i=0;i<r->cacheIndex;i++)FREE(r->cache[i]);FREE(r->cache);spSkeletonBinary_dispose(r);
 }
 if(!p->data)goto fail;p->skeleton=spSkeleton_create(p->data);
 p->capacity=8;
 for(int k=0;k<p->data->skinsCount;k++)for(int s=0;s<p->data->slotsCount;s++)for(int n=0;;n++){
 const char *name=spSkin_getAttachmentName(p->data->skins[k],s,n);if(!name)break;
 spAttachment *a=spSkin_getAttachment(p->data->skins[k],s,name);int count=0;
 if(a->type==SP_ATTACHMENT_MESH)count=((spMeshAttachment*)a)->verticesCount;
 if(a->type==SP_ATTACHMENT_SKINNED_MESH)count=((spSkinnedMeshAttachment*)a)->uvsCount;
 if((size_t)count>p->capacity)p->capacity=count;
 }
 p->vertices=MALLOC(float,p->capacity);if(!p->vertices)goto fail;osp_play(p,0,1);return p;
fail:osp_destroy(p);return NULL;
}
int osp_animation_count(const osp_player *p){return p?p->data->animationsCount:0;}
const char *osp_animation_name(const osp_player *p,int i){return p&&i>=0&&i<p->data->animationsCount?p->data->animations[i]->name:NULL;}
float osp_animation_duration(const osp_player *p,int i){return osp_animation_name(p,i)?p->data->animations[i]->duration:0;}
int osp_play(osp_player *p,int i,int loop){if(!osp_animation_name(p,i))return 0;p->animation=p->data->animations[i];p->time=0;p->loop=loop;spSkeleton_setToSetupPose(p->skeleton);osp_update(p,0);return 1;}
void osp_update(osp_player *p,float dt){if(!p||!isfinite(dt)||dt<0)return;float last=p->time;p->time+=dt;spAnimation_apply(p->animation,p->skeleton,last,p->time,p->loop,NULL,NULL);spSkeleton_update(p->skeleton,dt);spSkeleton_updateWorldTransform(p->skeleton);}
static unsigned channel(float v){return (unsigned)(fminf(1,fmaxf(0,v))*255+.5f);}
static void triangle_dispatch(osp_player *p,uint16_t *dst,int w,int h,const osp_texture *t,const osp_vertex v[3],int blend){
 if(p->bounds_only){for(int j=0;j<3;j++){p->bounds_out[0]=fminf(p->bounds_out[0],v[j].x);p->bounds_out[1]=fminf(p->bounds_out[1],v[j].y);p->bounds_out[2]=fmaxf(p->bounds_out[2],v[j].x);p->bounds_out[3]=fmaxf(p->bounds_out[3],v[j].y);}return;}osp_triangle(dst,w,h,t,v,blend);
}
#define osp_triangle(dst,w,h,t,v,b) triangle_dispatch(p,dst,w,h,t,v,b)
void osp_render_over(osp_player *p,uint16_t *pixels,int width,int height,float x,float y,float scale){
 p->pixels=pixels;p->width=width;p->height=height;p->x=x;p->y=y;p->scale=scale;

#include "draw.inc"
}
void osp_render(osp_player *p,uint16_t *pixels,int width,int height,float x,float y,float scale,uint16_t background){
 if(!p)return;
 if(!p->bounds_only){if(!pixels||width<=0||height<=0)return;for(int i=0;i<width*height;i++)pixels[i]=background;}
 osp_render_over(p,pixels,width,height,x,y,scale);
}
void osp_bounds(osp_player *p,float b[4]){b[0]=b[1]=1e20f;b[2]=b[3]=-1e20f;p->bounds_only=1;p->bounds_out=b;osp_render(p,NULL,0,0,0,0,1,0);p->bounds_only=0;}
