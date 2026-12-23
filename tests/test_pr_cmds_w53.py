"""w53: PF_GetAimVector"""
import struct, zlib
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
CASES = []
EDS = SCRATCH + 0x10000; OUT = SCRATCH + 0x100
def _aim(r, u):
    s = Stubs(u); n = r.randrange(0, 8); wr(u, 0x62B418, 'i', n); wr(u, 0x62B420, 'I', EDS)
    mode = r.choice([0, 1, 2])
    def mv(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; e = bytes(uc.mem_read(rg['edx'], 12))
        k = zlib.crc32(e) % (n + 2) if mode else 0
        uc.mem_write(p, bytes(0x30) + struct.pack('<II', EDS + 0x318 * k if k < n else 0, 0)); return p
    s.add(0x0B8EF0, ['edx*12', 's1*12'], fn=mv)
    u.mem_write(EDS, bytes(0x318 * 8))
    for i in range(n):
        e = EDS + 0x318 * i
        wr(u, e + 0x88, 'fff', *[r.uniform(-500, 500) for _ in range(3)])
        wr(u, e + 0x15C, 'ffffff', *[r.uniform(-30, 0) for _ in range(3)], *[r.uniform(0, 30) for _ in range(3)])
        wr(u, e + 0x1F4, 'fff', 0.0, 0.0, r.choice([0.0, 17.0]))
        wr(u, e + 0x1EC, 'f', r.choice([2.0, 2.0, 1.0, 0.0])); wr(u, e + 0x224, 'i', r.choice([0, 0, 0x2000]))
        wr(u, e + 0x22C, 'i', r.choice([0, 1, 2]))
    f = [r.uniform(-1, 1) for _ in range(3)]; l = sum(x * x for x in f) ** 0.5 or 1; wr(u, 0x63B028, 'fff', *[x / l for x in f])
    wr(u, 0x379738, 'f', r.choice([0.0, 0.5, 0.9, 0.99, -1.0]))
    u.mem_write(OUT, b'\x55' * 12)
    ent = r.choice([0] + [EDS + 0x318 * i for i in range(n)]) if n else r.choice([0, EDS])
    if ent == EDS and not n: wr(u, EDS + 0x224, 'i', r.choice([0, 0x2000]))
    return [ent, f2i(1.0), OUT]
CASES.append(dict(orig=0x0795F0, new='PF_GetAimVector', args=_aim, out=[(OUT, 12, 'bytes'), logout(16)], n=1000))
from w3lib import fake
TXT = SCRATCH + 0x8000; KV = SCRATCH + 0x7000; STRB = SCRATCH + 0x9000
def ent_text(r, n=1):
    out = b''
    for i in range(n):
        keys = [b'"classname" "' + r.choice([b'info_player_start', b'light', b'func_wall']) + b'"']
        for _ in range(r.randrange(0, 6)):
            k = r.choice([b'origin', b'angle', b'angle', b'target', b'spawnflags', b'model ', b'light'])
            v = r.choice([b'1 2 3', b'90', b'-1', b'-2', b'0', b'-0.5', b'func_wall', b'2048'])
            keys.append(b'"' + k + b'" "' + v + b'"')
        r.shuffle(keys)
        if r.random() < 0.1: keys = keys[1:]
        out += b'{\n' + b'\n'.join(keys) + b'\n}\n'
    return out + b'\0'
def kvstubs(r, u, s):
    # pfnKeyValue: logs the strings; "classname" sets v.classname to an offset in STRB, and fHandled
    def kv(uc, rg, esp):
        e, p = struct.unpack('<II', uc.mem_read(esp + 4, 8)); cn, kn, vl, _ = struct.unpack('<IIIi', uc.mem_read(p, 16))
        from w3lib import cstr
        rec = cstr(uc, kn) + b'=' + cstr(uc, vl) + b';'
        n = struct.unpack('<I', uc.mem_read(KV, 4))[0]
        if n + len(rec) < 0xF00: uc.mem_write(KV + 4 + n, rec); uc.mem_write(KV, struct.pack('<I', n + len(rec)))
        if cstr(uc, kn) == b'classname':
            v = cstr(uc, vl); uc.mem_write(STRB + 0x100, v + b'\0'); uc.mem_write(e + 0x80, struct.pack('<I', 0x100 if v != b'light' else 0))
            uc.mem_write(p + 12, struct.pack('<i', 0 if v == b'func_wall' and mode[0] else 1))
    mode = [r.random() < 0.2]
    u.mem_write(KV, bytes(0x1000)); wr(u, 0x5EF1B8, 'I', fake(1)); s.add(fake(1), [], fn=kv)
    wr(u, 0x5EF1A4, 'I', fake(2)); s.add(fake(2), ['s0'], eax=r.choice([0, 0, -1]))
    wr(u, 0x3791EC, 'I', STRB); u.mem_write(STRB, bytes(0x200))
    s.add(0x0AC090, ['s0$']); s.add(0x05BD30, ['s0$']); s.add(0x040790, ['s0$']); s.add(0x22C609, ['s0'])
    ci = r.choice([0, fake(3)]); s.add(0x0AC5E0, ['esi$'], eax=ci); s.add(fake(3), ['s0'])
    wr(u, 0x551FD0, 'i', r.choice([0, 1, 2])); s.add(0x0C2690, ['s0$'], eax=r.choice([0, 0, fake(5)])); s.add(fake(5), ['s0'])
    snprintf_stub(s, u)
from w26util import snprintf_stub
EDS2 = SCRATCH + 0x20000
def _suck(r, u):
    s = Stubs(u); kvstubs(r, u, s); u.mem_write(TXT, ent_text(r)[2:]); u.mem_write(EDS2, bytes(0x318))
    return [TXT, EDS2]
KVOUT = [(KV, 0x1000, 'bytes'), (EDS2, 0x318 * 4, 'bytes'), (0x747DC0, 64, 'bytes'), logout(16)]
CASES.append(dict(orig=0x07BA90, new='SuckOutClassname', args=_suck, out=KVOUT, n=300))
def _parse(r, u):
    s = Stubs(u); kvstubs(r, u, s); u.mem_write(TXT, ent_text(r)[1:])
    wr(u, 0x62B420, 'I', r.choice([EDS2, SCRATCH + 0x30000])); u.mem_write(EDS2, bytes(r.getrandbits(8) for _ in range(0x80)) + bytes(0x298))
    return [TXT, EDS2]
CASES.append(dict(orig=0x07B620, new='ED_ParseEdict', args=_parse, orig_regs={'ebx': 1}, ret='eax', out=KVOUT, n=400))
def _load(r, u):
    s = Stubs(u); kvstubs(r, u, s); u.mem_write(TXT, ent_text(r, r.randrange(0, 4)))
    wr(u, 0x62B420, 'I', EDS2); u.mem_write(EDS2, bytes(0x318 * 4)); wr(u, EDS2 + 0x7C, 'I', r.choice([0, SCRATCH + 0x50]))
    wr(u, 0x5EF4C0, 'I', r.choice([0, fake(4)])); s.add(fake(4), ['s0'])
    k = [1]
    def alloc(uc, rg, esp):
        a = EDS2 + 0x318 * k[0]; k[0] += 1; return a
    s.add(0x07B3B0, [], fn=alloc); s.add(0x07B4D0, ['esi'])
    wr(u, 0x377E08, 'f', r.choice([0.0, 1.0])); wr(u, 0x5EF7D0, 'd', r.uniform(0, 100))
    for i in range(4): wr(u, EDS2 + 0x318 * i + 0x220, 'i', 0)
    return [TXT]
CASES.append(dict(orig=0x07B930, new='ED_LoadFromFile', args=_load, orig_regs={'eax': 0}, out=KVOUT + [(0x63B000, 4, 'bytes')], n=300))
