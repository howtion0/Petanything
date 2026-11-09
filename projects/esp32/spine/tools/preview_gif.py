#!/usr/bin/env python3
"""Encode frames emitted by the actual C renderer; no asset generation/editing."""
import sys,struct
from pathlib import Path
from PIL import Image,ImageDraw
import numpy as np
path=Path(sys.argv[1]);frames=[]
with path.open('rb') as f:
 while True:
  name=bytearray()
  while (c:=f.read(1)) not in (b'',b'\0'):name+=c
  if not c:break
  count=struct.unpack('<I',f.read(4))[0]
  for _ in range(count):
   p=np.frombuffer(f.read(448*368*2),dtype='<u2').reshape(368,448);rgb=np.stack(((p>>11)*255//31,((p>>5)&63)*255//63,(p&31)*255//31),-1).astype('uint8');im=Image.fromarray(rgb)
   ImageDraw.Draw(im).text((12,10),name.decode(),fill='white');frames.append(im)
frames[0].save(path.with_suffix('.gif'),save_all=True,append_images=frames[1:],duration=50,loop=0,optimize=True)
print(len(frames),'frames',path.with_suffix('.gif'))
