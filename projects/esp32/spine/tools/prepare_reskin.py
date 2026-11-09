from pathlib import Path
from asset_paths import assets_dir
from PIL import Image,ImageDraw
import json
R=Path(__file__).resolve().parents[1];D=assets_dir()/'rikka_yurine/source';A=assets_dir()/'yurine'
raw=(A/'texture.rgb565').read_bytes();alpha=(A/'texture.a8').read_bytes();im=Image.new('RGBA',(1024,128));im.putdata([((v:=int.from_bytes(raw[i*2:i*2+2],'little'))>>11<<3,((v>>5)&63)<<2,(v&31)<<3,a) for i,a in enumerate(alpha)])
lines=(A/'yurine.atlas').read_text().splitlines();regions={}
for i,l in enumerate(lines):
 if l and not l.startswith(' ') and ':' not in l and not l.endswith('.png'):
  fields=dict(x.strip().split(': ',1) for x in lines[i+1:i+7]);x,y=map(int,fields['xy'].split(','));w,h=map(int,fields['size'].split(','));rot=fields['rotate']=='true';tile=im.crop((x,y,x+(h if rot else w),y+(w if rot else h)))
  if rot:tile=tile.transpose(Image.Transpose.ROTATE_270)
  regions[l]=dict(width=w,height=h);tile.save(D/f'original-{l}.png')
groups={'body':['Larm1','Larm2','Rarm1','Rarm2','Lleg1','Lleg2','Rleg1','Rleg2','Lhand','Lhand2','Rhand','body','HDJ1','HDJ2','HDJ3','HDJ4','HDJL1','HDJL2','HDJR1','HDJR2'], 'face':['face','Leye1','Leye2','Leye3','Leye4','Reye1','Reye2','Reye3','Reye4','mouth1','mouth2','mouth3','yanzhao'], 'hair_weapon':['head','lex1','lex2','lex3','lex4','lex5','lex6','bianziL','bianziR','hat','fagu','gun','gun1','gun2','gun3','shadow']}
for group,names in groups.items():
 sheet=Image.new('RGBA',(1024,((len(names)+3)//4)*256));draw=ImageDraw.Draw(sheet)
 for i,n in enumerate(names):
  tile=Image.open(D/f'original-{n}.png');tile.thumbnail((200,200));tile=tile.resize((round(tile.width*min(200/tile.width,200/tile.height)),round(tile.height*min(200/tile.width,200/tile.height))))
  x=i%4*256;y=i//4*256;sheet.alpha_composite(tile,(x+(256-tile.width)//2,y+(240-tile.height)//2));draw.text((x+10,y+238),str(i+1)+' '+n,fill='white')
 sheet.save(D/f'template-{group}.png')
(D/'groups.json').write_text(json.dumps(groups,indent=2));(D/'regions.json').write_text(json.dumps(regions,indent=2))
