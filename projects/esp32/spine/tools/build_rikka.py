#!/usr/bin/env python3
"""Pack AI cutout parts and author an editable Spine 2.1 JSON rig.
Only deterministic atlas extraction/packing here; artwork comes from imagegen.
"""
from pathlib import Path
from asset_paths import assets_dir
from PIL import Image
import json,struct,math
R=Path(__file__).resolve().parents[1];D=assets_dir()/'rikka'
im=Image.open(D/'source/parts-grid.png').convert('RGBA');cw,ch=im.width//4,im.height//4
names=['head','torso','skirt','umbrella','upper_l','lower_l','upper_r','lower_r','thigh_l','shin_l','thigh_r','shin_r','blink','smile','magic']
parts={}
for i,name in enumerate(names):
 xs=[0,.30,.535,.79,1];ys=[0,.308,.517,.718,1]
 tile=im.crop((round(xs[i%4]*im.width),round(ys[i//4]*im.height),round(xs[i%4+1]*im.width),round(ys[i//4+1]*im.height)))
 box=tile.getchannel('A').point(lambda a:255 if a>20 else 0).getbbox()
 if not box:raise ValueError(name+' empty')
 tile=tile.crop(box);tile.thumbnail((112,112),Image.Resampling.LANCZOS);tile.save(D/'parts'/f'{name}.png');parts[name]=tile
# 4x4 cells, 2px gutters. 1024 square raw atlas, with original PNG retained.
atlas=Image.new('RGBA',(512,512));regions={}
for i,(name,tile) in enumerate(parts.items()):
 x=(i%4)*128+4;y=(i//4)*128+4;atlas.paste(tile,(x,y));regions[name]=(x,y,*tile.size)
atlas.save(D/'rikka.png')
text=['rikka.png','size: 512,512','format: RGBA8888','filter: Nearest,Nearest','repeat: none']
for name,(x,y,w,h) in regions.items():text += [name,'  rotate: false',f'  xy: {x}, {y}',f'  size: {w}, {h}',f'  orig: {w}, {h}','  offset: 0, 0','  index: -1']
(D/'rikka.atlas').write_text('\n'.join(text)+'\n')
rgb=bytearray();a8=bytearray()
for r,g,b,a in atlas.getdata():rgb+=struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3));a8.append(a)
(D/'texture.rgb565').write_bytes(rgb);(D/'texture.a8').write_bytes(a8)
bones=[{'name':'root'},{'name':'body','parent':'root','y':90},{'name':'head','parent':'body','y':68},
 {'name':'upper_l','parent':'body','x':-25,'y':54},{'name':'lower_l','parent':'upper_l','y':-30},
 {'name':'upper_r','parent':'body','x':25,'y':54},{'name':'lower_r','parent':'upper_r','y':-30},
 {'name':'thigh_l','parent':'root','x':-12,'y':83},{'name':'shin_l','parent':'thigh_l','y':-34},
 {'name':'thigh_r','parent':'root','x':12,'y':83},{'name':'shin_r','parent':'thigh_r','y':-34},
 {'name':'skirt','parent':'body'},{'name':'umbrella','parent':'lower_r','y':-30},{'name':'magic','parent':'body','y':62}]
# attachment x/y positions relative to bone. Overlap at every joint.
spec={'head':('head',0,39,100),'torso':('body',0,35,76),'skirt':('skirt',0,0,49),
 'upper_l':('upper_l',0,-14,36),'lower_l':('lower_l',0,-15,39),'upper_r':('upper_r',0,-14,36),'lower_r':('lower_r',0,-15,39),
 'thigh_l':('thigh_l',0,-16,39),'shin_l':('shin_l',0,-22,50),'thigh_r':('thigh_r',0,-16,39),'shin_r':('shin_r',0,-22,50),
 'umbrella':('umbrella',0,-43,110),'magic':('magic',0,0,150)}
order=['magic','thigh_l','shin_l','thigh_r','shin_r','upper_l','upper_r','torso','skirt','lower_l','lower_r','umbrella','head']
slots=[];skin={}
for name in order:
 bone,x,y,h=spec[name];w=h*parts[name].width/parts[name].height
 slots.append({'name':name,'bone':bone,**({} if name in ['magic','umbrella'] else {'attachment':name})})
 skin[name]={name:{'name':name,'type':'region','x':x,'y':y,'width':round(w,3),'height':h}}
 if name=='head':
  for alt in ['blink','smile']:skin[name][alt]={'name':alt,'type':'region','x':x,'y':y,'width':round(w,3),'height':h}
def rot(*pairs):return [{'time':t,'angle':a} for t,a in pairs]
def trans(*pairs):return [{'time':t,'x':x,'y':y} for t,x,y in pairs]
def attach(*pairs):return [{'time':t,'name':n} for t,n in pairs]
animations={
 'wait':{'bones':{'body':{'translate':trans((0,0,0),(1,0,2),(2,0,0))},'head':{'rotate':rot((0,-2),(1,2),(2,-2))}},'slots':{'head':{'attachment':attach((0,'head'),(1.55,'blink'),(1.67,'head'),(2,'head'))}}},
 'wave':{'bones':{'upper_r':{'rotate':rot((0,0),(.35,145),(1.6,145),(2,0))},'lower_r':{'rotate':rot((0,0),(.35,-20),(.6,15),(.85,-20),(1.1,15),(1.35,-20),(1.6,15),(2,0))},'head':{'rotate':rot((0,0),(.4,-8),(1.6,-8),(2,0))}},'slots':{'head':{'attachment':attach((0,'head'),(.4,'smile'),(1.7,'head'),(2,'head'))}}},
 'nod':{'bones':{'head':{'rotate':rot((0,0),(.3,-8),(.6,7),(.9,-8),(1.2,7),(1.6,0)),'translate':trans((0,0,0),(.3,0,-3),(.6,0,1),(1.6,0,0))}}},
 'walk':{'bones':{b:{'rotate':rot((0,a),(.25,-a),(.5,a),(.75,-a),(1,a))} for b,a in [('thigh_l',20),('thigh_r',-20),('shin_l',-12),('shin_r',12),('upper_l',-15),('upper_r',15)]}},
 'jump':{'bones':{'root':{'translate':trans((0,0,0),(.2,0,-8),(.5,0,35),(.8,0,0),(1,0,0))},'upper_l':{'rotate':rot((0,0),(.5,-100),(1,0))},'upper_r':{'rotate':rot((0,0),(.5,100),(1,0))},'shin_l':{'rotate':rot((0,0),(.5,-25),(1,0))},'shin_r':{'rotate':rot((0,0),(.5,25),(1,0))}}},
 'cast':{'bones':{'upper_r':{'rotate':rot((0,0),(.5,110),(1.5,110),(2,0))},'lower_r':{'rotate':rot((0,0),(.5,25),(1.5,25),(2,0))},'head':{'rotate':rot((0,0),(.5,-10),(1.5,-10),(2,0))},'magic':{'rotate':rot((0,0),(2,160))}},'slots':{'magic':{'attachment':attach((0,None),(.4,'magic'),(1.7,None),(2,None))}}},
 'umbrella':{'bones':{'umbrella':{'rotate':rot((0,-45),(.5,-60),(1,-30),(1.5,-60),(2,-45))},'upper_r':{'rotate':rot((0,0),(.3,45),(1.8,45),(2,0))}},'slots':{'umbrella':{'attachment':attach((0,None),(.3,'umbrella'),(1.8,None),(2,None))}}},
 'victory':{'bones':{'upper_l':{'rotate':rot((0,0),(.4,-140),(1.6,-140),(2,0))},'upper_r':{'rotate':rot((0,0),(.4,140),(1.6,140),(2,0))},'body':{'translate':trans((0,0,0),(.4,0,5),(.8,0,0),(1.2,0,5),(1.6,0,0),(2,0,0))}},'slots':{'head':{'attachment':attach((0,'head'),(.3,'smile'),(1.8,'head'),(2,'head'))}}}
}
# Extra acting beats use coordinated expressions, anticipation and recovery.
def face(*pairs):return {'head':{'attachment':attach(*pairs)}}
animations.update({
 'tilt':{'bones':{'head':{'rotate':rot((0,0),(.4,-16),(.9,-16),(1.3,12),(1.8,12),(2.2,0))}},'slots':face((0,'head'),(.85,'blink'),(1,'head'),(2.2,'head'))},
 'laugh':{'bones':{'body':{'translate':trans((0,0,0),(.3,0,3),(.5,0,0),(.7,0,3),(.9,0,0),(1.1,0,3),(1.3,0,0),(1.8,0,0))},'head':{'rotate':rot((0,0),(.3,-7),(1.4,-7),(1.8,0))}},'slots':face((0,'head'),(.2,'smile'),(1.5,'blink'),(1.65,'head'),(1.8,'head'))},
 'shy':{'bones':{'head':{'rotate':rot((0,0),(.5,14),(1.6,14),(2.2,0)),'translate':trans((0,0,0),(.5,0,-4),(1.6,0,-4),(2.2,0,0))},'upper_l':{'rotate':rot((0,0),(.5,-35),(1.6,-35),(2.2,0))},'lower_l':{'rotate':rot((0,0),(.5,-100),(1.6,-100),(2.2,0))}},'slots':face((0,'head'),(.5,'blink'),(1.2,'head'),(1.5,'smile'),(2,'head'),(2.2,'head'))},
 'no_no':{'bones':{'head':{'rotate':rot((0,0),(.25,-12),(.5,12),(.75,-12),(1,12),(1.3,0),(1.6,0))}},'slots':face((0,'head'),(.2,'blink'),(1.1,'head'),(1.6,'head'))},
 'bow':{'bones':{'body':{'translate':trans((0,0,0),(.6,0,-12),(1.2,0,-12),(1.9,0,0))},'head':{'rotate':rot((0,0),(.6,18),(1.2,18),(1.9,0))}},'slots':face((0,'head'),(.4,'blink'),(1.5,'smile'),(1.9,'head'))},
 'dance':{'bones':{'root':{'translate':trans((0,0,0),(.4,-12,0),(.8,0,6),(1.2,12,0),(1.6,0,6),(2,0,0))},'head':{'rotate':rot((0,0),(.4,12),(1.2,-12),(2,0))},'upper_l':{'rotate':rot((0,0),(.4,-100),(.8,-40),(1.2,-100),(1.6,-40),(2,0))},'upper_r':{'rotate':rot((0,0),(.4,40),(.8,100),(1.2,40),(1.6,100),(2,0))},'skirt':{'rotate':rot((0,0),(.4,7),(1.2,-7),(2,0))}},'slots':face((0,'head'),(.3,'smile'),(1.8,'head'),(2,'head'))},
 'sleepy':{'bones':{'head':{'rotate':rot((0,0),(.7,15),(1.4,19),(1.65,-5),(2.2,0))}},'slots':face((0,'head'),(.5,'blink'),(1.65,'head'),(1.85,'blink'),(2,'head'),(2.2,'head'))},
 'power_up':{'bones':{'root':{'translate':trans((0,0,0),(.4,0,-6),(.7,0,12),(1.5,0,12),(2.1,0,0))},'upper_l':{'rotate':rot((0,0),(.7,-110),(1.5,-110),(2.1,0))},'upper_r':{'rotate':rot((0,0),(.7,110),(1.5,110),(2.1,0))},'magic':{'rotate':rot((0,0),(2.1,300))}},'slots':{**face((0,'head'),(.3,'blink'),(.7,'smile'),(1.8,'head'),(2.1,'head')),'magic':{'attachment':attach((0,None),(.5,'magic'),(1.8,None),(2.1,None))}}}
})
rig={'skeleton':{'hash':'openspine-rikka-v1','spine':'2.1.27','width':220,'height':265},'bones':bones,'slots':slots,'skins':{'default':skin},'animations':animations}
(D/'rikka.json').write_text(json.dumps(rig,ensure_ascii=False,indent=2))
(D/'manifest.json').write_text(json.dumps({'character':'小鸟游六花','type':'AI-generated fan-art cutout rig','format':'Spine 2.1 JSON','texture':[512,512],'alpha':'straight','bones':len(bones),'slots':len(slots),'animations':list(animations),'reference':'https://www.anime-chu-2.com/tv2nd/character/rikka/'},ensure_ascii=False,indent=2))
print('Rig ready',len(bones),'bones',len(slots),'slots',len(animations),'animations')
