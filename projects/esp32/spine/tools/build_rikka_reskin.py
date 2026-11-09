#!/usr/bin/env python3
"""Build Rikka artwork on Yurine's original weighted rig and animation curves."""
from pathlib import Path
from asset_paths import assets_dir
from PIL import Image
import json,struct,copy,math
from spine21_to_json import convert
R=Path(__file__).resolve().parents[1];D=assets_dir()/'rikka_yurine';S=D/'source'
groups=json.loads((S/'groups.json').read_text());regions=json.loads((S/'regions.json').read_text());parts={}
for group,names in groups.items():
 im=Image.open(S/f'final-{group}.png')
 if im.mode!='RGBA' or im.getchannel('A').getextrema()[0]!=0:raise ValueError(f'{group}: real alpha required')
 rows=(len(names)+3)//4
 for i,name in enumerate(names):
  cell=4 if name=='Reye4' else i
  x0,x1=cell%4/4,(cell%4+1)/4;y0,y1=cell//4/rows,(cell//4+1)/rows
  if group=='body':
   ys=[0,.20,.40,.64,.81,1];y0,y1=ys[i//4],ys[i//4+1]
   if name=='body':x0=.728
  if group=='hair_weapon':
   ys=[0,.298,.596,.862,1];y0,y1=ys[i//4],ys[i//4+1]
   if name=='fagu':x0,x1=.475,.68
   if name=='gun':x0,x1=.69,1
  if group=='face':
   boxes=[(20,20,470,390),(510,90,770,310),(850,140,1120,310),(1180,180,1510,310),(100,400,370,540),(500,355,770,595),(845,410,1125,590),(1180,445,1500,560),(100,400,370,540),(330,650,480,730),(690,625,850,765),(990,650,1200,750),(65,750,600,995)]
   ax,ay,bx,by=boxes[i];x0,x1=ax/1536,bx/1536;y0,y1=ay/1024,by/1024
  tile=im.crop((round(x0*im.width),round(y0*im.height),round(x1*im.width),round(y1*im.height)))
  box=tile.getchannel('A').point(lambda a:255 if a>24 else 0).getbbox()
  if not box:raise ValueError(f'{name}: empty')
  tile=tile.crop(box);old=Image.open(S/f'original-{name}.png');bbox=old.getchannel('A').getbbox()
  if bbox is None:raise ValueError(name+' original empty')
  w,h=old.size;target=Image.new('RGBA',(w*2,h*2));bx,by,ex,ey=bbox
  # Preserve the original region's transparent margins, essential for eyelid pivots.
  tw,th=(ex-bx)*2,(ey-by)*2
  if name.startswith('gun') or name in ['hat','fagu']:
   tile.thumbnail((tw,th),Image.Resampling.LANCZOS)
   target.alpha_composite(tile,(bx*2+(tw-tile.width)//2,by*2+(th-tile.height)//2))
  else:target.alpha_composite(tile.resize((tw,th),Image.Resampling.LANCZOS),(bx*2,by*2))
  target.save(D/'parts'/f'{name}.png');parts[name]=target
# Shelf pack without rotation: preserve normalized UVs and original rig attachment sizes.
W,H=1024,512;atlas=Image.new('RGBA',(W,H));x=y=rowh=2;lines=['rikka_yurine.png',f'size: {W},{H}','format: RGBA8888','filter: Nearest,Nearest','repeat: none']
for name in sorted(parts,key=lambda n:parts[n].height,reverse=True):
 tile=parts[name];w,h=tile.size
 if x+w+2>W:x=2;y+=rowh+4;rowh=0
 if y+h+2>H:raise ValueError('Atlas overflow')
 atlas.alpha_composite(tile,(x,y));lines += [name,'  rotate: false',f'  xy: {x}, {y}',f'  size: {w}, {h}',f'  orig: {w}, {h}','  offset: 0, 0','  index: -1'];x+=w+4;rowh=max(rowh,h)
atlas.save(D/'rikka_yurine.png');(D/'rikka_yurine.atlas').write_text('\n'.join(lines)+'\n')
rgb=bytearray();a8=bytearray()
for r,g,b,a in atlas.getdata():rgb+=struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3));a8.append(a)
(D/'texture.rgb565').write_bytes(rgb);(D/'texture.a8').write_bytes(a8)
rig=convert(assets_dir()/'yurine/yurine.skel');rig['skeleton']['hash']='rikka-yurine-reskin-v2';rig['skeleton']['images']='parts/'
bones={b['name']:b for b in rig['bones']};skin=rig['skins']['default']
# Retain the original weighted hair chains but shorten them to a bob + side tuft.
bones['bianziL'].update(scaleX=.48,scaleY=.48)
bones['bianziR'].update(scaleX=.24,scaleY=.24)
# Hat becomes a small side ribbon. Hairband becomes an independently animated ahoge.
bones['hat'].update(parent='bianziL',x=36,y=0,rotation=0,scaleX=1/.48,scaleY=1/.48)
skin['hat']['hat'].update(x=0,y=0,width=23,height=22,rotation=-75)
bones['fagu'].update(x=76,y=3)
skin['fagu']['fagu'].update(x=0,y=0,width=35,height=25)
# The new torso already contains the neck bow; hide duplicate old bow overlays.
for slot in ['HDJ1','HDJ2','HDJ3','HDJ4']:
 for attachment in skin[slot].values():attachment['color']='ffffff00'
# Align the curved handle's shaft with the canopy mesh centerline.
for slot in ['gun','gun4','gun7']:skin[slot]['gun1']['y']=-3.0
# Rikka's eyepatch covers the opposite eye to Yurine's.
skin['yanzhao']['yanzhao']['scaleX']=-1
for name,a in rig['animations'].items():
 duration=max((f.get('time',0) for ts in a['bones'].values() for frames in ts.values() for f in frames),default=1)
 # Preserve body/limbs/FFD/draw-order exactly; only head accessories get new motion.
 a['bones']['hat']={'rotate':[{'time':0,'angle':-3,'curve':[.25,0,.75,1]},{'time':duration/2,'angle':3,'curve':[.25,0,.75,1]},{'time':duration,'angle':-3}]}
 a['bones']['fagu']={'rotate':[{'time':0,'angle':-5,'curve':[.25,0,.75,1]},{'time':duration*.5,'angle':6,'curve':[.25,0,.75,1]},{'time':duration,'angle':-5}]}
(D/'rikka_yurine.json').write_text(json.dumps(rig,ensure_ascii=False,separators=(',',':')))
(D/'manifest.json').write_text(json.dumps({'character':'小鸟游六花','base_rig':'花园百合铃 / Spine 2.1.27','bones':len(rig['bones']),'slots':len(rig['slots']),'animations':list(rig['animations']),'texture':[W,H],'format':'RGB565_LE+A8 straight','art':'AI-generated reskin, original mesh weights and body animation curves retained','hair':'shortened original weighted chains, repositioned ribbon and animated ahoge','weapon':'umbrella replaces gun parts','original_preserved':'../yurine'},ensure_ascii=False,indent=2))
print('Packed',len(parts),'parts,',len(rig['bones']),'bones,',len(rig['animations']),'original animations')
