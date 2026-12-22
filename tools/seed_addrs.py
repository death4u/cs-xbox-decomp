#!/usr/bin/env python3
"""seed_addrs.py: candidate function starts for Ghidra - the entry, every E8 rel32 call target inside a code section,
and every dword in .rdata/.data that points at a code-section address preceded by a return/int3/nop padding."""
import struct, json, sys
d = open('ref/cs_image.bin', 'rb').read(); B = 0xFFF8
secs = json.load(open('docs/xbe_sections.json'))['sections']
code = [(s['va'], s['va'] + s['vsize']) for s in secs if s['name'] in ('.text','D3DX','DSOUND','XNET','XONLINE','XMV','WMADEC','XGRPH','XACTENG','D3D','XPP')]
def incode(a): return any(lo <= a < hi for lo, hi in code)
seeds = {0x202C3C}
for lo, hi in code:
    for o in range(lo - B, min(hi - B, len(d)) - 5):
        if d[o] == 0xE8:
            t = (o + B + 5 + struct.unpack_from('<i', d, o + 1)[0]) & 0xFFFFFFFF
            if incode(t): seeds.add(t)
calls = len(seeds)
for s in secs:
    if s['name'] in ('.rdata', '.data'):
        for o in range(s['va'] - B, min(s['va'] + s['vsize'] - B, len(d)) - 4, 4):
            t = struct.unpack_from('<I', d, o)[0]
            if incode(t) and d[t - B - 1] in (0xC3, 0xCC, 0x90, 0xC2) and d[t - B] not in (0x00, 0xCC): seeds.add(t)
open('ghidra/seeds.txt', 'w').write(''.join('%X\n' % a for a in sorted(seeds)))
print('call targets %d, total seeds %d' % (calls, len(seeds)))
