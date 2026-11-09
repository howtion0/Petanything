#!/usr/bin/env python3
"""Restore this project's local dependencies from an existing SDK checkout."""
from pathlib import Path
import argparse
import shutil

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source', required=True, type=Path, help='Existing OpenSpineSDK directory')
parser.add_argument('--assets-only', action='store_true')
args = parser.parse_args()
repo = Path(__file__).resolve().parents[4]
source = args.source.resolve()
items = [('assets/yurine', '.local/assets/esp32-spine/yurine'),
         ('assets/rikka', '.local/assets/esp32-spine/rikka'),
         ('assets/rikka_yurine', '.local/assets/esp32-spine/rikka_yurine')]
if not args.assets_only:
    items.insert(0, ('third_party/spine21', '.local/dependencies/esp32-spine/spine21'))
for relative, destination in items:
    src = source / relative
    dst = repo / destination
    if not src.is_dir():
        raise SystemExit(f'Missing source directory: {src}')
    if dst.exists():
        print(f'Keeping existing {destination}')
        continue
    shutil.copytree(src, dst, ignore=shutil.ignore_patterns('.DS_Store', '__pycache__', '*.pyc', 'build*', '.git'))
    print(f'Restored {destination}')
