#!/usr/bin/env python3
"""Whitelist source archive; assets opt-in; no build/cache/log data."""
from pathlib import Path
import argparse, hashlib, json, zipfile
root=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser(description='Package public integration source only; local assets and licensed runtime are excluded.');args=ap.parse_args()
version=(root/'SDK_VERSION').read_text().strip()
folders=['include','common','ports','boards','main','examples','cmake','docs','scripts','tools']
files=['CMakeLists.txt','SDK_VERSION','README.md','MANIFEST.md','PROJECT_STATUS.md','CHANGELOG.md','VALIDATION.md','THIRD_PARTY_NOTICES.md','INTEGRATION.md','idf.sh','sdkconfig.defaults','partitions.csv','dependencies.lock']
paths=[root/n for n in files if (root/n).is_file()]
for folder in folders:
 paths.extend(p for p in (root/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc' and p.name != '.DS_Store')
paths=sorted(set(paths));manifest={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
out=root/'dist';out.mkdir(exist_ok=True);tag='-integration-source';archive=out/f'openspinesdk-{version}{tag}.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for p in paths:
  rel=str(p.relative_to(root));info=zipfile.ZipInfo(f'openspinesdk-{version}/'+rel,(2026,9,5,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=(0o100755 if p.suffix=='.sh' else 0o100644)<<16;z.writestr(info,p.read_bytes())
 z.writestr(f'openspinesdk-{version}/SOURCE_SHA256.json',json.dumps(manifest,indent=2))
archive.with_suffix('.sha256').write_text(hashlib.sha256(archive.read_bytes()).hexdigest()+'  '+archive.name+'\n')
print(archive)
