#!/usr/bin/env python3
"""Lossless offline conversion of this project's validated Spine 2.1 binary asset.
Preserves Bezier curves, weighted meshes, FFD, draw order and events.
"""
import struct,json
from pathlib import Path
from asset_paths import assets_dir
class Reader:
 def __init__(self,p):self.data=Path(p).read_bytes();self.pos=0
 def take(self,n):
  if n<0 or self.pos+n>len(self.data):raise ValueError('Truncated skeleton')
  d=self.data[self.pos:self.pos+n];self.pos+=n;return d
 def byte(self):return self.take(1)[0]
 def var(self):
  n=0
  for shift in range(0,35,7):
   b=self.byte();n|=(b&127)<<shift
   if b<128:return n
  raise ValueError('Invalid varint')
 def signed(self):
  n=self.var();return n if n<2**31 else n-2**32
 def zig(self):n=self.var();return (n>>1)^-(n&1)
 def string(self):
  n=self.var();return self.take(n-1).decode() if n else None
 def f(self):return struct.unpack('>f',self.take(4))[0]
 def fs(self):return [self.f() for _ in range(self.var())]
 def shorts(self):return [struct.unpack('>H',self.take(2))[0] for _ in range(self.var())]
 def color(self):return self.take(4).hex()
 def curve(self,frame):
  t=self.byte()
  if t==1:frame['curve']='stepped'
  elif t==2:frame['curve']=[self.f() for _ in range(4)]
  elif t!=0:raise ValueError('Unknown curve')
def convert(path):
 r=Reader(path);sk={'hash':r.string() or '', 'spine':r.string(),'width':r.f(),'height':r.f()};ne=r.byte()
 if ne:sk['images']=r.string()
 bones=[]
 for _ in range(r.var()):
  b={'name':r.string()};parent=r.var()-1
  if parent>=0:b['parent']=bones[parent]['name']
  for k in ['x','y','scaleX','scaleY','rotation','length']:b[k]=r.f()
  for k in ['flipX','flipY','inheritScale','inheritRotation']:b[k]=bool(r.byte())
  if ne:b['color']=r.color()
  bones.append(b)
 ik=[]
 for _ in range(r.var()):ik.append({'name':r.string(),'bones':[bones[r.var()]['name'] for _ in range(r.var())],'target':bones[r.var()]['name'],'mix':r.f(),'bendPositive':r.byte()==1})
 slots=[]
 for _ in range(r.var()):
  s={'name':r.string(),'bone':bones[r.var()]['name'],'color':r.color()};att=r.string()
  if att:s['attachment']=att
  s['additive']=bool(r.byte());slots.append(s)
 def attachment(key):
  a={'name':r.string() or key};t=r.byte();a['type']=['region','boundingbox','mesh','skinnedmesh'][t]
  if t!=1:a['path']=r.string() or a['name']
  if t==0:
   for k in ['x','y','scaleX','scaleY','rotation','width','height']:a[k]=r.f()
   a['color']=r.color()
  elif t==1:a['vertices']=r.fs()
  else:
   a['uvs']=r.fs();a['triangles']=r.shorts();a['vertices']=r.fs();a['color']=r.color();a['hull']=r.var()
   if ne:a.update(edges=[r.var() for _ in range(r.var())],width=r.f(),height=r.f())
  return a
 def skin():
  result={}
  for _ in range(r.var()):
   name=slots[r.var()]['name'];atts={}
   for _ in range(r.var()):key=r.string();atts[key]=attachment(key)
   result[name]=atts
  return result
 skins={'default':skin()}
 for _ in range(r.var()):name=r.string();skins[name]=skin()
 events={}
 for _ in range(r.var()):
  name=r.string();events[name]={'int':r.zig(),'float':r.f(),'string':r.string() or ''}
 animations={}
 for _ in range(r.var()):
  name=r.string();a={};smap={}
  for _ in range(r.var()):
   sn=slots[r.var()]['name'];ts={}
   for _ in range(r.var()):
    t=r.byte();count=r.var();frames=[]
    for j in range(count):
     f={'time':r.f()}
     if t==3:f['name']=r.string()
     elif t==4:
      f['color']=r.color()
      if j<count-1:r.curve(f)
     else:raise ValueError(('slot timeline',t))
     frames.append(f)
    ts['attachment' if t==3 else 'color']=frames
   smap[sn]=ts
  a['slots']=smap;bmap={}
  for _ in range(r.var()):
   bn=bones[r.var()]['name'];ts={}
   for _ in range(r.var()):
    t=r.byte();count=r.var();frames=[]
    for j in range(count):
     f={'time':r.f()}
     if t==1:f['angle']=r.f()
     elif t in (0,2):f.update(x=r.f(),y=r.f())
     elif t in (5,6):f['x' if t==5 else 'y']=bool(r.byte())
     else:raise ValueError(('bone timeline',t))
     if t in (0,1,2) and j<count-1:r.curve(f)
     frames.append(f)
    ts[{0:'scale',1:'rotate',2:'translate',5:'flipX',6:'flipY'}[t]]=frames
   bmap[bn]=ts
  a['bones']=bmap;ikmap={}
  for _ in range(r.var()):
   key=ik[r.var()]['name'];count=r.var();frames=[]
   for j in range(count):
    f={'time':r.f(),'mix':r.f(),'bendPositive':r.byte()==1}
    if j<count-1:r.curve(f)
    frames.append(f)
   ikmap[key]=frames
  if ikmap:a['ik']=ikmap
  ffd={}
  for _ in range(r.var()):
   skn=list(skins)[r.var()];ffd[skn]={}
   for _ in range(r.var()):
    sn=slots[r.var()]['name'];ffd[skn][sn]={}
    for _ in range(r.var()):
     key=r.string();count=r.var();frames=[]
     for j in range(count):
      f={'time':r.f()};n=r.var()
      if n:f.update(offset=r.var(),vertices=[r.f() for _ in range(n)])
      if j<count-1:r.curve(f)
      frames.append(f)
     ffd[skn][sn][key]=frames
  if ffd:a['ffd']=ffd
  draw=[]
  for _ in range(r.var()):
   offsets=[{'slot':slots[r.var()]['name'],'offset':r.signed()} for _ in range(r.var())];draw.append({'time':r.f(),'offsets':offsets})
  if draw:a['drawOrder']=draw
  ev=[]
  for _ in range(r.var()):
   f={'time':r.f(),'name':list(events)[r.var()],'int':r.zig(),'float':r.f()};f['string']=r.string() if r.byte() else events[f['name']]['string'];ev.append(f)
  if ev:a['events']=ev
  animations[name]=a
 assert r.pos==len(r.data),(r.pos,len(r.data))
 return {'skeleton':sk,'bones':bones,'ik':ik,'slots':slots,'skins':skins,'events':events,'animations':animations}
if __name__=='__main__':
 root=Path(__file__).resolve().parents[1];out=assets_dir()/'rikka_yurine/source/yurine-original.json';rig=convert(assets_dir()/'yurine/yurine.skel');out.write_text(json.dumps(rig,ensure_ascii=False,separators=(',',':')));print(len(rig['bones']), 'bones;',len(rig['animations']),'animations;',out)
