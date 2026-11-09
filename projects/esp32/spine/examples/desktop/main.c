#include "openspine/openspine.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
static void *read_asset(const char *path,size_t *n){FILE *f=fopen(path,"rb");if(!f)exit(2);fseek(f,0,SEEK_END);*n=ftell(f);rewind(f);void *p=malloc(*n);if(fread(p,1,*n,f)!=*n)exit(2);fclose(f);return p;}
static char base[256];
static const char *asset_root;
static void *part(const char *name,size_t *n){char p[512];snprintf(p,sizeof(p),"%s/%s/%s",asset_root,base,name);return read_asset(p,n);}
int main(int argc,char **argv){asset_root=getenv("OPENSPINE_ASSETS_DIR");if(!asset_root)asset_root="../../../.local/assets/esp32-spine";snprintf(base,sizeof(base),"%s",argc>1?argv[1]:"yurine");osp_asset a={0};size_t n;char skeleton[256],atlas[256];snprintf(skeleton,sizeof(skeleton),"%s.%s",base,strcmp(base,"yurine")?"json":"skel");snprintf(atlas,sizeof(atlas),"%s.atlas",base);a.skeleton=part(skeleton,&a.skeleton_size);a.atlas=part(atlas,&a.atlas_size);a.texture.rgb565=part("texture.rgb565",&n);a.texture.a8=part("texture.a8",&n);a.texture.width=argc>2?atoi(argv[2]):1024;a.texture.height=argc>3?atoi(argv[3]):128;osp_player *p=osp_create(&a);if(!p)return 1;
 float all[4]={1e20,1e20,-1e20,-1e20};
 for(int i=0;i<osp_animation_count(p);i++){osp_play(p,i,0);float duration=osp_animation_duration(p,i);for(int f=0;f<=(int)ceilf(duration*60);f++){float b[4];osp_bounds(p,b);for(int k=0;k<2;k++)all[k]=fminf(all[k],b[k]);for(int k=2;k<4;k++)all[k]=fmaxf(all[k],b[k]);osp_update(p,1.0f/60);}printf("%s %.3fs verified\n",osp_animation_name(p,i),duration);}
 float scale=fminf(400/(all[2]-all[0]),300/(all[3]-all[1]));float x=224-(all[0]+all[2])*.5f*scale,y=188-(all[1]+all[3])*.5f*scale;
 /* Requested Rikka enlargement, anchored near the standing character's feet. */
 if(!strcmp(base,"rikka_yurine")){scale*=1.3f;x=224+(x-224)*1.3f;y=250+(y-250)*1.3f;}
 printf("FIT %.5f %.5f %.5f bounds %.2f %.2f %.2f %.2f\n",scale,x,y,all[0],all[1],all[2],all[3]);
 char fit[512];snprintf(fit,sizeof(fit),"%s/%s/fit.h",asset_root,base);FILE *cfg=fopen(fit,"w");fprintf(cfg,"#define YURINE_SCALE %.7ff\n#define YURINE_X %.7ff\n#define YURINE_Y %.7ff\n",scale,x,y);fclose(cfg);
 uint16_t *pixels=malloc(448*368*2);
 for(int i=0;i<osp_animation_count(p);i++){osp_play(p,i,0);osp_update(p,osp_animation_duration(p,i)*.5f);osp_render(p,pixels,448,368,x,y,scale,0x0863);char path[256];snprintf(path,sizeof(path),"logs/%s-%s.ppm",base,osp_animation_name(p,i));FILE *f=fopen(path,"wb");fprintf(f,"P6\n448 368\n255\n");for(int k=0;k<448*368;k++){unsigned v=pixels[k];fputc((v>>11)*255/31,f);fputc(((v>>5)&63)*255/63,f);fputc((v&31)*255/31,f);}fclose(f);}
 if(argc>4){
  FILE *raw=fopen(argv[4],"wb");if(!raw)return 2;
  /* Preview stream: per animation, NUL-terminated name, uint32 frame count,
     then frame pixels in native little-endian RGB565, fixed 448x368 at 20 Hz. */
  for(int i=0;i<osp_animation_count(p);i++){
   const char *name=osp_animation_name(p,i);uint32_t count=(uint32_t)ceilf(osp_animation_duration(p,i)*20)+1;
   fwrite(name,1,strlen(name)+1,raw);fwrite(&count,4,1,raw);osp_play(p,i,0);
   for(uint32_t f=0;f<count;f++){osp_render(p,pixels,448,368,x,y,scale,0x0863);fwrite(pixels,2,448*368,raw);osp_update(p,.05f);}
  }fclose(raw);
 }
 osp_destroy(p);free(pixels);free((void*)a.skeleton);free((void*)a.atlas);free((void*)a.texture.rgb565);free((void*)a.texture.a8);return 0;}
