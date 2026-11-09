#!/usr/bin/env python3
"""Unified anime face with eye/lid/mouth skinning; original hair meshes retained."""
from pathlib import Path
from asset_paths import assets_dir
from PIL import Image
import json,struct,math,copy
R=Path(__file__).resolve().parents[1];D=assets_dir()/'rikka_yurine';S=D/'source'
im=Image.open(S/'coherent-head-v2/final-faces.png')
if im.mode!='RGBA' or im.getchannel('A').getextrema()[0]!=0:raise ValueError('True alpha required')
names=['anime_neutral','anime_smile','anime_blink','anime_happy','anime_pout','anime_smug','anime_sad','anime_cry'];newparts={}
for i,n in enumerate(names):
 tile=im.crop((round((i%4)*im.width/4),round((i//4)*im.height/2),round((i%4+1)*im.width/4),round((i//4+1)*im.height/2)));box=tile.getchannel('A').point(lambda a:255 if a>24 else 0).getbbox()
 if not box:raise ValueError(n+' empty')
 tile=tile.crop(box);tile.thumbnail((80,80),Image.Resampling.LANCZOS);tile.save(D/'parts'/f'{n}.png');newparts[n]=tile
rig=json.loads((D/'rikka_yurine.json').read_text());skin=rig['skins']['default'];slots={s['name']:s for s in rig['slots']};bones={b['name']:b for b in rig['bones']}
if 'rikka_lid' in bones:raise ValueError('Run build_rikka_reskin.py first')
face=copy.deepcopy(skin['face']['face']);angle=math.radians(face['rotation']);ca,sa=math.cos(angle),math.sin(angle)
def interp(t,keys):
 for (a,x),(b,y) in zip(keys,keys[1:]):
  if t<=b:return x+(y-x)*(t-a)/(b-a)
 return keys[-1][1]
def xy(u,v):
 # Mild registration of the body-derived face; taper the jaw beneath the hair.
 pu=.12+.88*u
 jaw=max(0,(v-.74)/.26)
 pu=.58+(pu-.58)*(1-.16*jaw)
 pv=interp(v,[(0,0),(.64,.63),(.88,.89),(1,1)])
 x=(pu-.5)*face['width'];y=(.5-pv)*face['height'];return face['x']+ca*x-sa*y,face['y']+sa*x+ca*y
ex,ey=xy(.76,.64);mx,my=xy(.49,.88)
for n,parent,x,y in [('rikka_lid','Leye1',ex,ey),('rikka_mouth','mouth1',mx,my)]:
 b=bones[parent];rig['bones'].append({'name':n,'parent':parent,'x':x-b['x'],'y':y-b['y']})
indices={b['name']:i for i,b in enumerate(rig['bones'])}
# Use the original face transform, with smoothly blended weights near eye/mouth.
us=[0,.06,.12,.2,.35,.5,.6,.64,.7,.8,.9,1];vs=[0,.35,.45,.5,.52,.6,.63,.66,.72,.74,.78,.84,.85,.86,.9,1];uvs=[];vertices=[];tri=[]
for v in vs:
 for u in us:
  x,y=xy(u,v);uvs += [u,v]
  ew=.85*max(0,1-((u-.76)/.20)**2-((v-.64)/.16)**2)**2
  mw=.8*max(0,1-((u-.49)/.20)**2-((v-.88)/.13)**2)**2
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
# Expression keyframes are tied to phases of the existing motions.
phases={
 'attack':[(0,'anime_smug'),(.18,'anime_pout'),(.75,'anime_happy')],
 'die':[(0,'anime_sad'),(.25,'anime_cry'),(.8,'anime_blink')],
 'move':[(0,'anime_neutral'),(.4,'anime_smile'),(.88,'anime_neutral')],
 'reload':[(0,'anime_neutral'),(.25,'anime_pout'),(.55,'anime_smug'),(.85,'anime_smile')],
 's':[(0,'anime_smug'),(.2,'anime_happy'),(.65,'anime_smile'),(.9,'anime_neutral')],
 'victory':[(0,'anime_neutral'),(.12,'anime_smile'),(.3,'anime_happy'),(.65,'anime_smug'),(.85,'anime_smile')],
 'victoryloop':[(0,'anime_smile'),(.5,'anime_happy'),(.9,'anime_smile')],
 'wait':[(0,'anime_neutral')]
}
for name,a in rig['animations'].items():
 duration=max(f.get('time',0) for ts in a['bones'].values() for fs in ts.values() for f in fs)
 expr={round(t*duration,5):e for t,e in phases[name]}
 lid={0:1.0};mouth={0:1.0}
 # Continuous eyelid compression anticipates the closed drawing and eases open.
 blink_times=[f['time'] for f in a.get('slots',{}).get('Leye1',{}).get('attachment',[]) if str(f.get('name','')).endswith(('3','4'))]
 last=-1
 for t in blink_times:
  if t-last<.15 or t+.24>duration:continue
  last=t;base=next((expr[k] for k in sorted(expr,reverse=True) if k<=t),'anime_neutral')
  lid.update({max(0,t-.09):1,t:.42,t+.12:.42,t+.24:1})
  expr[t]='anime_blink';expr[t+.14]=base
 for t,e in sorted(expr.items()):
  if e in ('anime_happy','anime_cry'):
   mouth[max(0,t-.06)]=1;mouth[t]=1.1;mouth[min(duration,t+.16)]=1
 a.setdefault('slots',{}).setdefault('face',{})['attachment']=[{'time':t,'name':e} for t,e in sorted(expr.items())]
 for bone,keys in [('rikka_lid',lid),('rikka_mouth',mouth)]:
  a['bones'][bone]={'scale':[dict(time=t,x=x,y=1,**({'curve':[.25,0,.75,1]} if i<len(keys)-1 else {})) for i,(t,x) in enumerate(sorted(keys.items()))]}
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
