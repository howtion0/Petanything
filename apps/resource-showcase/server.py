"""Loopback-only showcase. Never expose the repository as a static file root."""
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit
from functools import partial
import argparse
import hashlib
import json
import threading
import zipfile

ROOT = Path(__file__).resolve().parents[2]
WEB = Path(__file__).resolve().parent
LOCAL = ROOT / '.local/resource-showcase'
MOUNTS = {
    'hiyori': ROOT / '.local/assets/rk3506-live2d/assets/resources/Hiyori',
    'yachiyo': LOCAL / 'imports/yachiyo',
    'ds': ROOT / 'assets/live2d/ds-whale/DS鼠控版',
    'atri': ROOT / 'assets/live2d/ATRI_lvgl_1024',
    'haru': ROOT / 'assets/live2d/Haru',
    'rikka': ROOT / 'assets/spine/rikka',
    'yurine': ROOT / 'assets/spine/rikka_yurine',
    'yurine-original': ROOT / 'assets/spine/gfl-yurine',
    'beagle': ROOT / 'assets/picture/bigeduodong-source',
}
RESOURCES = [
    dict(id='hiyori',name='Hiyori Live2D',kind='Live2D',subtitle='温柔的笑容，藏着十种小小心情。',tone='sand',model='Hiyori.model3.json',format='Cubism · 2048 贴图',motion='10 组原生动作',bundle='hiyori'),
    dict(id='yachiyo',name='八千代 Yachiyo Live2D',kind='Live2D',subtitle='轻轻打个招呼，八千代就在这里。',tone='lilac',model='yachiyo.model3.json',format='Cubism · 2048 贴图',motion='待机 · 问候 · 反馈',bundle='yachiyo'),
    dict(id='ds',name='DS 鲸鱼娘 Live2D',kind='Live2D',subtitle='来自海洋的小伙伴，带着原生待机动作。',tone='sky',model='c_0120.model3.json',idleMotion='motions/idle.motion3.json',format='Cubism · 2048 + 1024 贴图',motion='鼠控版 · 原生 idle',bundle='ds'),
    dict(id='atri',name='ATRI Live2D',kind='Live2D',subtitle='轻轻呼吸，目光跟随你的鼠标。',tone='sage',model='ATRI_lvgl_1024.model3.json',format='Cubism · 1024 贴图',motion='呼吸与目光',bundle='atri'),
    dict(id='atri-coin',name='ATRI 接金币',kind='小游戏',subtitle='移动鼠标，和 ATRI 一起接住掉下来的星星。',tone='sage',game='game.html',format='HTML5 · Canvas + Live2D',motion='鼠标控制 · 计分 · 3 次机会',icon='✦'),
    dict(id='rikka-jump',name='六花跳一跳',kind='小游戏',subtitle='模仿小恐龙，按空格跳过障碍，看六花能跑多远。',tone='rose',game='jump.html',format='HTML5 · Canvas + Spine',motion='空格跳跃 · 无限跑酷',icon='⌁'),
    dict(id='rikka',name='六花（简版）Spine',kind='Spine',subtitle='小小的挥手，也能点亮桌面。',tone='lilac',model='rikka.json',atlas='rikka.atlas',animation='wave',format='Spine 2.1 · 512 贴图',motion='wave · 挥手',bundle='rikka'),
    dict(id='beagle',name='比格 帧序列',kind='帧序列',subtitle='跑步、跳跃、待机，都在同一个资源包。',tone='sand',sheet='pet/esp32/source/spritesheet-master.webp',manifest='pet/esp32/manifests/animation-manifest.json',state='drag_right',format='WebP 图集 · 73 帧 · 192 × 208',motion='9 组动画 + 16 向视线',bundle='beagle'),
    dict(id='haru',name='Haru Live2D',kind='Live2D',subtitle='打个招呼，今天也要元气满满。',tone='rose',model='Haru.model3.json',format='Cubism · 2048 贴图',motion='Idle · 原生动作',bundle='haru'),
    dict(id='yurine',name='六花 Spine',kind='Spine',subtitle='同一份喜欢，另一种动作表达。',tone='mint',model='rikka_yurine.json',atlas='rikka_yurine.atlas',animation='wait',format='Spine 2.1 · 1024 × 512',motion='wait · 待机',bundle='yurine'),
    dict(id='yurine-original',name='百合铃 Spine',kind='Spine',subtitle='原版角色，保留原骨架、图集与动作。',tone='rose',model='/generated/yurine-original.json',atlas='yurine.atlas',animation='wait',format='Spine 2.1 · 1024 × 128',motion='原版 · 8 组动作',bundle='yurine-original'),
]
PUBLIC = {x: WEB / x for x in ['index.html','style.css','app.js','players.js','spine-compat.js','spine-data.js','wheel.js','game.html','game.css','game.js','jump.html','jump.css','jump.js']}
EXTENSIONS = {'.json','.moc3','.png','.webp','.jpg','.jpeg','.atlas','.skel','.wav','.txt','.md'}
ZIP_LOCK = threading.Lock()

def confined(base, relative):
    base = base.resolve()
    path = (base / relative).resolve()
    return path if path.is_relative_to(base) and path.is_file() else None

def bundle_files(key):
    base = MOUNTS[key].resolve()
    if key == 'beagle':
        paths = [base / 'pet/esp32/source/spritesheet-master.webp',base / 'pet/esp32/manifests/animation-manifest.json',base / 'README_先看.md']
    else:
        paths = [p for p in base.rglob('*') if p.is_file() and p.suffix.lower() in EXTENSIONS and 'source' not in p.relative_to(base).parts and 'parts' not in p.relative_to(base).parts]
    return [(p,p.relative_to(base).as_posix()) for p in paths if p.resolve().is_relative_to(base)]

ACTION_LABELS = dict(wait='待机',wave='挥手',nod='点头',walk='走路',jump='跳跃',cast='施法',umbrella='撑伞',victory='胜利',tilt='歪头',laugh='笑',shy='害羞',no_no='摇头',bow='鞠躬',dance='跳舞',sleepy='困倦',power_up='蓄力',attack='攻击',die='倒下',move='移动',reload='换弹',s='动作 S',victoryloop='胜利循环',idle='待机',drag_right='向右跑',drag_left='向左跑',boot_welcome='欢迎',long_press_jump='跳跃',tap_failed='失落',tap_waiting='等待',reserved_running='奔跑',tap_review='回顾')
def catalog():
    result = []
    for item in RESOURCES:
        if item.get('game'):
            result.append({**item,'bytes':0,'actions':[],'defaultAction':''})
            continue
        root = MOUNTS[item['id']]
        actions = []
        if item['kind'] == 'Live2D':
            paths = sorted(root.rglob('*.motion3.json'), key=lambda p: ('idle' not in p.name.lower(),str(p)))
            for p in paths:
                name = p.name.removesuffix('.motion3.json')
                label = {'yachiyo_greet':'问候','yachiyo_react_error':'反馈'}.get(name) or ('待机' if 'idle' in name else ('动作 ' + name.removeprefix('haru_g_m') if name.startswith('haru_g_m') else name))
                actions.append(dict(id=p.relative_to(root).as_posix(),label=('动作 ' + name.removeprefix('Hiyori_m')) if name.startswith('Hiyori_m') else label))
            if not actions: actions = [dict(id='natural',label='自然待机')]
            default = actions[0]['id']
        elif item['kind'] == 'Spine':
            source = LOCAL / 'generated/yurine-original.json' if item['model'].startswith('/') else root / item['model']
            actions = [dict(id=a,label=ACTION_LABELS.get(a,a)) for a in json.loads(source.read_text())['animations']]
            default = item['animation']
        else:
            actions = [dict(id=a['id'],label=ACTION_LABELS.get(a['id'],a['id'])) for a in json.loads((root/item['manifest']).read_text())['states'] if a['id'] in ACTION_LABELS]
            default = item['state']
        result.append({**item,'bytes':sum(p.stat().st_size for p,_ in bundle_files(item['bundle'])),'actions':actions,'defaultAction':default})
    order = ['yachiyo','ds','atri','atri-coin','rikka-jump','beagle','hiyori','yurine','yurine-original','rikka','haru']
    return sorted(result,key=lambda r: order.index(r['id']))

class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(WEB), **kwargs)

    def end_headers(self):
        self.send_header('X-Content-Type-Options','nosniff')
        self.send_header('Cache-Control','no-cache')
        super().end_headers()

    def resolve_request(self):
        path = unquote(urlsplit(self.path).path)
        parts = path.strip('/').split('/')
        if path in ('/','/index.html'):
            return WEB / 'index.html'
        if path.lstrip('/') in PUBLIC:
            return PUBLIC[path.lstrip('/')]
        if len(parts) == 2 and parts[0] == 'vendor' and parts[1] in {
            'pixi.min.js','cubism4.min.js','live2dcubismcore.min.js','spine21.js'}:
            return confined(LOCAL / 'vendor',parts[1])
        if path == '/generated/yurine-original.json':
            return confined(LOCAL / 'generated','yurine-original.json')
        if len(parts) >= 3 and parts[0] == 'assets' and parts[1] in MOUNTS:
            file = confined(MOUNTS[parts[1]],'/'.join(parts[2:]))
            return file if file and file.suffix.lower() in EXTENSIONS else None
        return None

    def send_head(self):
        path = urlsplit(self.path).path
        if path == '/api/resources':
            from io import BytesIO
            data = catalog()
            body = json.dumps(data,ensure_ascii=False).encode()
            self.send_response(200); self.send_header('Content-Type','application/json; charset=utf-8')
            self.send_header('Content-Length',str(len(body))); self.end_headers()
            return BytesIO(body)
        if path.startswith('/download/'):
            key = path.removeprefix('/download/').removesuffix('.zip')
            if key not in MOUNTS:
                self.send_error(404); return None
            files = bundle_files(key)
            fingerprint = hashlib.sha256(''.join(f'{name}:{p.stat().st_size}:{p.stat().st_mtime_ns}' for p,name in files).encode()).hexdigest()[:12]
            target = LOCAL / 'downloads' / f'{key}-{fingerprint}.zip'
            with ZIP_LOCK:
                if not target.exists():
                    target.parent.mkdir(parents=True,exist_ok=True)
                    temp = target.with_suffix('.tmp')
                    with zipfile.ZipFile(temp,'w',zipfile.ZIP_DEFLATED) as z:
                        for p,name in files: z.write(p,key+'/'+name)
                    temp.replace(target)
            self.send_response(200); self.send_header('Content-Type','application/zip')
            self.send_header('Content-Disposition',f'attachment; filename="{key}-preview-resources.zip"')
            self.send_header('Content-Length',str(target.stat().st_size)); self.end_headers()
            return target.open('rb')
        file = self.resolve_request()
        if file is None or not file.is_file():
            self.send_error(404); return None
        self.send_response(200); self.send_header('Content-Type',self.guess_type(str(file)))
        self.send_header('Content-Length',str(file.stat().st_size)); self.end_headers()
        return file.open('rb')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(); parser.add_argument('--port',type=int,default=8766)
    args = parser.parse_args()
    from prepare_assets import prepare
    prepare()
    for key,root in MOUNTS.items():
        if not root.is_dir(): raise SystemExit(f'Missing local resource: {key}: {root}')
    print(f'PetAnything resource showcase: http://127.0.0.1:{args.port}',flush=True)
    ThreadingHTTPServer(('127.0.0.1',args.port),Handler).serve_forever()
