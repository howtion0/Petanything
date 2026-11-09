#!/usr/bin/env python3
"""Run the existing host checker for all three locally restored characters."""
import argparse
import json
import os
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--build-dir', type=Path, default=root / 'build-host')
args = parser.parse_args()
exe = args.build_dir.resolve() / 'openspine_check'
if not exe.is_file():
    raise SystemExit('Build OPENSPINE_DESKTOP=ON first; see INTEGRATION.md.')
(root / 'logs').mkdir(exist_ok=True)
results = []
for name, width, height in [('rikka_yurine', 1024, 512), ('rikka', 512, 512), ('yurine', 1024, 128)]:
    run = subprocess.run([str(exe), name, str(width), str(height)], cwd=root,
                         text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (root / 'logs' / ('integration-' + name + '.log')).write_text(run.stdout)
    if run.returncode:
        raise SystemExit(run.stdout)
    actions = [line for line in run.stdout.splitlines() if line.endswith(' verified')]
    if not actions:
        raise SystemExit('No actions checked for ' + name)
    results.append({'character': name, 'actions': len(actions), 'status': 'passed'})
    print(name + ': ' + str(len(actions)) + ' actions passed')
(root / 'logs/integration-validation.json').write_text(json.dumps(results, indent=2) + '\n')
