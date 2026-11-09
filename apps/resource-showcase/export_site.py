"""Export an explicit static allowlist. Never archive the repository."""
import json, shutil, hashlib, zipfile
from pathlib import Path
from server import LOCAL, PUBLIC, MOUNTS, bundle_files, catalog
from prepare_assets import prepare

def export():
    prepare()
    target = LOCAL / 'site'
    if target.exists(): shutil.rmtree(target)
    target.mkdir(parents=True)
    for name, path in PUBLIC.items(): shutil.copy2(path,target/name)
    vendor=target/'vendor';vendor.mkdir()
    for path in (LOCAL/'vendor').iterdir():
        if path.is_file(): shutil.copy2(path,vendor/path.name)
    (target/'generated').mkdir()
    shutil.copy2(LOCAL/'generated/yurine-original.json',target/'generated/yurine-original.json')
    (target/'api').mkdir(); (target/'api/resources').write_text(json.dumps(catalog(),ensure_ascii=False))
    (target/'download').mkdir()
    for key in MOUNTS:
        files=bundle_files(key)
        with zipfile.ZipFile(target/'download'/f'{key}.zip','w',zipfile.ZIP_DEFLATED) as z:
            for path,name in files:
                out=target/'assets'/key/name;out.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,out)
                z.write(path,key+'/'+name)
    archive=LOCAL/'petanything-site.zip'
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        for p in sorted(target.rglob('*')):
            if p.is_file(): z.write(p,'petanything/'+p.relative_to(target).as_posix())
    print(archive)
    print('bytes:',archive.stat().st_size,'sha256:',hashlib.sha256(archive.read_bytes()).hexdigest())
if __name__=='__main__': export()
