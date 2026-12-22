from difftest import SCRATCH
import struct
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
