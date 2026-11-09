#!/usr/bin/env python3
"""Apply the user's illustrated head style while retaining Yurine body motion."""
from pathlib import Path
from asset_paths import assets_dir
from PIL import Image
import json,struct,math,copy
R=Path(__file__).resolve().parents[1];D=assets_dir()/'rikka_yurine';S=D/'source'
sheet=Image.open(S/'anime-head-final.png')
if sheet.mode!='RGBA' or sheet.getchannel('A').getextrema()[0]!=0:raise ValueError('True alpha required')
newnames=['anime_neutral','anime_blink','anime_happy','anime_pout','anime_pony','anime_ahoge'];newparts={}
for i,name in enumerate(newnames):
 x0,x1=i%3/3,(i%3+1)/3;y0,y1=i//3/2,(i//3+1)/2
 tile=sheet.crop((round(x0*sheet.width),round(y0*sheet.height),round(x1*sheet.width),round(y1*sheet.height)))
 box=tile.getchannel('A').point(lambda a:255 if a>24 else 0).getbbox()
 if not box:raise ValueError('Empty '+name)
 tile=tile.crop(box);tile.thumbnail((192,192) if i<4 else (128,128),Image.Resampling.LANCZOS)
 tile.save(D/'parts'/f'{name}.png');newparts[name]=tile
rig=json.loads((D/'rikka_yurine.json').read_text());
if any(b['name']=='rikka_ponytail' for b in rig['bones']):raise ValueError('Run build_rikka_reskin.py first')
skin=rig['skins']['default'];slots={s['name']:s for s in rig['slots']}
oldhead=['head','bianziL','bianziR','lex1','lex2','lex3','lex4','lex5','lex6','hat','fagu','face','Leye1','Reye1','mouth1','yanzhao']
for sn in oldhead:
 for a in skin[sn].values():a['color']='ffffff00';a['path']='hidden'
# A single coherent face+fringe drawing avoids seams between separate eye/patch assets.
base={'type':'region','x':42,'y':3,'rotation':-87.2937775,'width':98,'height':90,'color':'ffffffff'}
for name in newnames[:4]:skin['face'][name]={**base,'name':name,'path':name}
slots['face']['attachment']='anime_neutral'
rig['bones'] += [{'name':'rikka_ponytail','parent':'face','x':55,'y':-34},{'name':'rikka_ahoge','parent':'face','x':84,'y':-2}]
slots['head']['bone']='rikka_ponytail';slots['head']['attachment']='head'
skin['head']['head']={'name':'head','path':'anime_pony','type':'region','x':-16,'y':-12,'rotation':-87.2937775,'width':38,'height':58,'color':'ffffffff'}
slots['fagu']['bone']='rikka_ahoge';slots['fagu']['attachment']='fagu'
skin['fagu']['fagu']={'name':'fagu','path':'anime_ahoge','type':'region','x':12,'y':12,'rotation':-87.2937775,'width':45,'height':28,'color':'ffffffff'}
slots['hat']['bone']='rikka_ponytail';slots['hat']['attachment']='hat'
skin['hat']['hat']={'name':'hat','path':'hat','type':'region','x':18,'y':0,'rotation':-65,'width':18,'height':21,'color':'ffffffff'}
for name,a in rig['animations'].items():
 # Drive unified faces from original expression cues, preserving their timing.
 tracks={sn:a.get('slots',{}).get(sn,{}).get('attachment',[]) for sn in ['Leye1','Reye1','mouth1']}
 times=sorted({0}|{f['time'] for track in tracks.values() for f in track});timeline=[]
 for t in times:
  states={sn:next((f['name'] for f in reversed(track) if f['time']<=t),slots[sn].get('attachment')) for sn,track in tracks.items()}
  closed=any(str(states[sn]).endswith(('3','4')) for sn in ['Leye1','Reye1'])
  expression='anime_happy' if states['mouth1']=='mouth2' or name=='s' else 'anime_blink' if closed else 'anime_pout' if name=='attack' else 'anime_neutral'
  if not timeline or timeline[-1]['name']!=expression:timeline.append({'time':t,'name':expression})
 a.setdefault('slots',{}).setdefault('face',{})['attachment']=timeline
 duration=max(f.get('time',0) for ts in a['bones'].values() for frames in ts.values() for f in frames)
 for bone,amplitude,phase in [('rikka_ponytail',5,0),('rikka_ahoge',7,.8)]:
  amp=amplitude*(1.5 if name in ['move','s'] else 1)
  a['bones'][bone]={'rotate':[{'time':duration*i/8,'angle':amp*math.sin(2*math.pi*i/8+phase),'curve':[.25,0,.75,1]} for i in range(9)]}
# Keep only referenced atlas pieces, including hidden placeholder for unused old head meshes.
required={a.get('path',a.get('name',n)) for atts in skin.values() for n,a in atts.items()}
parts={n:(newparts[n] if n in newparts else Image.open(D/'parts'/f'{n}.png')) for n in required if n!='hidden'};parts['hidden']=Image.new('RGBA',(2,2))
W,H=1024,512;atlas=Image.new('RGBA',(W,H));lines=['rikka_yurine.png',f'size: {W},{H}','format: RGBA8888','filter: Nearest,Nearest','repeat: none'];x=y=2;rowh=0
for name,tile in sorted(parts.items(),key=lambda kv:kv[1].height,reverse=True):
 w,h=tile.size
 if x+w+2>W:x=2;y+=rowh+4;rowh=0
 if y+h+2>H:raise ValueError('Atlas overflow')
 atlas.alpha_composite(tile,(x,y));lines += [name,'  rotate: false',f'  xy: {x}, {y}',f'  size: {w}, {h}',f'  orig: {w}, {h}','  offset: 0, 0','  index: -1'];x+=w+4;rowh=max(rowh,h)
atlas.save(D/'rikka_yurine.png');(D/'rikka_yurine.atlas').write_text('\n'.join(lines)+'\n')
rgb=bytearray();a8=bytearray()
for r,g,b,a in atlas.getdata():rgb+=struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3));a8.append(a)
(D/'texture.rgb565').write_bytes(rgb);(D/'texture.a8').write_bytes(a8);(D/'rikka_yurine.json').write_text(json.dumps(rig,separators=(',',':')))
m=json.loads((D/'manifest.json').read_text());m.update(bones=len(rig['bones']),head='User anime reference; unified expressions; independent ponytail and ahoge bones',atlas_parts=len(parts));(D/'manifest.json').write_text(json.dumps(m,ensure_ascii=False,indent=2));print(len(parts),'atlas parts;',len(rig['bones']),'bones')
