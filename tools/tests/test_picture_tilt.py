"""Host-check the actual accelerometer adapter and pixel placement bounds."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[2]

class PictureTiltTests(unittest.TestCase):
    def test_calibration_tilt_release_loss_and_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp=Path(tmp)
            source=tmp/'test.cc'
            source.write_text(r'''
#include "picture_tilt.h"
#include "pet_package.h"
#include "pet_compositor.h"
#include <cassert>
#include <limits>
int main() {
    pet::PictureTilt tracker;pet::TiltSample s;int64_t time=0;
    auto sample=[&](float x,float y,float z){time+=20000;return tracker.Update(x,y,z,time);};
    for(int i=0;i<79;++i){s=sample(0,0,1);assert(!s.calibrated);}
    s=sample(0,0,1);assert(s.calibrated && !s.active);
    for(int i=0;i<100;++i)s=sample(0.5f,0,0.8660254f);
    assert(s.active && s.horizontal_deg>29 && s.offset_px>29 && s.offset_px<=40);
    for(int i=0;i<100;++i)s=sample(-0.5f,0,0.8660254f);
    assert(s.active && s.horizontal_deg<-29 && s.offset_px<-29 && s.offset_px>=-40);
    for(int i=0;i<100;++i)s=sample(0,0,1);
    assert(s.calibrated && !s.active && std::fabs(s.offset_px)<0.1f);
    s=sample(std::numeric_limits<float>::quiet_NaN(),0,1);assert(!s.available);
    s=sample(0,0,0);assert(!s.available);
    s=sample(0,0,1);assert(!s.calibrated);
    for(int i=0;i<80;++i)s=sample(0,0,1);
    s=tracker.Update(0,0,1,time+500000);assert(!s.calibrated);
    // Every allowed resource transform stays inside the actual 224x184 buffer.
    for(float scale:{0.1f,0.5f,0.8f})for(int x:{0,112,224})for(int y:{0,184})for(int off:{-40,0,40}) {
        const auto r=pet::picture::Fit(192,208,224,184,x+off,y,scale);
        assert(r.x>=0 && r.y>=0 && r.x+r.width<=224 && r.y+r.height<=184);
    }
    const auto small=pet::picture::Fit(192,208,224,184,112,184,0.5f);
    assert(small.width==96 && small.height==104);
    pet::Header h{};std::memcpy(h.magic,"PETPAK1",7);h.version=1;h.kind=pet::Picture;
    h.width=192;h.height=208;h.profile=74;h.sizes[0]=73*8;h.sizes[1]=1;
    h.x=112;h.y=184;h.scale=.5f;pet::Package p;
    assert(pet::ParseHeader(&h,sizeof(h),p));
    h.scale=1;assert(!pet::ParseHeader(&h,sizeof(h),p));
    h.scale=.5f;h.x=225;assert(!pet::ParseHeader(&h,sizeof(h),p));
}
''')
            exe=tmp/'test'
            subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I',str(ROOT/'core/picture'),'-I',str(ROOT/'ports/esp-bsp/pet_assets/include'),str(source),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=15)

if __name__=='__main__':unittest.main()
