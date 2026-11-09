#!/usr/bin/env python3
"""Host sanitizer validation of existing Spine renderer over packaged backgrounds."""
from pathlib import Path
import os,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
SOURCE=r'''
#include "openspine/openspine.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static size_t live,peak;
static void* allocate(size_t n){size_t* p=malloc(n+16);assert(p);*p=n;live+=n;if(live>peak)peak=live;return (char*)p+16;}
static void release(void* b){if(!b)return;size_t* p=(size_t*)((char*)b-16);live-=*p;free(p);}
static uint32_t word(const void* p){uint32_t n;memcpy(&n,p,4);return n;}
static float number(const void* p){float n;memcpy(&n,p,4);return n;}
static unsigned char* readfile(const char* path){FILE* f=fopen(path,"rb");assert(f);fseek(f,0,SEEK_END);size_t n=ftell(f);rewind(f);unsigned char* b=malloc(n);assert(fread(b,1,n,f)==n);fclose(f);return b;}
int main(int argc,char** argv){
 assert(argc==4);unsigned char* b=readfile(argv[1]);unsigned char* bg=readfile(argv[2]);uint32_t lengths[4];const unsigned char* parts[4];size_t offset=96;
 assert(word(b+12)==2);for(int i=0;i<4;++i){lengths[i]=word(b+24+i*4);parts[i]=b+offset;offset+=(lengths[i]+3)&~3u;}
 osp_asset a={parts[0],lengths[0],(const char*)parts[1],lengths[1],{(const uint16_t*)parts[2],parts[3],word(b+16),word(b+20)}};
 osp_set_allocator(allocate,release);osp_player* p=osp_create(&a);assert(p);int actions=osp_animation_count(p);assert(actions>0);
 uint16_t pixels[224*184];
 for(int i=0;i<actions;++i){assert(osp_play(p,i,0));for(int f=0;f<5;++f){
  memcpy(pixels,bg+96,sizeof(pixels));osp_render_over(p,pixels,224,184,number(b+44),number(b+48),number(b+52));
  size_t changed=0,retained=0;for(size_t k=0;k<224*184;++k){uint16_t orig;memcpy(&orig,bg+96+k*2,2);changed+=pixels[k]!=orig;retained+=pixels[k]==orig;}
  assert(changed>100 && retained>1000);osp_update(p,osp_animation_duration(p,i)/4);
 }
 if(!strcmp(osp_animation_name(p,i),"wait")){
  FILE* out=fopen(argv[3],"wb");assert(out);fprintf(out,"P6\n224 184\n255\n");for(size_t k=0;k<224*184;++k){unsigned v=pixels[k];fputc((v>>11)*255/31,out);fputc(((v>>5)&63)*255/63,out);fputc((v&31)*255/31,out);}fclose(out);
 }}
 osp_destroy(p);assert(live==0);printf("actions=%d overlay passed; peak runtime allocations=%zu bytes; cleanup=0\n",actions,peak);free(b);free(bg);return 0;
}
'''
def main():
 runtime=ROOT/'.local/dependencies/esp32-spine/spine21'
 core=ROOT/'core/spine';work=ROOT/'.local/validation/alientek-box3';packages=work/'packages'
 with tempfile.TemporaryDirectory() as directory:
  directory=Path(directory);test=directory/'test.c';test.write_text(SOURCE);exe=directory/'test'
  sources=sorted((runtime/'src/spine').glob('*.c'))+[core/'common/runtime/SkeletonBinary.c',core/'common/runtime/player.c',core/'common/renderers/software/raster.c',test]
  command=['clang','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-Wno-misleading-indentation']
  for include in (runtime/'include',core/'include',core/'common/runtime',core/'common/renderers/software'):command+=['-I',str(include)]
  subprocess.run(command+list(map(str,sources))+['-lm','-o',str(exe)],check=True)
  for name in ('rikka','rikka_yurine'):
   subprocess.run([str(exe),str(packages/(name+'.pet')),str(packages/'room.pet'),str(work/(name+'-room.ppm'))],env={**os.environ,'UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1'},check=True)
if __name__=='__main__':main()
