"""Derive browser JSON from the existing validated Spine 2.1 converter.

Original skeleton and textures are read-only. Generated files stay under .local.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import sys

ROOT = Path(__file__).resolve().parents[2]

def prepare():
    tools = ROOT / 'projects/esp32/spine/tools'
    sys.path.insert(0, str(tools))
    spec = importlib.util.spec_from_file_location('showcase_spine_converter', tools / 'spine21_to_json.py')
    module = importlib.util.module_from_spec(spec); spec.loader.exec_module(module)
    source = ROOT / 'assets/spine/gfl-yurine/yurine.skel'
    generated = ROOT / '.local/resource-showcase/generated'
    generated.mkdir(parents=True, exist_ok=True)
    target = generated / 'yurine-original.json'
    data = module.convert(source)
    target.write_text(json.dumps(data,ensure_ascii=False,separators=(',',':')))
    (generated / 'provenance.json').write_text(json.dumps({
        'source': str(source.relative_to(ROOT)),
        'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
        'converter': str((tools / 'spine21_to_json.py').relative_to(ROOT)),
        'output': target.name,
        'output_sha256': hashlib.sha256(target.read_bytes()).hexdigest(),
        'animations': list(data['animations']),
    },ensure_ascii=False,indent=2) + '\n')
    print('Prepared original Yurine:', len(data['bones']), 'bones;', len(data['animations']), 'animations')

if __name__ == '__main__': prepare()
