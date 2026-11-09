"""Restore local-only browser runtime files, preserving upstream notices."""
from pathlib import Path
from urllib.request import urlopen
import hashlib
import json

ROOT = Path(__file__).resolve().parents[2]
DEST = ROOT / '.local/resource-showcase/vendor'
SOURCES = {
    'pixi.min.js': 'https://cdn.jsdelivr.net/npm/pixi.js@6.5.10/dist/browser/pixi.min.js',
    'LICENSE-pixi': 'https://cdn.jsdelivr.net/npm/pixi.js@6.5.10/LICENSE',
    'cubism4.min.js': 'https://cdn.jsdelivr.net/npm/pixi-live2d-display@0.4.0/dist/cubism4.min.js',
    'LICENSE-pixi-live2d-display': 'https://cdn.jsdelivr.net/npm/pixi-live2d-display@0.4.0/LICENSE',
    'live2dcubismcore.min.js': 'https://cubism.live2d.com/sdk-web/cubismcore/live2dcubismcore.min.js',
    'spine21.js': 'https://raw.githubusercontent.com/EsotericSoftware/spine-runtimes/194104f7425d809112da15ced506f8f863dc10b4/spine-js/spine.js',
}

if __name__ == '__main__':
    DEST.mkdir(parents=True, exist_ok=True)
    manifest = []
    for name, url in SOURCES.items():
        path = DEST / name
        if not path.exists():
            data = urlopen(url, timeout=45).read()
            path.write_bytes(data)
        manifest.append({'file': name, 'source': url, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
    (DEST / 'sources.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print('Browser dependencies ready:', DEST)
