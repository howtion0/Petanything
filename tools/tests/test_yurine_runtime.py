"""Real Spine runtime: compare all 8 original/compact-JSON animations under ASan."""
from pathlib import Path
import importlib.util
import json
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('pack', ROOT/'tools/pet_asset_pack.py')
pack = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pack)

HARNESS = r'''
#include "pet_package.h"
#include "openspine/openspine.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
struct alignas(max_align_t) Allocation {size_t size;};
size_t live=0,peak=0;
void* allocate(size_t n){auto* h=(Allocation*)malloc(sizeof(Allocation)+n);assert(h);h->size=n;live+=n;peak=std::max(peak,live);return h+1;}
void release(void* p){if(p){auto* h=(Allocation*)p-1;live-=h->size;free(h);}}
std::vector<uint8_t> read(const char* path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
 assert(argc==4);auto blob=read(argv[1]),original=read(argv[2]);pet::Package p;
 assert(pet::BindSections(blob.data(),blob.size(),p));assert(p.header.kind==pet::Spine);
 osp_asset asset{original.data(),original.size(),(const char*)p.data[1],p.header.sizes[1],{(const uint16_t*)p.data[2],p.data[3],1024,128}};
 osp_set_allocator(allocate,release);
 std::vector<std::vector<uint16_t>> reference;
 std::vector<uint16_t> pixels(224*184);
 for(int pass=0;pass<2;++pass){
  if(pass){asset.skeleton=p.data[0];asset.skeleton_size=p.header.sizes[0];}
  auto* player=osp_create(&asset);assert(player);assert(osp_animation_count(player)==8);
  for(int action=0;action<8;++action){
   assert(osp_play(player,action,1));float dt=osp_animation_duration(player,action)/12;
   for(int frame=0;frame<12;++frame){
    std::fill(pixels.begin(),pixels.end(),0x0841);
    osp_render_over(player,pixels.data(),224,184,p.header.x,p.header.y,p.header.scale);
    if(!pass)reference.push_back(pixels);else assert(pixels==reference[action*12+frame]);
    if(pass && !std::strcmp(osp_animation_name(player,action),"wait") && frame==3){
     FILE* f=fopen(argv[3],"wb");assert(f);fprintf(f,"P6\n224 184\n255\n");
     for(auto v:pixels){unsigned char rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};fwrite(rgb,1,3,f);}fclose(f);
    }
    osp_update(player,dt);
   }
  }
  osp_destroy(player);assert(live==0);
 }
 printf("PASS: 8 animations, 96 pixel-identical frames, allocations released; host allocator peak=%zu bytes\n",peak);
}
'''


class YurineRuntimeTests(unittest.TestCase):
    def test_all_animations_identical_after_float32_compaction(self):
        if not (ROOT/'.local/assets/esp32-spine/yurine/yurine.skel').exists():
            self.skipTest('private Yurine asset absent')
        if not (ROOT/'.local/dependencies/esp32-spine/spine21').exists():
            self.skipTest('local Spine runtime absent')
        with tempfile.TemporaryDirectory() as folder:
            tmp = Path(folder)
            (tmp/'yurine.pet').write_bytes(pack.known_model('yurine'))
            (tmp/'original.json').write_text(json.dumps(pack.yurine_rig(),separators=(',',':')))
            (tmp/'check.cc').write_text(HARNESS)
            (tmp/'CMakeLists.txt').write_text(f'''
cmake_minimum_required(VERSION 3.16)
project(YurineCheck LANGUAGES C CXX)
set(OPENSPINE_LIBRARY_ONLY ON CACHE BOOL "" FORCE)
add_subdirectory("{ROOT}/projects/esp32/spine" sdk)
add_executable(check check.cc)
target_compile_features(check PRIVATE cxx_std_17)
target_include_directories(check PRIVATE "{ROOT}/ports/esp-bsp/pet_assets/include")
target_link_libraries(check PRIVATE openspine)
''')
            flags='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer'
            configure=subprocess.run(['cmake','-S',str(tmp),'-B',str(tmp/'build'),
                                      '-DCMAKE_C_FLAGS='+flags,'-DCMAKE_CXX_FLAGS='+flags],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            self.assertEqual(configure.returncode,0,configure.stdout)
            build=subprocess.run(['cmake','--build',str(tmp/'build'),'-j','4'],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            self.assertEqual(build.returncode,0,build.stdout)
            run=subprocess.run([str(tmp/'build/check'),str(tmp/'yurine.pet'),str(tmp/'original.json'),str(tmp/'preview.ppm')],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=60)
            self.assertEqual(run.returncode,0,run.stdout)
            self.assertIn('96 pixel-identical frames',run.stdout)
            output=ROOT/'.local/validation/yurine-runtime';output.mkdir(parents=True,exist_ok=True)
            (output/'result.txt').write_text(run.stdout)
            from PIL import Image
            with Image.open(tmp/'preview.ppm') as im:im.save(output/'preview.png')
            print(run.stdout.strip())


if __name__=='__main__':unittest.main()
