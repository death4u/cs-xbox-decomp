#!/usr/bin/env python3
"""xbe_sections.py ref/cs_image.bin: the XBE header and section table of the loaded image (file offset = VA - 0xFFF8)."""
import struct, sys, json
d = open(sys.argv[1], 'rb').read(); B = 0xFFF8
def u32(va): return struct.unpack_from('<I', d, va - B)[0]
def cstr(va):
    o = va - B; e = d.index(b'\0', o); return d[o:e].decode('latin1')
base = u32(0x10104); nsec = u32(0x1011C); sh = u32(0x10120)
entry = u32(0x10128); thunk = u32(0x10158)
out = {'base': base, 'entry_xored': entry, 'entry_retail': entry ^ 0xA8FC57AB, 'entry_debug': entry ^ 0x94859D4B,
       'kernel_thunk_retail': thunk ^ 0x5B6D40B6, 'sections': []}
for i in range(nsec):
    h = sh + 56 * i
    out['sections'].append({'name': cstr(u32(h + 20)), 'flags': u32(h), 'va': u32(h + 4), 'vsize': u32(h + 8), 'raw': u32(h + 12), 'rawsize': u32(h + 16)})
print(json.dumps(out, indent=1))
