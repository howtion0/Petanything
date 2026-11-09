#!/usr/bin/env python3
"""Convert the original premultiplied game atlas to straight RGB565 LE + A8."""
from pathlib import Path
from asset_paths import assets_dir
from PIL import Image
import json,struct,shutil
root=Path(__file__).resolve().parents[1]
import argparse
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('source', type=Path, help='Directory containing yurine.png, yurine.skel and yurine.atlas')
src=parser.parse_args().source
dst=assets_dir()/'yurine';dst.mkdir(parents=True,exist_ok=True)
im=Image.open(src/'yurine.png').convert('RGBA');rgb=bytearray();alpha=bytearray()
for r,g,b,a in im.getdata():
 if a:r,g,b=[min(255,(c*255+a//2)//a) for c in (r,g,b)]
 else:r=g=b=0
 rgb+=struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3));alpha.append(a)
(dst/'texture.rgb565').write_bytes(rgb);(dst/'texture.a8').write_bytes(alpha)
for ext in ['skel','atlas']:shutil.copy2(src/f'yurine.{ext}',dst/f'yurine.{ext}')
(dst/'manifest.json').write_text(json.dumps(dict(character='花园百合铃',spine='2.1.27',width=im.width,height=im.height,pixel_format='RGB565_LE+A8',alpha='straight',source_alpha='premultiplied',screen=[448,368]),ensure_ascii=False,indent=2))
