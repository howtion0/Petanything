#include "raster.h"
#include <math.h>
static float edge(osp_vertex a,osp_vertex b,float x,float y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
static int tl(osp_vertex a,osp_vertex b){return b.y<a.y||(b.y==a.y&&b.x>a.x);}
static int clamp(int x,int max){return x<0?0:x>max?max:x;}
void osp_triangle(uint16_t *dst,int width,int height,const osp_texture *tex,const osp_vertex in[3],int blend){
 osp_vertex v[3]={in[0],in[1],in[2]};float area=edge(v[0],v[1],v[2].x,v[2].y);if(!isfinite(area)||fabsf(area)<1e-5f)return;
 if(area<0){osp_vertex t=v[1];v[1]=v[2];v[2]=t;area=-area;}float inv=1/area;
 int x0=clamp((int)floorf(fminf(v[0].x,fminf(v[1].x,v[2].x))),width-1),x1=clamp((int)ceilf(fmaxf(v[0].x,fmaxf(v[1].x,v[2].x))),width-1);
 int y0=clamp((int)floorf(fminf(v[0].y,fminf(v[1].y,v[2].y))),height-1),y1=clamp((int)ceilf(fmaxf(v[0].y,fmaxf(v[1].y,v[2].y))),height-1);
 float dx[3]={v[1].y-v[2].y,v[2].y-v[0].y,v[0].y-v[1].y};
 int top[3]={tl(v[1],v[2]),tl(v[2],v[0]),tl(v[0],v[1])};
 unsigned tint=v[0].light;int opacity=tint>>24,tr=(tint>>16)&255,tg=(tint>>8)&255,tb=tint&255;
 for(int y=y0;y<=y1;y++){
 float e[3]={edge(v[1],v[2],x0+.5f,y+.5f),edge(v[2],v[0],x0+.5f,y+.5f),edge(v[0],v[1],x0+.5f,y+.5f)};
 for(int x=x0;x<=x1;x++,e[0]+=dx[0],e[1]+=dx[1],e[2]+=dx[2]){
 if(e[0]<0||e[1]<0||e[2]<0||(!top[0]&&e[0]==0)||(!top[1]&&e[1]==0)||(!top[2]&&e[2]==0))continue;
 float u=(e[0]*v[0].u+e[1]*v[1].u+e[2]*v[2].u)*inv,t=(e[0]*v[0].v+e[1]*v[1].v+e[2]*v[2].v)*inv;
 int k=clamp((int)(t*tex->height),tex->height-1)*tex->width+clamp((int)(u*tex->width),tex->width-1);int a=(tex->a8[k]*opacity+127)/255;if(!a)continue;
 unsigned src=tex->rgb565[k],old=dst[y*width+x];int sr=((src>>11)*tr+127)/255,sg=(((src>>5)&63)*tg+127)/255,sb=((src&31)*tb+127)/255;
 int dr=old>>11,dg=(old>>5)&63,db=old&31;
 if(blend==1){dr=clamp(dr+(sr*a+127)/255,31);dg=clamp(dg+(sg*a+127)/255,63);db=clamp(db+(sb*a+127)/255,31);}
 else{dr=(sr*a+dr*(255-a)+127)/255;dg=(sg*a+dg*(255-a)+127)/255;db=(sb*a+db*(255-a)+127)/255;}
 dst[y*width+x]=(dr<<11)|(dg<<5)|db;
 }}
}
