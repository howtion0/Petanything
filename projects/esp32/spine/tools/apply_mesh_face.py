#!/usr/bin/env python3
"""Unified anime face with eye/lid/mouth skinning; original hair meshes retained."""
from pathlib import Path
from asset_paths import assets_dir
from PIL import Image
import json,struct,math,copy
R=Path(__file__).resolve().parents[1];D=assets_dir()/'rikka_yurine';S=D/'source'
im=Image.open(S/'anime-face-masks-final.png')
if im.mode!='RGBA' or im.getchannel('A').getextrema()[0]!=0:raise ValueError('True alpha required')
names=['anime_neutral','anime_blink','anime_happy','anime_pout'];newparts={}
for i,n in enumerate(names):
 tile=im.crop((round(i*im.width/4),0,round((i+1)*im.width/4),im.height));box=tile.getchannel('A').point(lambda a:255 if a>24 else 0).getbbox()
 if not box:raise ValueError(n+' empty')
 tile=tile.crop(box);tile.thumbnail((128,128),Image.Resampling.LANCZOS);tile.save(D/'parts'/f'{n}.png');newparts[n]=tile
rig=json.loads((D/'rikka_yurine.json').read_text());skin=rig['skins']['default'];slots={s['name']:s for s in rig['slots']};bones={b['name']:b for b in rig['bones']}
if 'rikka_lid' in bones:raise ValueError('Run build_rikka_reskin.py first')
face=copy.deepcopy(skin['face']['face']);angle=math.radians(face['rotation']);ca,sa=math.cos(angle),math.sin(angle)
def interp(t,keys):
 for (a,x),(b,y) in zip(keys,keys[1:]):
  if t<=b:return x+(y-x)*(t-a)/(b-a)
 return keys[-1][1]
def xy(u,v):
 # Register the front-view painting to Yurine's three-quarter facial landmarks.
 # Eye/patch/mouth centers become u=.84/.34/.62 in the original face region.
 amount=interp(v,[(0,0),(.35,.5),(.5,1),(.72,1),(.85,.65),(1,.65)])
 shift=interp(u,[(0,0),(.12,.20),(.8,.20),(1,.05)])
 pu=u+amount*shift;pv=interp(v,[(0,0),(.74,.74),(.86,.888),(1,1)])
 x=(pu-.5)*face['width'];y=(.5-pv)*face['height'];return face['x']+ca*x-sa*y,face['y']+sa*x+ca*y
ex,ey=xy(.64,.63);mx,my=xy(.49,.86)
for n,parent,x,y in [('rikka_lid','Leye1',ex,ey),('rikka_mouth','mouth1',mx,my)]:
 b=bones[parent];rig['bones'].append({'name':n,'parent':parent,'x':x-b['x'],'y':y-b['y']})
indices={b['name']:i for i,b in enumerate(rig['bones'])}
# Use the original face transform, with smoothly blended weights near eye/mouth.
us=[0,.06,.12,.2,.35,.5,.6,.64,.7,.8,.9,1];vs=[0,.35,.45,.5,.52,.6,.63,.66,.72,.74,.78,.84,.85,.86,.9,1];uvs=[];vertices=[];tri=[]
for v in vs:
 for u in us:
  x,y=xy(u,v);uvs += [u,v]
  ew=.85*max(0,1-((u-.64)/.20)**2-((v-.63)/.16)**2)**2
  mw=.8*max(0,1-((u-.49)/.20)**2-((v-.86)/.13)**2)**2
  weights=[(indices['face'],x,y,1-ew-mw)]
  if ew>0:weights.append((indices['rikka_lid'],x-ex,y-ey,ew))
  if mw>0:weights.append((indices['rikka_mouth'],x-mx,y-my,mw))
  vertices.append(len(weights))
  for b,px,py,w in weights:vertices += [b,px,py,w]
for j in range(len(vs)-1):
 for i in range(len(us)-1):
  a=j*len(us)+i;b=a+1;c=a+len(us);d=c+1;tri += [a,c,b,b,c,d]
for sn in ['face','Leye1','Reye1','mouth1','yanzhao']:
 for a in skin[sn].values():a['path']='hidden';a['color']='ffffff00'
for n in names:skin['face'][n]={'name':n,'path':n,'type':'skinnedmesh','uvs':uvs,'vertices':vertices,'triangles':tri,'hull':0,'color':'ffffffff','width':face['width'],'height':face['height']}
slots['face']['attachment']='anime_neutral'
# Root the ribbon in the original right-side weighted hair chain.
bones['hat'].update(parent='bianziL',x=36,y=0,rotation=0,scaleX=1/.48,scaleY=1/.48)
skin['hat']['hat'].update(x=0,y=0,width=23,height=22,rotation=-75)
for name,a in rig['animations'].items():
 tracks={sn:a.get('slots',{}).get(sn,{}).get('attachment',[]) for sn in ['Leye1','mouth1']};times=sorted({0}|{f['time'] for tr in tracks.values() for f in tr});timeline=[];lid={0:1.0};mouth=[]
 duration=max(f.get('time',0) for ts in a['bones'].values() for fs in ts.values() for f in fs)
 for t in times:
  states={sn:next((f['name'] for f in reversed(tr) if f['time']<=t),slots[sn].get('attachment')) for sn,tr in tracks.items()}
  closed=str(states['Leye1']).endswith(('3','4'))
  expr='anime_happy' if states['mouth1']=='mouth2' or name=='s' else 'anime_blink' if closed else 'anime_pout' if name=='attack' else 'anime_neutral'
  if not timeline or timeline[-1]['name']!=expr:timeline.append({'time':t,'name':expr})
  if closed:lid[max(0,t-.06)]=1;lid[t]=.72
  else:lid[t]=.88 if t>0 else 1;lid[min(duration,t+.06)]=1
  mouth.append({'time':t,'x':1.04 if states['mouth1']=='mouth2' else 1,'y':1,'curve':[.25,0,.75,1]})
 a.setdefault('slots',{}).setdefault('face',{})['attachment']=timeline
 a['bones']['rikka_lid']={'scale':[{'time':t,'x':x,'y':1,'curve':[.25,0,.75,1]} for t,x in sorted(lid.items())]}
 a['bones']['rikka_mouth']={'scale':mouth}
required={a.get('path',a.get('name',n)) for atts in skin.values() for n,a in atts.items()};parts={n:(newparts[n] if n in newparts else Image.open(D/'parts'/f'{n}.png')) for n in required if n!='hidden'};parts['hidden']=Image.new('RGBA',(2,2))
W,H=1024,512;atlas=Image.new('RGBA',(W,H));lines=['rikka_yurine.png',f'size: {W},{H}','format: RGBA8888','filter: Nearest,Nearest','repeat: none'];x=y=2;rowh=0
for n,tile in sorted(parts.items(),key=lambda kv:(-kv[1].height,kv[0])):
 w,h=tile.size
 if x+w+2>W:x=2;y+=rowh+4;rowh=0
 if y+h+2>H:raise ValueError('Atlas overflow')
 atlas.alpha_composite(tile,(x,y));lines += [n,'  rotate: false',f'  xy: {x}, {y}',f'  size: {w}, {h}',f'  orig: {w}, {h}','  offset: 0, 0','  index: -1'];x+=w+4;rowh=max(rowh,h)
atlas.save(D/'rikka_yurine.png');(D/'rikka_yurine.atlas').write_text('\n'.join(lines)+'\n');rgb=bytearray();a8=bytearray()
for r,g,b,a in atlas.getdata():rgb+=struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3));a8.append(a)
(D/'texture.rgb565').write_bytes(rgb);(D/'texture.a8').write_bytes(a8);(D/'rikka_yurine.json').write_text(json.dumps(rig,separators=(',',':')))
m=json.loads((D/'manifest.json').read_text());m.update(bones=len(rig['bones']),atlas_parts=len(parts),face='Anime style; weighted face mesh bound to original face, Leye1/lid and mouth1/mouth bones',hair='Original mesh topology, weights and animation curves; ribbon parent is bianziL');(D/'manifest.json').write_text(json.dumps(m,ensure_ascii=False,indent=2));print(len(parts),'parts;',len(rig['bones']),'bones;',len(uvs)//2,'face vertices')
