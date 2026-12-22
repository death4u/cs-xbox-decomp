from difftest import SCRATCH
import struct
from w4util import patch_heap
TXT, OUT, SZ = SCRATCH + 0x100, SCRATCH + 0x2000, SCRATCH + 0x80
SCAN = [(0x551830, 8, 'bytes'), (0x371228, 4, 'bytes')]
WS = ' \t\n\r'
NV = 'abcXYZ019.-_/\\'
SYM = '"#$%,=@{}'
def rstr(r, alpha, a, b): return ''.join(r.choice(alpha) for _ in range(r.randrange(a, b)))
def setscan(u, s):
    u.mem_write(TXT, s.encode() + b'\0'); u.mem_write(0x551830, struct.pack('<I', TXT))
NAMES = ['pause', 'PAUSE', 'text', 'Sound', 'gosub', 'speaker', 'listener', 'textchannel', 'fxtime', 'noop', 'x', 'pausex', 'firetargets', 'killtargets', 'sentence', 'repeat', 'setdefaults', 'effect', 'position', 'color', 'color2', 'fadein', 'fadeout', 'holdtime']
def _enum(r, u):
    u.mem_write(OUT, r.choice(NAMES).encode() + b'\0'); return [OUT]
def _skip(r, u):
    setscan(u, rstr(r, WS, 0, 8) + rstr(r, NV + SYM + WS, 0, 10)); u.mem_write(0x371228, struct.pack('<i', r.randrange(100))); return []
def _sym(r, u): return [r.randrange(256)]
def _nv(r, u):
    setscan(u, rstr(r, WS, 0, 5) + r.choice(NV) + rstr(r, NV + SYM + WS, 0, 20)); return [OUT]
def _tok(r, u):
    setscan(u, rstr(r, WS, 0, 5) + r.choice(NV + SYM) + rstr(r, NV + SYM + WS, 0, 20)); return [OUT]
def _line(r, u):
    s = rstr(r, WS, 0, 5) + r.choice(NV) + rstr(r, NV + SYM + ' \t', 0, 30); n = len(s) + r.randrange(1, 10)
    setscan(u, s + '\n' + rstr(r, NV, 0, 5)); return [OUT, n]
def _strip(r, u):
    s = rstr(r, ['a', 'b', ' ', '/', '*', '\n', '\r', '//', '/*', '*/', 'x', '\0'], 0, 60)
    u.mem_write(TXT, s.encode() + b'\0' * 4); u.mem_write(SZ, struct.pack('<i', r.randrange(0, len(s) + 3)))
    return [TXT, SZ]
def _int(r, u):
    setscan(u, rstr(r, WS, 0, 5) + r.choice(['-', '']) + rstr(r, '0123456789', 1, 8) + rstr(r, NV + WS, 0, 5)); return []
def _quoted(r, u):
    setscan(u, rstr(r, WS, 0, 5) + '"' + rstr(r, NV + ' \n#', 0, 20) + r.choice(['"', '"x', '']) + rstr(r, NV, 0, 4)); return [OUT]
CASES = [
    dict(orig=0x019A80, new='Sequence_GetCommandEnumForName', args=_enum, orig_regs={'eax': 0}, ret='eax', n=100),
    dict(orig=0x019E90, new='Sequence_SkipWhitespace', args=_skip, out=SCAN + [(0x551834, 4, 'bytes')], ret='eax', n=200),
    dict(orig=0x019EF0, new='Sequence_IsSymbol', args=_sym, orig_regs={'eax': 0}, ret='eax', n=300),
    dict(orig=0x019F80, new='Sequence_GetNameValueString', args=_nv, orig_regs={'eax': 0}, out=SCAN + [(OUT, 40, 'bytes')], n=200),
    dict(orig=0x01A060, new='Sequence_GetToken', args=_tok, orig_regs={'esi': 0}, out=SCAN + [(OUT, 40, 'bytes')], n=200),
    dict(orig=0x01A0F0, new='Sequence_GetLine', args=_line, orig_regs={'eax': 1}, out=SCAN + [(OUT, 64, 'bytes')], n=200),
    dict(orig=0x01A180, new='Sequence_StripComments', args=_strip, orig_regs={'eax': 0, 'ecx': 1}, out=[(TXT, 72, 'bytes')], n=500),
    dict(orig=0x01A200, new='Sequence_ReadInt', args=_int, out=SCAN, ret='eax', n=200),
    dict(orig=0x01A280, new='Sequence_ReadQuotedString', args=_quoted, orig_regs={'eax': 0}, out=SCAN + [(OUT, 40, 'bytes')], n=200),
    dict(orig=0x01A300, new='Sequence_IsCommandAModifier', args=lambda r, u: [r.randrange(0, 23)], orig_regs={'edx': 0}, ret='eax', n=100),
]
CL1, CL2 = SCRATCH + 0x3000, SCRATCH + 0x3100
def rand_cmd(r, u, a, allow_strings=True):
    u.mem_write(a, bytes(r.randrange(256) for _ in range(0x30)))
    u.mem_write(a + 0x48, bytes(r.randrange(256) for _ in range(0x14)))
    for off in (0x30, 0x34):
        if allow_strings and r.random() < 0.6:
            s = SCRATCH + 0x3400 + (a & 0xFFF) + off * 4
            u.mem_write(s, rstr(r, NV, 0, 12).encode() + b'\0'); u.mem_write(a + off, struct.pack('<I', s))
        else: u.mem_write(a + off, b'\0' * 4)
    u.mem_write(a + 0x54, struct.pack('<I', r.randrange(0x1000)))
def _defaults(r, u, nullsrc=True):
    patch_heap(u)
    rand_cmd(r, u, CL1, False); rand_cmd(r, u, CL2)
    return [CL1, 0 if nullsrc and r.random() < 0.3 else CL2]
def strings_out(u, addrs):
    pass
# outputs: the destination with its speaker/listener pointers (same heap state in both runs -> same addresses), and
# the strings they point to are compared through the heap block area via the pointers being equal
DEST = [(CL1, 0x5C, 'bytes'), (SCRATCH + 0xC000, 0x200, 'bytes')]
CASES += [
    dict(orig=0x019B20, new='Sequence_ResetDefaults', args=_defaults, orig_regs={'esi': 0, 'edi': 1}, out=DEST, n=200),
    dict(orig=0x019C40, new='Sequence_WriteDefaults', args=lambda r, u: _defaults(r, u, False)[::-1], orig_regs={'esi': 0, 'edi': 1}, out=DEST, n=200),
    dict(orig=0x019D50, new='Sequence_BakeDefaults', args=lambda r, u: _defaults(r, u, False), orig_regs={'ebx': 0}, out=DEST, n=200),
]
def num(r, f): return '%.3f' % r.uniform(-5, 5) if f else str(r.randrange(-300, 300))
ARGS = {0: 'f', 1: 'q', 2: 'q', 3: 'q', 4: 's', 5: 's', 6: 's', 7: 'i', 12: 'i', 13: 'ff', 14: 'iii', 15: 'iii', 16: 'f', 17: 'f', 18: 'f', 19: 'f', 20: 's', 21: 's', 22: 'i'}
def _rcd(r, u):
    patch_heap(u)
    cmd = r.choice(list(ARGS)); parts = []
    for k in ARGS[cmd]:
        if k == 'q': parts.append('"' + rstr(r, NV + ' ', 1, 20) + '"')
        elif k == 's': parts.append(rstr(r, NV, 1, 15))
        else: parts.append(num(r, k == 'f'))
    setscan(u, ''.join(rstr(r, ' \t\n', 1, 3) + p for p in parts) + ' x')
    u.mem_write(CL1, bytes(r.randrange(256) for _ in range(0x5C)))
    return [cmd, CL1]
CASES += [dict(orig=0x01A350, new='Sequence_ReadCommandData', args=_rcd, orig_regs={'esi': 1}, out=SCAN + DEST, n=400)]
CMDS = {'pause': 'f', 'text': 'q', 'sound': 's', 'firetargets': 'q', 'killtargets': 'q', 'gosub': 's', 'sentence': 's', 'repeat': 'i'}
MODS = {'effect': 'i', 'position': 'ff', 'color': 'iii', 'color2': 'iii', 'fadein': 'f', 'fadeout': 'f', 'holdtime': 'f', 'fxtime': 'f', 'speaker': 's', 'listener': 's', 'channel': 'i'}
def item(r, table):
    name = r.choice(list(table)); s = r.choice([name, name.upper()]) + rstr(r, ' \t', 0, 2) + '=' 
    for k in table[name]:
        s += rstr(r, ' \t', 1, 3)
        if k == 'q': s += '"' + rstr(r, NV + ' ', 1, 12) + '"'
        elif k == 's': s += rstr(r, NV, 1, 10)
        else: s += num(r, k == 'f')
    return s
def line(r, table, n=None):
    n = n or r.randrange(1, 4)
    return (rstr(r, ' \t', 0, 2) + ',' + rstr(r, ' \t', 0, 2)).join(item(r, table) for _ in range(n)) + rstr(r, ' \t', 0, 2) + '\n' + rstr(r, ' \t', 0, 2) + r.choice(['#', '$', '}', 'x'])
ENT = SCRATCH + 0x3800
def mk_entry(r, u):
    # entry with 0..3 command lines already
    prev = 0
    for i in range(r.randrange(4)):
        a = SCRATCH + 0x3900 + i * 0x60; u.mem_write(a, b'\0' * 0x5C); u.mem_write(a + 0x58, struct.pack('<I', prev)); prev = a
    u.mem_write(ENT, struct.pack('<5I', 0, 0, prev, 0, 0))
def _pmod(r, u):
    patch_heap(u); setscan(u, item(r, MODS) + rstr(r, ' \t', 0, 2) + r.choice([',', '\n', '\n,']) + ' x'); rand_cmd(r, u, CL1, False); return [CL1]
def _pmodline(r, u):
    patch_heap(u); mk_entry(r, u); setscan(u, line(r, MODS)); return [ENT, r.randrange(2)]
def _pcmd(r, u):
    patch_heap(u); mk_entry(r, u); setscan(u, item(r, dict(CMDS, **MODS)) + r.choice([' , x', '\n x', ' }']))
    a = SCRATCH + 0x3900; u.mem_write(a, b'\0' * 0x5C); return [a]
def _pcmdline(r, u):
    patch_heap(u); mk_entry(r, u); setscan(u, line(r, dict(CMDS, **MODS))); return [ENT]
HEAP = [(SCRATCH + 0xC000, 0x800, 'bytes')]
ENTOUT = [(ENT, 20, 'bytes'), (SCRATCH + 0x3900, 0x200, 'bytes'), (0x7D6DC0, 0x5C, 'bytes')]
CASES += [
    dict(orig=0x01A6F0, new='Sequence_ParseModifier', args=_pmod, out=SCAN + DEST, ret='eax_lo8', n=300),
    dict(orig=0x01A830, new='Sequence_ParseModifierLine', args=_pmodline, orig_regs={'ebx': 0}, out=SCAN + ENTOUT + HEAP, ret='eax_lo8', n=300),
    dict(orig=0x01A8B0, new='Sequence_ParseCommand', args=_pcmd, orig_regs={'ecx': 0}, out=SCAN + ENTOUT + HEAP, ret='eax_lo8', n=300),
    dict(orig=0x01A9D0, new='Sequence_ParseCommandLine', args=_pcmdline, orig_regs={'ebx': 0}, out=SCAN + ENTOUT + HEAP, ret='eax_lo8', n=300),
]
F32 = lambda x: struct.pack('<f', x)
def _macro(r, u):
    patch_heap(u); mk_entry(r, u)
    setscan(u, rstr(r, ' ', 0, 2) + rstr(r, NV, 1, 10) + r.choice(['\n x', ' }', ' , ' + line(r, dict(CMDS, **MODS))])); return [ENT]
def _safe(r, u):
    prev = 0
    for i in range(r.randrange(5)):
        a = SCRATCH + 0x3900 + i * 0x60
        u.mem_write(a + 0x48, F32(r.choice([0.0, 0.0, -0.5, 0.5, 1.0, r.uniform(-2, 2)])) + struct.pack('<i', r.choice([0, 1, -1, -1])))
        u.mem_write(a + 0x58, struct.pack('<I', prev)); prev = a
    u.mem_write(ENT, struct.pack('<5I', 0, 0, prev, 0, 0)); return [ENT]
def _defcmd(r, u):
    patch_heap(u); mk_entry(r, u); rand_cmd(r, u, 0x7D6DC0, False); return [ENT]
CASES += [
    dict(orig=0x01AA30, new='Sequence_ParseMacro', args=_macro, out=SCAN + ENTOUT + HEAP, ret='eax_lo8', n=300),
    dict(orig=0x01AB60, new='Sequence_IsEntrySafe', args=_safe, orig_regs={'eax': 0}, ret='eax', n=300),
    dict(orig=0x01ABA0, new='Sequence_CreateDefaultsCommand', args=_defcmd, orig_regs={'ebx': 0}, out=ENTOUT + HEAP, n=100),
]

def block(r):
    out = ''
    for _ in range(r.randrange(0, 4)):
        k = r.randrange(3)
        if k == 0: out += '$' + line(r, MODS)[:-1]
        elif k == 1: out += '#' + line(r, CMDS)[:-1]
        else: out += '@' + rstr(r, NV, 1, 8) + r.choice(['\n', ', ' + line(r, CMDS)[:-1]])
    return out
def _entry(r, u):
    patch_heap(u)
    u.mem_write(0x7D6E20, rstr(r, NV, 0, 10).encode() + b'\0'); u.mem_write(0x551840, struct.pack('<i', r.randrange(2)))
    u.mem_write(0x551838, struct.pack('<I', r.choice([0, SCRATCH + 0x3A00])))
    s = rstr(r, NV, 1, 10) + rstr(r, ' \n', 0, 3) + '{\n' + block(r) + '}' + rstr(r, ' \n', 0, 3) + r.choice(['', '%x', '$'])
    import re; s = re.sub(r'(repeat\s*=\s*)-', r'\1', s, flags=re.I)
    setscan(u, s); return []
CASES += [dict(orig=0x01AC10, new='Sequence_ParseEntry', args=_entry, out=SCAN + [(0x551838, 4, 'bytes'), (0x7D6D60, 0xC0, 'bytes')] + HEAP, ret='eax_lo8', n=300)]
GRP = SCRATCH + 0x4000
GNAMES = ['CT_ALERT', 'ct_alert', 'T_FIRE', 'HOST', 'x']
def mk_groups(r, u):
    prev = 0; names = []
    for gi in range(r.randrange(4) - 1, -1, -1):
        g = GRP + gi * 0x200; n = r.randrange(1, 5); name = r.choice(GNAMES); names.append(name)
        u.mem_write(g + 0x100, name.encode() + b'\0')
        sp = 0
        for si in range(n - 1, -1, -1):
            s = g + 0x20 + si * 0x10; u.mem_write(s, struct.pack('<4I', 0x1000 + si, sp, 0, si)); sp = s
        u.mem_write(g, struct.pack('<4I', g + 0x100, n, sp, prev)); prev = g
    u.mem_write(0x55183C, struct.pack('<I', prev))
def _find_grp(r, u):
    mk_groups(r, u); u.mem_write(OUT, r.choice(GNAMES + ['zz']).encode() + b'\0'); return [OUT]
def _by_index(r, u): mk_groups(r, u); return [r.randrange(14)]
def _pick(r, u):
    mk_groups(r, u); u.mem_write(OUT, r.choice(GNAMES + ['zz']).encode() + b'\0'); return [OUT, 0, r.choice([0, OUT + 0x40])]
def _addgrp(r, u):
    patch_heap(u); mk_groups(r, u); u.mem_write(OUT, rstr(r, NV, 0, 8).encode() + b'\0'); return [OUT]
CASES += [
    dict(orig=0x01AE20, new='Sequence_FindSentenceGroup', args=_find_grp, orig_regs={'edi': 0}, ret='eax', n=200),
    dict(orig=0x01AE50, new='Sequence_GetSentenceByIndex', args=_by_index, orig_regs={'eax': 0}, ret='eax', n=200),
    dict(orig=0x01AE90, new='Sequence_PickSentence', args=_pick, out=[(OUT + 0x40, 4, 'bytes')], ret='eax', n=200),
    dict(orig=0x01AEF0, new='Sequence_AddSentenceGroup', args=_addgrp, orig_regs={'eax': 0}, out=[(0x55183C, 4, 'bytes'), (GRP, 0x800, 'bytes')] + HEAP, ret='eax', n=200),
]
def sline(r):
    return rstr(r, ' \t', 0, 2) + r.choice(['CT_', 'T', 'host_A', 'X']) + rstr(r, '0123456789', 0, 3) + ' ' + rstr(r, NV, 1, 2) + rstr(r, NV + ' ,', 0, 30) + r.choice(['\n', '\r\n'])
SENT = [(0x55183C, 12, 'bytes'), (GRP, 0x800, 'bytes')] + HEAP
def _addsent(r, u):
    patch_heap(u); mk_groups(r, u); u.mem_write(0x551844, struct.pack('<I', r.randrange(50))); u.mem_write(0x551840, struct.pack('<I', r.randrange(2)))
    u.mem_write(OUT, r.choice(GNAMES + ['zz']).encode() + b'\0'); u.mem_write(OUT + 0x40, rstr(r, NV, 0, 20).encode() + b'\0'); return [OUT, OUT + 0x40]
def _sline(r, u):
    patch_heap(u); mk_groups(r, u); setscan(u, r.choice([sline(r), ' }']) + 'x'); return []
def _sblock(r, u):
    patch_heap(u); mk_groups(r, u); setscan(u, ' {\n' + ''.join(sline(r) for _ in range(r.randrange(5))) + '}\n' + r.choice(['', 'x'])); return []
CASES += [
    dict(orig=0x01AF80, new='Sequence_AddSentenceToGroup', args=_addsent, orig_regs={'ecx': 0, 'eax': 1}, out=SENT, n=200),
    dict(orig=0x01B060, new='Sequence_ParseSentenceLine', args=_sline, out=SCAN + SENT, ret='eax', n=300),
    dict(orig=0x01B160, new='Sequence_ParseSentenceBlock', args=_sblock, out=SCAN + SENT, ret='eax_lo8', n=300),
]
EB = SCRATCH + 0x5000
ENAMES = ['intro', 'Alpha', 'b2', 'loop_x', 'END']
def mk_cmd(r, u, a, gosub=None, strings=True):
    u.mem_write(a, bytes(r.randrange(256) for _ in range(0x5C)))
    u.mem_write(a, struct.pack('<i', r.choice([0, 3, 4, 8, 9, 10, 11, 8])))
    for i, off in enumerate((0x28, 0x2C, 0x30, 0x34, 0x38, 0x3C, 0x40, 0x44)):
        if off == 0x28: s = gosub
        else: s = rstr(r, NV, 0, 6) if strings and r.random() < 0.5 else None
        if s is None: u.mem_write(a + off, b'\0' * 4)
        else: sa = a + 0x60 + i * 8; u.mem_write(sa, s.encode()[:7] + b'\0'); u.mem_write(a + off, struct.pack('<I', sa))
    u.mem_write(a + 0x58, b'\0' * 4)
def mk_entries(r, u, n=None, gosubs=True, strings=True):
    n = n if n is not None else r.randrange(1, 5)
    names = r.sample(ENAMES, n); prev = 0
    for i in range(n - 1, -1, -1):
        e = EB + i * 0x800
        u.mem_write(e + 0x20, names[i].encode() + b'\0'); u.mem_write(e + 0x30, b'file\0')
        pc = 0
        for c in range(r.randrange(0, 5) - 1, -1, -1):
            a = e + 0x40 + c * 0xC0
            g = r.choice(names[i + 1:]).upper() if gosubs and i + 1 < n and r.random() < 0.3 else None
            mk_cmd(r, u, a, g, strings); u.mem_write(a + 0x58, struct.pack('<I', pc)); pc = a
        u.mem_write(e, struct.pack('<5I', e + 0x30, e + 0x20, pc, prev, 0)); prev = e
    u.mem_write(0x551838, struct.pack('<I', prev))
    return names
EOUT = [(EB, 0x2000, 'bytes')] + [(SCRATCH + 0xC000, 0x2000, 'bytes')]
def _gdb(r, u):
    patch_heap(u); mk_groups(r, u); setscan(u, ' ' + r.choice(['Sentences', 'sentences', 'SENTENCES']) + ' {\n' + ''.join(sline(r) for _ in range(r.randrange(4))) + '}\n'); return []
def _gefn(r, u):
    names = mk_entries(r, u, gosubs=False); u.mem_write(OUT, r.choice(ENAMES + ['zz', 'ALPHA']).encode() + b'\0'); return [OUT]
def _copycmd(r, u):
    patch_heap(u); mk_cmd(r, u, EB, r.choice([None, 'gs'])); return [EB]
def _copylist(r, u):
    patch_heap(u); mk_entries(r, u, 1); return [struct.unpack('<I', u.mem_read(EB + 8, 4))[0]]
def _expand1(r, u):
    patch_heap(u); mk_entries(r, u); return [EB]
def _expandall(r, u):
    patch_heap(u); mk_entries(r, u); return []
def _flatten(r, u):
    patch_heap(u); mk_entries(r, u, 1, False)
    rand_cmd(r, u, 0x7D6D60, False)
    c = struct.unpack('<I', u.mem_read(EB + 8, 4))[0]; seen = False; first = True
    while c:
        t = 8 if first else struct.unpack('<i', u.mem_read(c, 4))[0]
        if t == 10 and not seen: t = 0
        if t not in (8, 9, 10): seen = True
        u.mem_write(c, struct.pack('<i', t)); first = False
        c = struct.unpack('<I', u.mem_read(c + 0x58, 4))[0]
    return [EB]
CASES += [
    dict(orig=0x01B1D0, new='Sequence_ParseGlobalDataBlock', args=_gdb, out=SCAN + SENT, ret='eax_lo8', n=100),
    dict(orig=0x01B250, new='Sequence_GetEntryForName', args=_gefn, orig_regs={'ecx': 0}, ret='eax', n=200),
    dict(orig=0x01B2C0, new='Sequence_CopyCommand', args=_copycmd, out=EOUT, ret='eax', n=200),
    dict(orig=0x01B590, new='Sequence_CopyCommandList', args=_copylist, orig_regs={'eax': 0}, out=EOUT, ret='eax', n=200),
    dict(orig=0x01B5D0, new='Sequence_ExpandGosubsForEntry', args=_expand1, out=EOUT, ret='eax', n=300),
    dict(orig=0x01B6B0, new='Sequence_ExpandAllGosubs', args=_expandall, out=EOUT, n=300),
    dict(orig=0x01B6E0, new='Sequence_FlattenEntry', args=_flatten, orig_regs={'eax': 0}, out=EOUT + [(0x7D6D60, 0x5C, 'bytes')], n=300),
]

import re
def seqfile(r):
    names = r.sample(['intro', 'Alpha', 'b2', 'loop_x', 'END', 'mid'], r.randrange(0, 5)); out = []
    parts = []
    for i, n in enumerate(names):
        body = block(r)
        # gosubs only to earlier entries (no cycles, no self)
        if i and r.random() < 0.5: body += '@' + r.choice(names[:i]) + '\n'
        if i and r.random() < 0.3: body += '#gosub = ' + r.choice(names[:i]) + '\n'
        body = re.sub(r'(repeat\s*=\s*)-', r'\1', body, flags=re.I)
        body = re.sub(r'(gosub\s*=\s*)[^\s,]+', lambda m: m.group(1) + (r.choice(names[:i]) if i else 'x'), body, flags=re.I)
        body = re.sub(r'@[^\s,]+', lambda m: '@' + (r.choice(names[:i]) if i else ''), body)
        if not i: body = re.sub(r'gosub', 'sound', body, flags=re.I)
        if not i: body = re.sub(r'@[^\n]*\n', '', body)
        parts.append('%' + n + ' {\n' + body.replace('/', '_') + '}\n')
    if r.random() < 0.5: parts.insert(0, '$' + line(r, MODS)[:-2].replace('/', '_') + '\n')
    if r.random() < 0.5: parts.append('!Sentences {\n' + ''.join(sline(r) for _ in range(r.randrange(3))).replace('/', '_') + '}\n')
    if r.random() < 0.5: parts.insert(r.randrange(len(parts) + 1), '// comment %x\n/* block\n comment */\n')
    return ''.join(parts)
def _pbuf(r, u):
    patch_heap(u); u.mem_write(0x551838, b'\0' * 16)
    s = seqfile(r).encode(); u.mem_write(SCRATCH + 0x8000, s + b'\0')
    return [SCRATCH + 0x8000, len(s)]
CASES += [dict(orig=0x01B740, new='Sequence_ParseBuffer', args=_pbuf, orig_regs={'eax': 0}, out=[(0x551830, 0x18, 'bytes'), (0x7D6D60, 0xC0, 'bytes'), (SCRATCH + 0xC000, 0x3F00, 'bytes')], n=300)]
FREED = [(SCRATCH + 0xB000, 0x200, 'bytes'), (SCRATCH + 0xBFFC, 4, 'bytes')]
def _seqget(r, u):
    mk_entries(r, u, gosubs=False); u.mem_write(OUT, r.choice(ENAMES + ['zz', 'ALPHA']).encode() + b'\0'); return [0, OUT]
def _freecmd(r, u):
    patch_heap(u); mk_cmd(r, u, EB, r.choice([None, 'gs'])); return [EB]
def _purgegrp(r, u):
    patch_heap(u); mk_groups(r, u)
    g = struct.unpack('<I', u.mem_read(0x55183C, 4))[0] or GRP
    if g == GRP: u.mem_write(GRP, b'\0' * 16)
    s = struct.unpack('<I', u.mem_read(g + 8, 4))[0]
    while s:
        u.mem_write(s + 8, struct.pack('<I', r.randrange(2))); u.mem_write(s, struct.pack('<I', r.choice([0, 0x5000 + s])))
        s = struct.unpack('<I', u.mem_read(s + 4, 4))[0]
    u.mem_write(0x551844, struct.pack('<I', 20))
    return [g, r.randrange(2)]
def _purge(r, u):
    patch_heap(u); mk_groups(r, u); mk_entries(r, u, gosubs=False)
    e = struct.unpack('<I', u.mem_read(0x551838, 4))[0]
    while e:
        u.mem_write(e + 0x10, struct.pack('<I', r.randrange(2))); e = struct.unpack('<I', u.mem_read(e + 0xC, 4))[0]
    g = struct.unpack('<I', u.mem_read(0x55183C, 4))[0]
    while g:
        s = struct.unpack('<I', u.mem_read(g + 8, 4))[0]
        while s: u.mem_write(s + 8, struct.pack('<I', r.randrange(2))); s = struct.unpack('<I', u.mem_read(s + 4, 4))[0]
        g = struct.unpack('<I', u.mem_read(g + 0xC, 4))[0]
    return [r.randrange(2)]
CASES += [
    dict(orig=0x01B930, new='SequenceGet', args=_seqget, ret='eax', n=200),
    dict(orig=0x01B9C0, new='Sequence_FreeCommand', args=_freecmd, orig_regs={'eax': 0}, out=FREED, n=100),
    dict(orig=0x01BA40, new='Sequence_PurgeSentenceGroup', args=_purgegrp, orig_regs={'ebx': 0}, out=FREED + [(GRP, 0x800, 'bytes'), (0x551844, 4, 'bytes')], n=200),
    dict(orig=0x01BAC0, new='Sequence_PurgeEntries', args=_purge, out=FREED + [(GRP, 0x800, 'bytes'), (EB, 0x2000, 'bytes'), (0x551838, 16, 'bytes')], n=300),
]
