"""Exercise production gesture/compositor code, independent of ESP-IDF."""
from pathlib import Path
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[2]
class PictureDragTests(unittest.TestCase):
    def test_gestures_and_compositing(self):
        with tempfile.TemporaryDirectory() as directory:
            source=Path(directory)/'test.cc'
            source.write_text(r'''
#include "pet_drag.h"
#include <cassert>
#include <limits>
using namespace pet::picture;
int main() {
    Drag d;const Rect start{64,80,96,104};d.Reset(start);
    int64_t time=0;
    auto touch=[&](bool down,int x,int y,int64_t dt,bool talk=false) {
        time+=dt;return d.Update(down,x,y,time,talk,d.Position(),224,184);
    };
    touch(true,100,100,0);assert(touch(false,100,100,100000).tap);
    touch(true,100,100,0);assert(!touch(true,100,100,549999).jump_started);
    assert(touch(true,100,100,1).jump_started && d.Jumping());
    assert(!touch(true,105,110,1999999).drag_started);
    assert(touch(true,105,110,1).drag_started && d.Dragging());
    assert(d.Position().x==64 && d.Position().y==80); // grip never snaps
    auto g=touch(true,125,90,40000);assert(g.dx==20 && g.dy==-20);
    assert(d.Position().x==84 && d.Position().y==60);
    touch(true,223,183,40000);assert(d.Position().x==128 && d.Position().y==80);
    touch(true,0,0,40000);assert(d.Position().x==0 && d.Position().y==0);
    g=touch(false,0,0,40000);assert(g.released && !g.tap && !d.Busy());
    touch(false,0,0,40000);assert(d.Position().x==0 && d.Position().y==0);
    // Off-pet press cannot acquire by moving onto it, or cause a tap.
    touch(true,200,180,0);touch(true,20,20,3000000);assert(!d.Dragging());
    assert(!touch(false,20,20,0).tap);
    // Early swipe cancels the long-press; releasing during jump is not a tap.
    touch(true,20,20,0);touch(true,40,20,100000);touch(true,40,20,3000000);
    assert(!d.Dragging() && !touch(false,40,20,0).tap);
    touch(true,20,20,0);assert(touch(true,20,20,550000).jump_started);
    assert(!touch(false,20,20,100000).tap && !d.Dragging());
    // Dialogue cancels and held input cannot re-arm until release.
    touch(true,20,20,0);touch(true,20,20,550000);touch(true,20,20,2000000);
    assert(d.Dragging());touch(true,20,20,0,true);touch(true,20,20,3000000);
    assert(!d.Dragging());touch(false,20,20,0);
    d.Reset(start);assert(d.Position().x==64 && !d.Busy());
    const uint16_t rgb[3]={0xf800,0xf800,0xf800};const uint8_t alpha[3]={0,255,128};
    uint16_t dst[8]={0x001f,0x001f,0x001f,0x001f,0x001f,0x001f,0x001f,0x001f};
    assert(Composite(rgb,alpha,3,3,1,dst,8,4,2,{1,1,3,1}));
    assert(dst[5]==0x001f && dst[6]==0xf800 && dst[7]==0x800f);
    for(int i=0;i<5;++i)assert(dst[i]==0x001f);
    assert(!Composite(rgb,alpha,3,3,1,dst,8,4,2,{2,1,3,1}));
    assert(!Composite(rgb,alpha,2,3,1,dst,8,4,2,{1,1,3,1}));
    assert(!Composite(rgb,alpha,3,3,1,dst,7,4,2,{1,1,3,1}));
    assert(!Fits(Fit(192,208,224,184,112,184,2),224,184));
    assert(!Fits(Fit(192,208,224,184,112,184,std::numeric_limits<float>::quiet_NaN()),224,184));
    // Nearest-neighbour enlargement replicates source pixels, including alpha.
    uint16_t enlarged[12]={};
    assert(Composite(rgb,alpha,3,3,1,enlarged,12,6,2,{0,0,6,2}));
    assert(enlarged[0]==0 && enlarged[1]==0 && enlarged[2]==0xf800 && enlarged[3]==0xf800);
    for(int i=0;i<6;++i)assert(enlarged[i]==enlarged[i+6]);
}
''')
            exe=Path(directory)/'test'
            subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I',str(ROOT/'core/picture'),str(source),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=15)
if __name__=='__main__':unittest.main()
