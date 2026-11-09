#include "raster.h"
#include <stddef.h>

#include <math.h>
static float edge(sl_vertex a,sl_vertex b,float x,float y) { return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x); }
static int top_left(sl_vertex a,sl_vertex b) { return b.y<a.y || (b.y==a.y && b.x>a.x); }
static float channel(uint32_t c,int shift) { return ((c>>shift)&255)/255.0f; }
static float clamp(float x) { return fminf(1,fmaxf(0,x)); }
void sl_triangle(uint32_t *dst,int width,int height,const sl_texture *tex,const sl_vertex input[3],int blend) {
    if(!dst || !tex || !tex->rgba || width<=0 || height<=0 || tex->width<=0 || tex->height<=0) return;
    sl_vertex v[3]={input[0],input[1],input[2]};
    for(int i=0;i<3;i++) if(!isfinite(v[i].x)||!isfinite(v[i].y)||!isfinite(v[i].u)||!isfinite(v[i].v)) return;
    float area=edge(v[0],v[1],v[2].x,v[2].y);
    if(!isfinite(area)||fabsf(area)<1e-6f) return;
    if(area<0) { sl_vertex t=v[1];v[1]=v[2];v[2]=t;area=-area; }
    float minx=fminf(v[0].x,fminf(v[1].x,v[2].x)),maxx=fmaxf(v[0].x,fmaxf(v[1].x,v[2].x));
    float miny=fminf(v[0].y,fminf(v[1].y,v[2].y)),maxy=fmaxf(v[0].y,fmaxf(v[1].y,v[2].y));
    if(maxx<0||maxy<0||minx>=width||miny>=height) return;
    int x0=(int)floorf(fmaxf(0,minx)),x1=(int)ceilf(fminf(width-1,maxx));
    int y0=(int)floorf(fmaxf(0,miny)),y1=(int)ceilf(fminf(height-1,maxy));
    for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) {
        float w[3]={edge(v[1],v[2],x+.5f,y+.5f),edge(v[2],v[0],x+.5f,y+.5f),edge(v[0],v[1],x+.5f,y+.5f)};
        if(w[0]<0||w[1]<0||w[2]<0 || (w[0]==0&&!top_left(v[1],v[2])) || (w[1]==0&&!top_left(v[2],v[0])) || (w[2]==0&&!top_left(v[0],v[1]))) continue;
        for(int i=0;i<3;i++) w[i]/=area;
        float u=0,t=0,alpha=0;
        for(int i=0;i<3;i++){u+=w[i]*v[i].u;t+=w[i]*v[i].v;alpha+=w[i]*channel(v[i].light,24);}
        int tx=(int)(clamp(u)*tex->width),ty=(int)(clamp(t)*tex->height);
        if(tx==tex->width)tx--;if(ty==tex->height)ty--;
        const unsigned char *p=tex->rgba+((size_t)ty*tex->width+tx)*4;
        float ta=p[3]/255.0f,a=ta*alpha;
        uint32_t old=dst[(size_t)y*width+x],out=0xff000000;
        for(int c=0;c<3;c++) {
            int shift=16-8*c;float light=0,dark=0;
            for(int i=0;i<3;i++){light+=w[i]*channel(v[i].light,shift);dark+=w[i]*channel(v[i].dark,shift);}
            float sample=p[c]/255.0f;
            if(tex->pma) sample=ta>0?clamp(sample/ta):0;
            float s=clamp(sample*light+(1-sample)*dark),d=channel(old,shift),r;
            switch(blend){
                case 1:r=d+s*a;break;
                case 2:r=d*(1-a+s*a);break;
                case 3:r=d+s*a*(1-d);break;
                default:r=s*a+d*(1-a);break;
            }
            out|=(uint32_t)(clamp(r)*255+.5f)<<shift;
        }
        dst[(size_t)y*width+x]=out;
    }
}
