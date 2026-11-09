#!/usr/bin/env python3
"""Explicit live-device negative OTA tests (writes INACTIVE flash slots).

Not part of petctl test. Requires the operator's authorization to test this board.
The active model/background must remain unchanged. Logs contain no credentials.
"""
import argparse
import http.client
import ipaddress
import json
from pathlib import Path
import socket
import time
from pet_asset_pack import ROOT,encode
from pet_ota import request


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host',required=True)
    parser.add_argument('--record',required=True,type=Path)
    parser.add_argument('--token-file',type=Path,default=ROOT/'.local/config/box3-ota-token.txt')
    args=parser.parse_args();address=ipaddress.ip_address(args.host)
    if not address.is_private or address.is_unspecified or address.is_multicast:raise ValueError('LAN address required')
    token=args.token_file.read_text().strip()
    baseline=request(args.host,token,'GET','/pet/status')
    evidence={'started':time.strftime('%Y-%m-%dT%H:%M:%S%z'),'before':baseline,'cases':[]}
    protected=['firmware_elf_sha256','kind','profile','pet_slot','bg_slot','pet_sha256','background_sha256','switches','background_updates']
    def raw(method,route,body=None,declared=None,auth=True,truncate=False):
        connection=http.client.HTTPConnection(args.host,8080,timeout=45)
        headers={'Content-Type':'application/octet-stream'}
        if auth:headers['X-Pet-Token']=token
        if declared is not None:headers['Content-Length']=str(declared)
        try:
            connection.request(method,route,body,headers)
            if truncate:connection.sock.shutdown(socket.SHUT_WR)
            try:
                response=connection.getresponse();status=response.status;response.read();return status
            except http.client.RemoteDisconnected:
                if truncate:return 'closed'
                raise
        finally:connection.close()
    bg=encode('background',224,184,[bytes(224*184*2),b'',b'',b''])
    corrupt=bytearray(bg);corrupt[-1]^=1
    invalid=encode('live2d',1,1,[bytes(64),bytes(2),bytes(1),b''],profile=2)
    cases=[
        ('missing-token',lambda:raw('GET','/pet/status',auth=False),401),
        ('wrong-endpoint',lambda:raw('POST','/pet/model',bg),400),
        # IDF dispatches a body-bearing request only after its first body byte.
        # Sending only headers tests the HTTP parser timeout, not our size guard.
        ('oversized-model',lambda:raw('POST','/pet/model',b'\x00',declared=0x300001),413),
        ('bad-checksum',lambda:raw('POST','/pet/background',bytes(corrupt)),422),
        ('truncated-background',lambda:raw('POST','/pet/background',bg[:112],declared=len(bg),truncate=True),'closed'),
        ('invalid-model-load',lambda:raw('POST','/pet/model',invalid),422),
    ]
    try:
        for name,run,expected in cases:
            actual=run()
            case={'name':name,'http':actual,'expected_http':expected,'active_state_unchanged':False}
            evidence['cases'].append(case)
            if actual!=expected:raise AssertionError(f'{name}: expected {expected}, got {actual}')
            after=request(args.host,token,'GET','/pet/status')
            for key in protected:
                if after.get(key)!=baseline.get(key):raise AssertionError(f'{name}: active state changed ({key})')
            case.update(active_state_unchanged=True,after=after)
            print(name+': rejected; active resource/firmware/counters unchanged',flush=True)
    finally:
        args.record.parent.mkdir(parents=True,exist_ok=True)
        args.record.write_text(json.dumps(evidence,ensure_ascii=False,indent=2)+'\n')

if __name__=='__main__':main()
