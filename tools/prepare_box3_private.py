#!/usr/bin/env python3
"""Generate local-only BOX3 credentials. No device access and no secret output."""
import argparse, json, os, secrets, hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
folder=ROOT/'.local/config';folder.mkdir(parents=True,exist_ok=True);folder.chmod(0o700)
token_file=folder/'box3-ota-token.txt'
if not token_file.exists():
    fd=os.open(token_file,os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600)
    with os.fdopen(fd,'w') as f:f.write(secrets.token_hex(32)+'\n')
token=token_file.read_text().strip()
if len(token)!=64 or any(c not in '0123456789abcdef' for c in token):raise SystemExit('Invalid local OTA token format')
source='#pragma once\nstatic constexpr char kPetOtaToken[] = '+json.dumps(token)+';\n'
wifi_file=folder/'box3-wifi.json'
ssid=password=fingerprint=''
if wifi_file.exists():
    wifi=json.loads(wifi_file.read_text())
    if wifi.get('board')!='alientek-box3' or not wifi.get('preserve_existing_networks'):
        raise SystemExit('Private Wi-Fi board/preservation mismatch')
    ssid,password=wifi['ssid'],wifi['password']
    if not isinstance(ssid,str) or not isinstance(password,str) or not 1<=len(ssid.encode())<=32 or not 8<=len(password.encode())<=63 or '\0' in ssid+password:
        raise SystemExit('Invalid private Wi-Fi credentials')
    fingerprint=hashlib.sha256((ssid+'\0'+password).encode()).hexdigest()
for key,value in [('kBackupSsid',ssid),('kBackupPassword',password),('kBackupFingerprint',fingerprint)]:
    source+='static constexpr char '+key+'[] = '+json.dumps(value,ensure_ascii=True)+';\n'
a.output.parent.mkdir(parents=True,exist_ok=True)
fd=os.open(a.output,os.O_CREAT|os.O_TRUNC|os.O_WRONLY,0o600)
with os.fdopen(fd,'w') as f:f.write(source)
a.output.chmod(0o600)
