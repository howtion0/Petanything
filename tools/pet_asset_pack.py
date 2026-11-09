#!/usr/bin/env python3
"""BOX3 resource packages. Offline only: never flashes or opens a network socket.

Version 1: 96-byte little-endian header, four 4-byte-aligned sections.
SHA256 covers the first 64 header bytes plus all padded section bytes.
Original sources are read-only; generated packages/previews belong in .local.
"""
from pathlib import Path
import argparse
import hashlib
import json
import math
import re
import struct
import zlib
import sys

ROOT = Path(__file__).resolve().parents[1]
MAGIC = b'PETPAK1\0'
HEADER = struct.Struct('<8s9I3f2I32s')
KINDS = {'live2d': 1, 'spine': 2, 'picture': 3, 'background': 4}
LIMIT = 0x300000
BG_SIZE = (224, 184)
PICTURE_MAX_SCALE = struct.unpack('<f', struct.pack('<f', 0.8))[0]


def encode(kind, width, height, sections, profile=0, fit=(0., 0., 1.)):
    if kind not in KINDS or len(sections) != 4:
        raise ValueError('invalid package kind/sections')
    body = b''.join(s + b'\0' * (-len(s) % 4) for s in sections)
    header = HEADER.pack(MAGIC, 1, KINDS[kind], width, height,
                         *(len(s) for s in sections), profile, *fit, 0, 0, bytes(32))
    result = header[:64] + hashlib.sha256(header[:64] + body).digest() + body
    decode(result)
    return result


def decode(data):
    if len(data) < HEADER.size or len(data) > LIMIT:
        raise ValueError('package length outside bounds')
    h = HEADER.unpack_from(data)
    magic, version, kind, w, height = h[:5]
    sizes, profile, fit = h[5:9], h[9], h[10:13]
    if magic != MAGIC or version != 1 or kind not in KINDS.values() or any(h[13:15]):
        raise ValueError('unsupported header')
    if not 1 <= w <= 2048 or not 1 <= height <= 2048 or not all(map(math.isfinite, fit)):
        raise ValueError('invalid dimensions/fit')
    if any(n > LIMIT for n in sizes) or HEADER.size + sum((n+3)&~3 for n in sizes) != len(data):
        raise ValueError('section bounds/length mismatch')
    if hashlib.sha256(data[:64]+data[96:]).digest() != h[15]:
        raise ValueError('SHA256 mismatch')
    pos = 96; sections = []
    for n in sizes:
        sections.append(data[pos:pos+n]); pos += (n+3)&~3
    pixels = w*height
    if kind == 1:
        if sizes[0] < 64 or sizes[1:3] != (pixels*2, pixels) or profile not in (1, 2, 3):
            raise ValueError('invalid Live2D package')
        if profile == 3:
            if sizes[3] < 8: raise ValueError('missing second texture')
            sw,sh=struct.unpack_from('<II',sections[3])
            if not 1<=sw<=2048 or not 1<=sh<=2048 or sizes[3] != 8+sw*sh*3:
                raise ValueError('invalid second texture dimensions')
        elif sizes[3]: raise ValueError('unexpected second texture')
    elif kind == 2:
        if sizes[0] < 40 or sizes[1] < 10 or sizes[2:] != (pixels*2, pixels) or profile != 0:
            raise ValueError('invalid Spine package')
        if not sections[0].startswith(b'{') or not 0 < fit[2] <= 10:
            raise ValueError('only prepared Spine JSON supported')
        json.loads(sections[0])
    elif kind == 3:
        if (w, height) != (192,208) or sizes[0] != 73*8 or sizes[2:] != (0,0) or profile not in (73,74):
            raise ValueError('invalid 73-frame picture package')
        if profile==74 and not (0.1<=fit[2]<=PICTURE_MAX_SCALE and 0<=fit[0]<=224 and 0<=fit[1]<=184):
            raise ValueError('picture layout outside canvas limits')
        end = 0
        for offset, length in struct.iter_unpack('<II', sections[0]):
            if offset != end or length < 6 or offset+length > sizes[1]:
                raise ValueError('frame offset outside compressed section')
            dec = zlib.decompressobj()
            raw = dec.decompress(sections[1][offset:offset+length], pixels*3+1)
            if len(raw) != pixels*3 or not dec.eof or dec.unused_data or dec.unconsumed_tail:
                raise ValueError('invalid frame deflate stream/dimensions')
            end = offset+length
        if end != sizes[1]:
            raise ValueError('trailing frame data')
    else:
        if (w,height) != BG_SIZE or sizes != (pixels*2,0,0,0) or profile != 0:
            raise ValueError('invalid background package')
    return dict(kind=next(k for k,v in KINDS.items() if v==kind), width=w, height=height,
                profile=profile, fit=fit, sizes=sizes, sections=sections, sha256=h[15].hex())


def rgb565a8(image):
    rgb, alpha = bytearray(), bytearray()
    for r,g,b,a in image.convert('RGBA').getdata():
        v=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
        rgb.extend((v&255,v>>8)); alpha.append(a)
    return bytes(rgb), bytes(alpha)


def rgb_image(data, width, height):
    from PIL import Image
    rgb = bytearray()
    for v, in struct.iter_unpack('<H', data):
        rgb.extend((((v>>11)&31)*255//31, ((v>>5)&63)*255//63, (v&31)*255//31))
    return Image.frombytes('RGB', (width,height), bytes(rgb))


def background(path, raw_size=None):
    from PIL import Image, ImageOps
    if raw_size:
        # Same integer center crop/nearest sampling as the existing Klee runtime.
        sw,sh=raw_size; values=struct.unpack('<'+'H'*(sw*sh),path.read_bytes())
        dw,dh=BG_SIZE;cw,ch=sw,sh
        if sw*dh>dw*sh: cw=sh*dw//dh
        else: ch=sw*dh//dw
        cx,cy=(sw-cw)//2,(sh-ch)//2
        raw=b''.join(struct.pack('<H',values[(cy+y*ch//dh)*sw+cx+x*cw//dw]) for y in range(dh) for x in range(dw))
    else:
        with Image.open(path) as source:
            im=ImageOps.exif_transpose(source).convert('RGBA')
            base=Image.new('RGBA',im.size,(0,0,0,255));base.alpha_composite(im)
            im=ImageOps.fit(base.convert('RGB'), BG_SIZE, method=Image.Resampling.LANCZOS)
            raw,_=rgb565a8(im)
    return encode('background',*BG_SIZE,[raw,b'',b'',b''])


def spine_float32_json(value):
    """Shorten exported binary32 decimals without changing runtime float bits."""
    def compact(item):
        if isinstance(item, float):
            if not math.isfinite(item):
                raise ValueError('non-finite Spine number')
            shorter = float(format(item, '.9g'))
            if struct.pack('<f', item) != struct.pack('<f', shorter):
                raise ValueError('Spine binary32 value changed')
            return shorter
        if isinstance(item, list):
            return [compact(child) for child in item]
        if isinstance(item, dict):
            return {key: compact(child) for key, child in item.items()}
        return item
    return json.dumps(compact(value), ensure_ascii=False, separators=(',', ':'), allow_nan=False).encode()


def yurine_rig():
    # Reuse the existing, bounded offline converter. Do not invoke its CLI,
    # which writes the old reskin workspace; originals here remain read-only.
    sys.path.insert(0, str(ROOT/'projects/esp32/spine/tools'))
    try:
        from spine21_to_json import convert
    finally:
        sys.path.pop(0)
    return convert(ROOT/'.local/assets/esp32-spine/yurine/yurine.skel')


def known_model(name):
    if name=='klee':
        p=ROOT/'.local/esp32/xiaozhi-live2d/assets/klee'
        return encode('live2d',512,512,[(p/'kelit.moc3').read_bytes(),(p/'texture_00.rgb565').read_bytes(),(p/'texture_00.a8').read_bytes(),b''],profile=1)
    if name=='ds-whale':
        from PIL import Image
        p=ROOT/'.local/assets/live2d/ds-whale/DS面捕版'
        textures=[]
        for index,edge in ((0,512),(1,256)):
            with Image.open(p/'c_0120.2048'/f'texture_{index:02d}.png') as im:
                textures.append(rgb565a8(im.convert('RGBA').resize((edge,edge),Image.Resampling.LANCZOS)))
        return encode('live2d',512,512,[(p/'c_0120.moc3').read_bytes(),*textures[0],struct.pack('<II',256,256)+b''.join(textures[1])],profile=3)
    if name=='atri':
        p=ROOT/'.local/assets/rk3506-live2d/assets/resources/ATRI_lvgl_512'
        t=p/'textures_512_rgb565a8'
        return encode('live2d',512,512,[(p/'ATRI.moc3').read_bytes(),(t/'texture_00.rgb565').read_bytes(),(t/'texture_00.a8').read_bytes(),b''],profile=2)
    if name in ('rikka','rikka_yurine','yurine'):
        p=ROOT/'.local/assets/esp32-spine'/name
        w,h={'rikka':(512,512),'rikka_yurine':(1024,512),'yurine':(1024,128)}[name]
        text=(p/'fit.h').read_text()
        get=lambda key: float(re.search(r'#define '+key+r' ([0-9.-]+)f',text)[1])/2
        fit=(get('YURINE_X'),get('YURINE_Y'),get('YURINE_SCALE'))
        skeleton=spine_float32_json(yurine_rig()) if name=='yurine' else (p/(name+'.json')).read_bytes()
        return encode('spine',w,h,[skeleton,(p/(name+'.atlas')).read_bytes(),(p/'texture.rgb565').read_bytes(),(p/'texture.a8').read_bytes()],fit=fit)
    if name=='beagle':
        from PIL import Image
        p=ROOT/'.local/esp32/frames/source-package/pet/esp32/frames'
        files=sorted(p.glob('row*/frame-*.png'))
        if len(files)!=73: raise ValueError('expected all 73 original frames')
        index,body=bytearray(),bytearray()
        for path in files:
            with Image.open(path) as im:
                if im.size!=(192,208): raise ValueError('unexpected original frame dimensions')
                rgb,a=rgb565a8(im)
            blob=zlib.compress(rgb+a,6)
            index.extend(struct.pack('<II',len(body),len(blob)));body.extend(blob)
        return encode('picture',192,208,[bytes(index),bytes(body),b'',b''],profile=74,fit=(112.,184.,0.5))
    raise ValueError('unknown prepared model')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest='command',required=True)
    p=sub.add_parser('model');p.add_argument('name',choices=['klee','atri','ds-whale','rikka','rikka_yurine','yurine','beagle']);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--scale',type=float,help='beagle source-pixel scale (0.1..0.8); default 0.5')
    p=sub.add_parser('background');p.add_argument('image',type=Path);p.add_argument('--raw-size',type=int,nargs=2);p.add_argument('--output',type=Path,required=True)
    p=sub.add_parser('inspect');p.add_argument('package',type=Path)
    args=parser.parse_args()
    if args.command=='inspect': blob=args.package.read_bytes()
    elif args.command=='model':
        blob=known_model(args.name)
        if args.scale is not None:
            if args.name!='beagle':parser.error('--scale currently applies to beagle only')
            old=decode(blob)
            blob=encode('picture',192,208,old['sections'],profile=74,fit=(112.,184.,args.scale))
    else: blob=background(args.image,args.raw_size)
    info=decode(blob);info.pop('sections')
    if args.command!='inspect':
        args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_bytes(blob)
        args.output.with_suffix('.json').write_text(json.dumps(info,indent=2)+'\n')
        if info['kind']=='background': rgb_image(decode(blob)['sections'][0],*BG_SIZE).save(args.output.with_suffix('.png'))
    print(json.dumps({**info,'bytes':len(blob)},ensure_ascii=False))


if __name__=='__main__': main()
