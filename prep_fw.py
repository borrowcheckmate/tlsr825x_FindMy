#!/usr/bin/env python3
"""Patch a FindMy advertisement key into out/FindMy.bin. Usage: ./prep_fw.py <file.keys>"""
import sys, os, zlib, struct
from base64 import b64decode

PLACEHOLDER = bytes([0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xef,
                     0xfe,0xdd,0xcc,0xbb,0xaa,0x99,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11])

keyfile = sys.argv[1]
adv = None
for line in open(keyfile):
    k, _, v = line.strip().partition(': ')
    if k == 'Advertisement key':
        adv = b64decode(v)
if adv is None or len(adv) != 28:
    sys.exit(f'{keyfile}: no 28-byte "Advertisement key" found')

fw = bytearray(open('out/FindMy.bin', 'rb').read())
if fw.count(PLACEHOLDER) != 1:
    sys.exit('out/FindMy.bin: key placeholder not found exactly once (already patched, or stale build?)')
i = fw.find(PLACEHOLDER)
fw[i:i + 28] = adv
fw[-4:] = struct.pack('>I', zlib.crc32(fw[:-4]))  # keep the trailing CRC valid after patching

out = 'FindMy_' + os.path.splitext(os.path.basename(keyfile))[0] + '.bin'
open(out, 'wb').write(fw)
print('wrote', out)
