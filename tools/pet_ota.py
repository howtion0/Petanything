#!/usr/bin/env python3
"""Authenticated BOX3 resource upload; firmware OTA remains a separate workflow."""
from pathlib import Path
import argparse
import http.client
import ipaddress
import json
import time
from pet_asset_pack import decode, ROOT


def request(host, token, method, route, body=None):
    ip=ipaddress.ip_address(host)
    if not ip.is_private or ip.is_unspecified or ip.is_multicast:
        raise ValueError('Use the board LAN IP address')
    connection=http.client.HTTPConnection(host,8080,timeout=300)
    try:
        connection.request(method,route,body=body,headers={'X-Pet-Token':token,'Content-Type':'application/octet-stream'})
        response=connection.getresponse();raw=response.read(16384)
        payload=json.loads(raw)
        if response.status!=200:raise RuntimeError(f'Board HTTP {response.status}: {payload}')
        return payload
    finally:connection.close()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host',required=True,help='board LAN IP')
    parser.add_argument('--token-file',type=Path,default=ROOT/'.local/config/box3-ota-token.txt')
    parser.add_argument('--record',type=Path,help='optional JSON evidence output')
    sub=parser.add_subparsers(dest='command',required=True);sub.add_parser('status')
    upload=sub.add_parser('upload');upload.add_argument('package',type=Path)
    args=parser.parse_args();token=args.token_file.read_text().strip()
    if len(token)!=64:raise SystemExit('Invalid token file')
    evidence={'time':time.strftime('%Y-%m-%dT%H:%M:%S%z'),'command':args.command}
    if args.command=='upload':
        body=args.package.read_bytes();info=decode(body)
        bg=info['kind']=='background';route='/pet/background' if bg else '/pet/model'
        evidence['before']=request(args.host,token,'GET','/pet/status')
        started=time.monotonic()
        evidence['result']=request(args.host,token,'POST',route,body)
        evidence['upload_seconds']=round(time.monotonic()-started,3)
        evidence['after']=request(args.host,token,'GET','/pet/status')
        firmware=evidence['before'].get('firmware_elf_sha256')
        if not firmware or len(firmware)!=64 or firmware!=evidence['after'].get('firmware_elf_sha256'):
            raise RuntimeError('Firmware identity missing or changed during resource OTA')
        key='background_sha256' if bg else 'pet_sha256'
        if not evidence['result'].get('applied') or evidence['after'].get(key)!=info['sha256']:
            raise RuntimeError('Device did not confirm requested resource digest')
        evidence['package']={'kind':info['kind'],'sha256':info['sha256'],'bytes':len(body)}
    else:evidence['status']=request(args.host,token,'GET','/pet/status')
    if args.record:
        args.record.parent.mkdir(parents=True,exist_ok=True)
        args.record.write_text(json.dumps(evidence,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(evidence,ensure_ascii=False,indent=2))

if __name__=='__main__':main()
