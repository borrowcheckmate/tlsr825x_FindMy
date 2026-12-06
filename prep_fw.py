#!/usr/bin/env python3
"""Create a rolling-key FindMy tag from out/FindMy.bin.  Usage: ./prep_fw.py <name>

Writes FindMy_<name>.bin, the firmware with this tag's daily keys, and FindMy_<name>.json, the
accessory to import in hass-FindMy as "rolling_derived". The .json holds the tag's secret keys.
Needs the findmy library (pip install findmy), the same one hass-FindMy uses.
"""
import datetime as dt
import os
import struct
import sys
import zlib

from findmy import FindMyAccessory, KeyPair

MAGIC = b'FindMyKeyTable\x00\x01'  # must match key_table in app.c

if len(sys.argv) != 2:
    sys.exit(__doc__)
name = sys.argv[1]

fw = bytearray(open('out/FindMy.bin', 'rb').read())
if fw.count(MAGIC) != 1:
    sys.exit('out/FindMy.bin: key table not found exactly once (stale build?)')
i = fw.index(MAGIC) + len(MAGIC)
(days,) = struct.unpack_from('<H', fw, i)
id_at, keys_at = i + 2, i + 10
if any(fw[id_at:keys_at + 28 * days]):
    sys.exit('out/FindMy.bin: key table is not empty (already patched?)')

# The same accessory model as an AirTag: hass-FindMy derives every key from these secrets.
acc = FindMyAccessory(master_key=KeyPair.new().private_key_bytes, skn=os.urandom(32), sks=os.urandom(32),
                      paired_at=dt.datetime.now(dt.timezone.utc), name=name)

# Day d since pairing broadcasts secondary key d+1, which findmy searches for throughout day d.
# findmy has no public accessor for a single secondary key, hence _secondary_gen.
keys = [acc._secondary_gen[d + 1].adv_key_bytes for d in range(days)]
for d in (0, 1, days // 2, days - 1):
    assert any(k.adv_key_bytes == keys[d] for k in acc.keys_at(96 * d + 50)), f'day {d} key not searched'

fw[id_at:keys_at] = os.urandom(8)  # pairing id: tells the tag it was reflashed, so it restarts at day 0
fw[keys_at:keys_at + 28 * days] = b''.join(keys)
fw[-4:] = struct.pack('>I', zlib.crc32(fw[:-4]))  # keep the trailing CRC valid after patching

open(f'FindMy_{name}.bin', 'wb').write(fw)
acc.to_json(f'FindMy_{name}.json')
print(f'wrote FindMy_{name}.bin ({days} daily keys, about {days // 365} years) and FindMy_{name}.json')
