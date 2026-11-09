#include <spine/spine.h>
#include "SkeletonBinary.h"
#include "openspine/openspine.h"
#include <stdio.h>
#include <stdlib.h>
static char *readall(const char *p,int *n){FILE*f=fopen(p,"rb");if(!f)exit(2);fseek(f,0,2);*n=ftell(f);rewind(f);char*b=calloc(*n+1,1);fread(b,1,*n,f);fclose(f);return b;}
int main(void){const char *root=getenv("OPENSPINE_ASSETS_DIR");if(!root)root="../../../.local/assets/esp32-spine";char atlaspath[1024],skelpath[1024];snprintf(atlaspath,sizeof(atlaspath),"%s/yurine/yurine.atlas",root);snprintf(skelpath,sizeof(skelpath),"%s/yurine/yurine.skel",root);int n;char*a=readall(atlaspath,&n);osp_texture t={0};t.width=1024;t.height=128;spAtlas*atlas=spAtlas_create(a,n,"",&t);spSkeletonBinary*r=spSkeletonBinary_create(atlas);r->rawdata=readall(skelpath,&n);r->reader=r->rawdata;r->cache=calloc(5120,sizeof(char*));spSkeletonData*d=spSkeletonBinary_readSkeletonData(r);
for(int i=0;i<d->bonesCount;i++){spBoneData*b=d->bones[i];printf("B %d %s parent=%s xy=%.2f,%.2f rot=%.2f scale=%.2f,%.2f\n",i,b->name,b->parent?b->parent->name:"-",b->x,b->y,b->rotation,b->scaleX,b->scaleY);}
for(int i=0;i<d->slotsCount;i++){spSlotData*s=d->slots[i];printf("S %d %s bone=%s default=%s\n",i,s->name,s->boneData->name,s->attachmentName?s->attachmentName:"-");for(int j=0;;j++){const char*n=spSkin_getAttachmentName(d->defaultSkin,i,j);if(!n)break;spAttachment*a=spSkin_getAttachment(d->defaultSkin,i,n);printf(" A %s type=%d\n",n,a->type);}}
return 0;}
