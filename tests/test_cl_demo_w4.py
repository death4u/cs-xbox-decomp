from difftest import SCRATCH
from w4util import patch_fs, FSOUT
import struct
def common(r, u):
    patch_fs(u, bytes(r.randrange(256) for _ in range(64)))
    u.mem_write(0x781320, bytes(r.randrange(256) for _ in range(28)))
    u.mem_write(0x78546C, struct.pack('<I', r.choice([0, 0x1234])))
    u.mem_write(0x785460, struct.pack('<f', r.uniform(0, 100))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1000)))
    u.mem_write(0x785464, struct.pack('<i', r.randrange(1000))); u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000)))
SEQ = [(0x781320, 28, 'bytes')]
CASES = [
    dict(orig=0x020090, new='CL_WriteDemoSequence', args=lambda r, u: (common(r, u), [0x777])[1], orig_regs={'esi': 0}, out=FSOUT, n=20),
    dict(orig=0x020120, new='CL_ReadDemoSequence', args=lambda r, u: (common(r, u), [])[1], out=FSOUT + SEQ, n=20),
    dict(orig=0x020490, new='CL_WriteDemoClientData', args=lambda r, u: (common(r, u), u.mem_write(SCRATCH, bytes(range(32))), [SCRATCH])[2], out=FSOUT, n=50),
    dict(orig=0x020530, new='CL_WriteDemoWeaponAnim', args=lambda r, u: (common(r, u), [r.randrange(10), r.randrange(10)])[1], out=FSOUT, n=50),
]
RND = lambda r, n: bytes(r.randrange(256) for _ in range(n))
HIST = [(0x3AAD48, 0x1B4 * 32, 'bytes')]
CUR = [(0x7D6604, 0x1B0, 'bytes')]
def _fix(r, u): u.mem_write(SCRATCH, RND(r, 0x1B4)); return [SCRATCH]
def _setvi(r, u):
    rp = SCRATCH; u.mem_write(rp, RND(r, 0xE8)); u.mem_write(rp + 0xC8, struct.pack('<II', SCRATCH + 0x100, SCRATCH + 0x200))
    u.mem_write(SCRATCH + 0x100, RND(r, 0x34)); u.mem_write(SCRATCH + 0x200, RND(r, 0x84)); u.mem_write(SCRATCH + 0x300, RND(r, 12))
    return [rp, SCRATCH + 0x300, r.randrange(1000)]
def _push(r, u):
    u.mem_write(0x3AAD48, RND(r, 0x1B4 * 32)); u.mem_write(SCRATCH, RND(r, 0x1B4))
    return [SCRATCH, struct.unpack('<I', struct.pack('<f', r.uniform(0, 100)))[0]]
def _readvi(r, u):
    common(r, u); patch_fs(u, RND(r, 0x1B4)); u.mem_write(0x3AAD48, RND(r, 0x1B4 * 32))
    return [struct.unpack('<I', struct.pack('<f', r.uniform(0, 100)))[0]]
def _snd(r, u):
    common(r, u); u.mem_write(SCRATCH, ('weapons/x%d.wav' % r.randrange(1000)).encode() + b'\0')
    f = lambda: struct.unpack('<I', struct.pack('<f', r.uniform(0, 1)))[0]
    return [r.randrange(8), SCRATCH, f(), f(), r.randrange(256), r.randrange(256)]
CASES += [
    dict(orig=0x01DE20, new='CL_DemoInfoFixPointers', args=_fix, orig_regs={'eax': 0}, out=[(SCRATCH, 0x1B4, 'bytes')], n=10),
    dict(orig=0x01DE40, new='CL_SetDemoViewInfo', args=_setvi, orig_regs={'edx': 0, 'eax': 1}, out=CUR, n=50),
    dict(orig=0x020220, new='CL_PushDemoInfo', args=_push, out=HIST, n=20),
    dict(orig=0x0202B0, new='CL_ReadDemoInfo', args=_readvi, out=HIST + CUR + FSOUT, n=20),
    dict(orig=0x0201D0, new='CL_ReadDemoSequenceOrPlayer', args=lambda r, u: (common(r, u), u.mem_write(0x438A24, struct.pack('<I', 0)), [])[2], out=FSOUT + SEQ, n=10),
    dict(orig=0x0205F0, new='CL_WriteDemoSound', args=_snd, orig_regs={'esi': 1}, out=FSOUT, n=50),
]
from w4util import patch_heap
def _rcmd(r, u):
    common(r, u); patch_heap(u); u.mem_write(SCRATCH, ('xyz'[:r.randrange(4)] + 'abcdef'[:r.randrange(3)]).encode() + b'\0'); return [SCRATCH]
CASES += [dict(orig=0x020370, new='CL_RecordCommand', args=_rcmd, orig_regs={'eax': 0}, out=FSOUT + [(0x0C00B000, 8, 'bytes')], n=50)]
def _wev(r, u):
    common(r, u); u.mem_write(SCRATCH, RND(r, 0x48)); return [r.randrange(4), r.randrange(100), struct.unpack('<I', struct.pack('<f', r.uniform(0, 2)))[0], SCRATCH]
CASES += [dict(orig=0x020950, new='CL_WriteDemoEvent', args=_wev, out=FSOUT, n=50)]
def _wstart(r, u):
    common(r, u); u.mem_write(0x785470, struct.pack('<I', r.choice([0, 0x5678, 0x5678])))
    u.mem_write(0x7D6600, RND(r, 0x1B4))
    u.mem_write(SCRATCH + 0x100, RND(r, 0x100)); n = r.randrange(0, 0x100)
    u.mem_write(SCRATCH, struct.pack('<5I', 0, 0, SCRATCH + 0x100, 0x100, n))
    return [r.randrange(0, 0x100), SCRATCH]
CASES += [dict(orig=0x020B80, new='CL_WriteDemoStartup', args=_wstart, orig_regs={'ebx': 1}, out=FSOUT[:1] + [(0x0C007000, 0x600, 'bytes')], n=100)]
def _wmsg(r, u):
    a = _wstart(r, u); u.mem_write(0x785454, struct.pack('<I', r.choice([0, 1, 1]))); u.mem_write(0x785580, struct.pack('<I', r.randrange(100)))
    return a
CASES += [dict(orig=0x020D20, new='CL_WriteDemoMessage', args=_wmsg, orig_regs={'ebx': 1}, out=FSOUT[:1] + [(0x0C007000, 0x600, 'bytes'), (0x785580, 4, 'bytes')], n=100)]
from w4util import patch_log, CALLLOG
def _stop(r, u):
    common(r, u); patch_heap(u)
    u.mem_write(0x438A24, b'\0' * 4)
    for a in (0x021F90, 0x021E20, 0x03B970): patch_log(u, a, 0)
    u.mem_write(0x785458, struct.pack('<I', r.choice([0, 1, 1])))
    u.mem_write(0x78545C, struct.pack('<I', r.randrange(2))); u.mem_write(0x3718FC, struct.pack('<f', r.choice([0.0, 1.0])))
    u.mem_write(0x551864, struct.pack('<II', r.choice([0, 0x4444]), 7))
    return []
CASES += [dict(orig=0x020C70, new='CL_StopPlayback', args=_stop, out=CALLLOG + [(0x0C008FF0, 4, 'bytes'), (0x785454, 0x20, 'bytes'), (0x7812E0, 4, 'bytes'), (0x551860, 8, 'bytes'), (0x0C00B000, 8, 'bytes')], n=100)]
