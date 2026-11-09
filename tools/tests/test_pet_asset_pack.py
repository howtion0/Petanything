import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('pack',ROOT/'tools/pet_asset_pack.py')
pack=importlib.util.module_from_spec(spec);spec.loader.exec_module(pack)

def resign(blob):
    blob[64:96]=hashlib.sha256(blob[:64]+blob[96:]).digest()
    return bytes(blob)

class PackageTests(unittest.TestCase):
    def test_checksum_and_metadata_corruption(self):
        good=pack.encode('background',224,184,[bytes(224*184*2),b'',b'',b''])
        for pos in (8,16,24,64,100):
            bad=bytearray(good);bad[pos]^=1
            with self.assertRaises(ValueError):pack.decode(bad)
        for blob in (good[:-1],good+b'\0',good[:32]):
            with self.assertRaises(ValueError):pack.decode(blob)
        bad=bytearray(good);struct.pack_into('<I',bad,24,0xffffffff)
        with self.assertRaises(ValueError):pack.decode(resign(bad))

    def test_known_assets_and_frame_alpha(self):
        if not (ROOT/'.local/esp32/frames/source-package').exists():self.skipTest('private source assets absent')
        for name in ('klee','atri','rikka','rikka_yurine','yurine','beagle','ds-whale'):
            if name=='ds-whale' and not (ROOT/'.local/assets/live2d/ds-whale').exists():continue
            blob=pack.known_model(name);info=pack.decode(blob)
            self.assertLessEqual(len(blob),0x300000)
            if name=='beagle':
                import zlib
                for scale in (0.1,0.5,0.8):
                    self.assertEqual(pack.decode(pack.encode('picture',192,208,info['sections'],profile=74,fit=(112.,184.,scale)))['profile'],74)
                for scale in (0.,0.09,0.81,float('nan')):
                    with self.assertRaises(ValueError):pack.encode('picture',192,208,info['sections'],profile=74,fit=(112.,184.,scale))
                offset,length=struct.unpack_from('<II',info['sections'][0])
                frame=zlib.decompress(info['sections'][1][offset:offset+length])
                alpha=frame[192*208*2:]
                self.assertIn(0,alpha);self.assertIn(255,alpha)
                bad=bytearray(blob);bad[96+584+10]^=0x80
                with self.assertRaises((ValueError,zlib.error)):pack.decode(resign(bad))
            if name=='ds-whale':self.assertEqual(info['sizes'][3],8+256*256*3)

    def test_yurine_numeric_roundtrip_and_source_preservation(self):
        path=ROOT/'.local/assets/esp32-spine/yurine'
        if not path.exists():self.skipTest('private Yurine source assets absent')
        before={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in path.iterdir() if p.is_file()}
        original=pack.yurine_rig()
        packed=pack.decode(pack.known_model('yurine'))
        restored=json.loads(packed['sections'][0])
        def compare(left,right):
            if isinstance(left,float):self.assertEqual(struct.pack('<f',left),struct.pack('<f',right))
            elif isinstance(left,dict):
                self.assertEqual(left.keys(),right.keys())
                for key in left:compare(left[key],right[key])
            elif isinstance(left,list):
                self.assertEqual(len(left),len(right))
                for a,b in zip(left,right):compare(a,b)
            else:self.assertEqual(left,right)
        compare(original,restored)
        self.assertEqual(len(restored['animations']),8)
        self.assertEqual((packed['width'],packed['height']),(1024,128))
        self.assertEqual(packed['sections'][2],(path/'texture.rgb565').read_bytes())
        self.assertEqual(packed['sections'][3],(path/'texture.a8').read_bytes())
        self.assertEqual(before,{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in path.iterdir() if p.is_file()})

    def test_image_conversion_preview_dimensions(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'input.jpg';Image.new('RGB',(640,360),(255,0,0)).save(path)
            result=pack.decode(pack.background(path))
            self.assertEqual((result['width'],result['height']),(224,184))
            preview=pack.rgb_image(result['sections'][0],224,184)
            self.assertGreater(preview.getpixel((100,100))[0],240)

    def test_actual_firmware_header_parser(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp=Path(tmp);blob=pack.encode('background',224,184,[bytes(224*184*2),b'',b'',b''])
            (tmp/'good.pet').write_bytes(blob)
            source=tmp/'test.cc';source.write_text(r'''
#include "pet_package.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <iterator>
int main(int argc,char** argv){
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> b((std::istreambuf_iterator<char>(f)),{});pet::Package p;
 assert(pet::BindSections(b.data(),b.size(),p));assert(p.header.kind==pet::Background);
 assert(!pet::BindSections(b.data(),b.size()-1,p));assert(!pet::ParseHeader(b.data(),95,p));
 auto* h=reinterpret_cast<pet::Header*>(b.data());h->sizes[0]=0xfffffff0u;assert(!pet::ParseHeader(b.data(),96,p));
 h->sizes[0]=224*184*2;h->width=0;assert(!pet::ParseHeader(b.data(),96,p));
 h->width=224;h->reserved[1]=1;assert(!pet::ParseHeader(b.data(),96,p));
}
''')
            exe=tmp/'parser'
            subprocess.run(['c++','-std=c++17','-fsanitize=address,undefined','-I',str(ROOT/'ports/esp-bsp/pet_assets/include'),str(source),'-o',str(exe)],check=True)
            subprocess.run([str(exe),str(tmp/'good.pet')],check=True)

if __name__=='__main__':unittest.main()
