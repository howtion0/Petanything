#include "raster.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
    unsigned char rgba[]={255,0,0,128};sl_texture tex={1,1,0,rgba};
    sl_vertex a[3]={{0,0,0,0,0xffffffff,0},{4,0,0,0,0xffffffff,0},{4,4,0,0,0xffffffff,0}};
    sl_vertex b[3]={{0,0,0,0,0xffffffff,0},{4,4,0,0,0xffffffff,0},{0,4,0,0,0xffffffff,0}};
    uint32_t guard[18];for(int i=0;i<18;i++)guard[i]=0xff000000;
    guard[0]=guard[17]=0x12345678;
    sl_triangle(guard+1,4,4,&tex,a,0);sl_triangle(guard+1,4,4,&tex,b,0);
    for(int i=1;i<=16;i++)CHECK(guard[i]==0xff800000); /* Shared edge blended exactly once. */
    CHECK(guard[0]==0x12345678&&guard[17]==0x12345678);
    sl_vertex t=b[0];b[0]=b[2];b[2]=t;
    uint32_t reverse[16]={0};sl_triangle(reverse,4,4,&tex,b,0);CHECK(reverse[12]==0xff800000);
    unsigned char pma[]={128,0,0,128};tex.rgba=pma;tex.pma=1;
    uint32_t dst[16]={0};sl_triangle(dst,4,4,&tex,a,0);CHECK(dst[3]==0xff800000);
    tex.pma=0;tex.rgba=rgba;
    for(int mode=1;mode<=3;mode++){
        for(int i=0;i<16;i++)dst[i]=0xff808080;
        sl_triangle(dst,4,4,&tex,a,mode);
        CHECK(dst[3]==(mode==1?0xffff8080:mode==2?0xff804040:0xffc08080));
    }
    a[0].x=-100000;a[0].y=-100000;sl_triangle(guard+1,4,4,&tex,a,0);
    CHECK(guard[0]==0x12345678&&guard[17]==0x12345678);
    puts("raster: shared edges, winding, PMA, blend modes and clipping passed");return 0;
}
