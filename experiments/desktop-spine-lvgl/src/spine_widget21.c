/* Legacy Spine 2.1 C adapter for the same LVGL widget interface. */
#include "spine_widget.h"
#include "raster.h"
#include "spine21/SkeletonBinary.h"
#include <spine/extension.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
struct sl_player {
    spAtlas *atlas; spSkeletonData *data; spSkeleton *skeleton;
    spAnimationStateData *state_data; spAnimationState *state;
    uint32_t *pixels; float *vertices; size_t capacity;
    lv_image_dsc_t image; lv_obj_t *obj;
    int width,height; float x,y,scale;
};
void _spAtlasPage_createTexture(spAtlasPage *page,const char *path) {
    sl_texture *t=calloc(1,sizeof(*t)); int channels;
    t->rgba=stbi_load(path,&t->width,&t->height,&channels,4);
    t->pma=getenv("SL_PMA") ? atoi(getenv("SL_PMA")) : 1;
    if(!t->rgba){fprintf(stderr,"PNG failed: %s\n",path);free(t);return;}
    page->rendererObject=t;page->width=t->width;page->height=t->height;
}
void _spAtlasPage_disposeTexture(spAtlasPage *page) {
    sl_texture *t=page->rendererObject;if(t){stbi_image_free((void*)t->rgba);free(t);}
}
char *_spUtil_readFile(const char *path,int *length){return _readFile(path,length);}
void sl_destroy(sl_player *p){
    if(!p)return;
    if(p->obj){lv_obj_delete(p->obj);lv_image_cache_drop(&p->image);}
    if(p->state)spAnimationState_dispose(p->state);
    if(p->state_data)spAnimationStateData_dispose(p->state_data);
    if(p->skeleton)spSkeleton_dispose(p->skeleton);
    if(p->data)spSkeletonData_dispose(p->data);
    if(p->atlas)spAtlas_dispose(p->atlas);
    free(p->vertices);free(p->pixels);free(p);
}
sl_player *sl_create(lv_obj_t *parent,int w,int h,const char *atlas,const char *skel,const char *anim,char *error,unsigned error_size){
    sl_player *p=calloc(1,sizeof(*p));
    if(!p)return NULL;
    p->width=w;p->height=h;p->scale=1;
    p->atlas=spAtlas_createFromFile(atlas,NULL);
    if(!p->atlas||!p->atlas->pages){snprintf(error,error_size,"Atlas failed");goto fail;}
    for(spAtlasPage *page=p->atlas->pages;page;page=page->next)if(!page->rendererObject){snprintf(error,error_size,"Missing texture");goto fail;}
    spSkeletonBinary *reader=spSkeletonBinary_create(p->atlas);
    p->data=spSkeletonBinary_readSkeletonDataFile(reader,skel);spSkeletonBinary_dispose(reader);
    if(!p->data){snprintf(error,error_size,"Skeleton failed");goto fail;}
    printf("Spine %s: %d bones, %d slots\nAnimations:",p->data->version,p->data->bonesCount,p->data->slotsCount);
    for(int i=0;i<p->data->animationsCount;i++)printf(" %s(%.2fs)",p->data->animations[i]->name,p->data->animations[i]->duration);
    puts("");fflush(stdout);
    if(!spSkeletonData_findAnimation(p->data,anim)){snprintf(error,error_size,"Animation not found: %s",anim);goto fail;}
    p->skeleton=spSkeleton_create(p->data);p->state_data=spAnimationStateData_create(p->data);p->state=spAnimationState_create(p->state_data);
    spAnimationState_setAnimationByName(p->state,0,anim,1);
    p->pixels=calloc((size_t)w*h,sizeof(uint32_t));
    p->image.header.magic=LV_IMAGE_HEADER_MAGIC;p->image.header.cf=LV_COLOR_FORMAT_XRGB8888;
    p->image.header.w=w;p->image.header.h=h;p->image.header.stride=w*4;
    p->image.data_size=w*h*4;p->image.data=(uint8_t*)p->pixels;
    p->obj=lv_image_create(parent);lv_image_set_src(p->obj,&p->image);return p;
fail: sl_destroy(p);return NULL;
}
void sl_transform(sl_player *p,float x,float y,float scale){if(p){p->x=x;p->y=y;p->scale=scale;}}
int sl_set_skin(sl_player *p,const char *name){if(!p||!spSkeletonData_findSkin(p->data,name))return 0;spSkeleton_setSkinByName(p->skeleton,name);spSkeleton_setSlotsToSetupPose(p->skeleton);return 1;}
static unsigned channel(float v){return (unsigned)(fminf(1,fmaxf(0,v))*255+.5f);}
void sl_update(sl_player *p,float dt){
    if(!p||!isfinite(dt)||dt<0)return;
    spAnimationState_update(p->state,dt);spAnimationState_apply(p->state,p->skeleton);
    spSkeleton_update(p->skeleton,dt);spSkeleton_updateWorldTransform(p->skeleton);
    for(int i=0;i<p->width*p->height;i++)p->pixels[i]=0xff182431;
    for(int s=0;s<p->skeleton->slotsCount;s++){
        spSlot *slot=p->skeleton->drawOrder[s];spAttachment *a=slot->attachment;
        if(!a)continue;
        float *uv=NULL,r=1,g=1,b=1,alpha=1;int count=0,n=0,*indices=NULL;void *region=NULL;
        int quad[]={0,1,2,2,3,0};
        if(a->type==SP_ATTACHMENT_REGION){spRegionAttachment *m=(void*)a;n=8;uv=m->uvs;indices=quad;count=6;region=m->rendererObject;r=m->r;g=m->g;b=m->b;alpha=m->a;}
        else if(a->type==SP_ATTACHMENT_MESH){spMeshAttachment *m=(void*)a;n=m->verticesCount;uv=m->uvs;indices=m->triangles;count=m->trianglesCount;region=m->rendererObject;r=m->r;g=m->g;b=m->b;alpha=m->a;}
        else if(a->type==SP_ATTACHMENT_SKINNED_MESH){spSkinnedMeshAttachment *m=(void*)a;n=m->uvsCount;uv=m->uvs;indices=m->triangles;count=m->trianglesCount;region=m->rendererObject;r=m->r;g=m->g;b=m->b;alpha=m->a;}
        else continue;
        if(!region||n<=0)continue;
        if((size_t)n>p->capacity){float *v=realloc(p->vertices,n*sizeof(float));if(!v)return;p->vertices=v;p->capacity=n;}
        if(a->type==SP_ATTACHMENT_REGION)spRegionAttachment_computeWorldVertices((void*)a,slot->bone,p->vertices);
        else if(a->type==SP_ATTACHMENT_MESH)spMeshAttachment_computeWorldVertices((void*)a,slot,p->vertices);
        else spSkinnedMeshAttachment_computeWorldVertices((void*)a,slot,p->vertices);
        uint32_t color=(channel(alpha*slot->a*p->skeleton->a)<<24)|(channel(r*slot->r*p->skeleton->r)<<16)|(channel(g*slot->g*p->skeleton->g)<<8)|channel(b*slot->b*p->skeleton->b);
        sl_texture *texture=((spAtlasRegion*)region)->page->rendererObject;
        for(int i=0;i+2<count;i+=3){sl_vertex v[3];int valid=1;
            for(int j=0;j<3;j++){int k=indices[i+j]*2;if(k<0||k+1>=n){valid=0;break;}v[j]=(sl_vertex){p->x+p->vertices[k]*p->scale,p->y-p->vertices[k+1]*p->scale,uv[k],uv[k+1],color,0};}
            if(valid)sl_triangle(p->pixels,p->width,p->height,texture,v,slot->data->additiveBlending);
        }
    }
    lv_image_cache_drop(&p->image);lv_obj_invalidate(p->obj);
}
