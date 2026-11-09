#!/usr/bin/env python3
"""Run raster regression and real headless renders using local reference assets."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
repo = root.parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--build-dir', type=Path, default=root / 'build-headless')
args = parser.parse_args()
build = args.build_dir.resolve()
subprocess.run(['ctest', '--test-dir', str(build), '--output-on-failure'], check=True)
vendor = Path(os.environ.get('SL_VENDOR_DIR', repo / '.local/dependencies/desktop-spine-lvgl'))
assets = Path(os.environ.get('SL_ASSETS_DIR', repo / '.local/assets/desktop-spine-lvgl'))
output = root / 'output/integration'
output.mkdir(parents=True, exist_ok=True)
spineboy = vendor / 'spine-runtimes-4.2/examples/spineboy/export'
cases = [('spineboy', 'spine_lvgl_demo', spineboy / 'spineboy.atlas', spineboy / 'spineboy-pro.json', 'walk', '.55', '240', '430'),
         ('yurine', 'spine21_lvgl_demo', assets / 'gfl-yurine/yurine.atlas', assets / 'gfl-yurine/yurine.skel', 'wait', '1.7', '185', '390')]
results = []
for name, executable, atlas, skeleton, animation, scale, x, y in cases:
    run = subprocess.run([str(build / executable), str(atlas), str(skeleton), animation, str(output / name), scale, x, y],
                         cwd=root, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (output / (name + '.log')).write_text(run.stdout)
    if run.returncode:
        raise SystemExit(run.stdout)
    frames = sorted(output.glob(name + '*.ppm'))
    if len(frames) != 4:
        raise SystemExit('Expected four sampled frames for ' + name)
    hashes = set()
    for frame in frames:
        data = frame.read_bytes()
        pixels = data.split(b'\n', 3)[3]
        if len({pixels[i:i+3] for i in range(0, len(pixels), 3)}) <= 50:
            raise SystemExit('Empty or nearly uniform frame: ' + frame.name)
        hashes.add(hashlib.sha256(data).hexdigest())
    if len(hashes) < 2:
        raise SystemExit('Animation frames did not change: ' + name)
    results.append({'model': name, 'sampled_frames': len(frames), 'distinct_frames': len(hashes), 'status': 'passed'})
    print(name + ': four nonempty frames, animation changes verified')
(output / 'validation.json').write_text(json.dumps(results, indent=2) + '\n')
