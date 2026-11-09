#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace pet::picture {
struct Rect { int x=0,y=0,width=0,height=0; };
inline bool Fits(Rect r,int width,int height) {
    return r.x>=0 && r.y>=0 && r.width>0 && r.height>0 &&
        r.width<=width && r.height<=height && r.x<=width-r.width && r.y<=height-r.height;
}
// Coordinates are in the destination canvas; no board or viewport constants.
inline Rect Fit(int sw,int sh,int cw,int ch,float center,float bottom,float scale) {
    if(sw<=0 || sh<=0 || cw<=0 || ch<=0 || !std::isfinite(center) ||
       !std::isfinite(bottom) || !std::isfinite(scale) || scale<=0 ||
       double(sw)*scale>cw || double(sh)*scale>ch)return {};
    const int w=std::max(1,int(std::lround(double(sw)*scale)));
    const int h=std::max(1,int(std::lround(double(sh)*scale)));
    return {std::clamp(int(std::lround(std::clamp(center,0.f,float(cw))))-w/2,0,cw-w),
            std::clamp(int(std::lround(std::clamp(bottom,0.f,float(ch))))-h,0,ch-h),w,h};
}
// Caller owns tightly packed buffers. Counts make failed bounds checks non-mutating.
inline bool Composite(const uint16_t* rgb,const uint8_t* alpha,size_t source_count,
                      int sw,int sh,uint16_t* canvas,size_t canvas_count,int cw,int ch,Rect r) {
    if(!rgb || !alpha || !canvas || sw<=0 || sh<=0 || !Fits(r,cw,ch) ||
       size_t(sw)*size_t(sh)>source_count || size_t(cw)*size_t(ch)>canvas_count)return false;
    for(int y=0;y<r.height;++y)for(int x=0;x<r.width;++x) {
        const size_t i=(size_t(y)*sh/r.height)*sw+size_t(x)*sw/r.width;
        const unsigned a=alpha[i];if(!a)continue;
        const uint16_t c=rgb[i];auto& d=canvas[size_t(r.y+y)*cw+r.x+x];
        const unsigned red=(((c>>11)&31)*a+((d>>11)&31)*(255-a)+127)/255;
        const unsigned green=(((c>>5)&63)*a+((d>>5)&63)*(255-a)+127)/255;
        const unsigned blue=((c&31)*a+(d&31)*(255-a)+127)/255;
        d=uint16_t((red<<11)|(green<<5)|blue);
    }
    return true;
}
} // namespace pet::picture
