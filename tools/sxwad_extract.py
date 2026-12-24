#!/usr/bin/env python3
"""sxwad_extract.py (p4): list / extract .SXWad archive entries on the host, following src/xfile/sxwad_w9.h.
  python3 tools/sxwad_extract.py list ARCHIVE | get ARCHIVE NAME OUT.  Never commit extracted disc data."""
import struct, sys, zlib, os
def read_dir(path):
    f = open(path, 'rb'); h = f.read(16)
    ver, count, tend, flags = struct.unpack('<4I', h)
    data = f.read(tend - 16 if tend > 16 else 0x100000)
    ents = []; o = 0
    for _ in range(count):
        size, csize, off, nl = struct.unpack_from('<4I', data, o); o += 16
        name = data[o:o + nl].split(b'\0')[0].decode('latin1'); o += (nl + 4) & ~3
        ents.append((name, size, csize, off))
    return (ver, count, tend, flags), ents
def extract(path, name):
    hdr, ents = read_dir(path)
    for n, size, csize, off in ents:
        if n == name:
            f = open(path, 'rb'); f.seek(off); raw = f.read(csize)
            if hdr[3] & 1: return raw[:size]
            return zlib.decompress(raw)[:size] if raw[:1] == b'\x78' else zlib.decompressobj(-15).decompress(raw)[:size]
    raise KeyError(name)
if __name__ == '__main__':
    if sys.argv[1] == 'list':
        hdr, ents = read_dir(sys.argv[2]); print(hdr, len(ents))
        for e in ents: print(e)
    else:
        d = extract(sys.argv[2], sys.argv[3]); open(sys.argv[4], 'wb').write(d); print(len(d))
