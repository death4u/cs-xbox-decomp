from difftest import SCRATCH
from w5util import st0_thunk, THUNK, ST0OUT
import struct
F = lambda *v: struct.pack('<%df' % len(v), *v)
def _ring(r, u):
    size = r.choice([8, 13, 64, 100])
    cnt = r.randrange(size + 1); w = r.randrange(size)
    rb = SCRATCH + 0x1000
    u.mem_write(rb, struct.pack('<4i', cnt, r.randrange(size), w, size) + bytes(r.randrange(256) for _ in range(size)))
    n = r.choice([0, 1, 3, r.randrange(size + 1), r.randrange(3 * size)])
    u.mem_write(SCRATCH, bytes(r.randrange(256) for _ in range(n)))
    return [SCRATCH, rb, n]
def _dtime(r, u):
    u.mem_write(0x3718EC, F(r.choice([1.0, 0.5, r.uniform(0.1, 4)]))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000)))
    st0_thunk(u, 0x01DE10); return []
HIST = 0x3AAD48
def _interp(r, u):
    rt = r.uniform(10, 1000); u.mem_write(0x6CE040, struct.pack('<d', rt)); u.mem_write(0x3718EC, F(1.0))
    st = r.uniform(0, 5); u.mem_write(0x785460, F(st))
    u.mem_write(0x78545C, struct.pack('<I', r.choice([0, 0, 0, 1])))
    now = rt - st - 0.02
    t0 = now + r.uniform(-0.05, 0.1); step = r.choice([0.01, 0.02, 0.03, 0.0])
    nz = r.choice([31, 32, r.randrange(1, 32)])
    for i in range(32):
        b = bytearray(r.randrange(256) for _ in range(0x1B4))
        tm = 0.0 if i >= nz else t0 - i * step * r.uniform(0.5, 1.5)
        b[0:4] = F(tm)
        for off in (4, 0x5C, 0x68, 0x74, 0x1A4): b[off:off + 12] = F(*[r.uniform(-1000, 1000) for _ in range(3)])
        b[0x10:0x1C] = F(*[r.uniform(-180, 360) for _ in range(3)])
        u.mem_write(HIST + i * 0x1B4, bytes(b))
    u.mem_write(SCRATCH, bytes(r.randrange(256) for _ in range(0x100)))
    return [SCRATCH, SCRATCH + 0x200, SCRATCH + 0x210]
CASES = [
    dict(orig=0x01DD60, new='RingBuffer_Write', args=_ring, orig_regs={'ecx': 0}, out=[(SCRATCH + 0x1000, 0x80, 'bytes')], n=300),
    dict(orig=THUNK, new='w5_st0_CL_DemoTime', args=_dtime, out=ST0OUT, n=100),
    dict(orig=0x01DEB0, new='CL_DemoInterpolateView', args=_interp, out=[(SCRATCH, 0x100, 'bytes'), (SCRATCH + 0x200, 0x14, 'bytes'), (HIST, 0x1B4 * 32, 'bytes')], n=300),
]
from w5util import patch_fs5, FSOUT5, set_args, patch_printf, PRINTOUT, patch_heap
def demofile(r, bad=False):
    h = bytearray(0x220)
    h[0:8] = b'HLDEMO\0\0' if r.random() > 0.1 else b'HLDEMX\0\0'
    h[8:16] = struct.pack('<ii', 5, 46)
    h[0x10:0x20] = b'de_dust2\0'.ljust(16, b'\0'); h[0x114:0x124] = b'cstrike\0'.ljust(16, b'\0')
    n = r.choice([0, 1, 2, 3, 5, 2000, -1]) if bad else r.choice([1, 2, 3, 5])
    segs = b''
    ents = b''
    for i in range(max(0, min(n, 8))):
        desc = (b'Playback %d' % i).ljust(64, b'\0')
        ents += struct.pack('<i', 0 if i == 0 else 1) + desc + struct.pack('<iifiii', r.randrange(128), r.randrange(20), r.uniform(0, 100), r.randrange(10000), 0x300 + i * 0x40, r.randrange(100000))
    data = bytes(h) + bytes(r.randrange(256) for _ in range(0x100))
    data = data[:0x21C] + struct.pack('<i', len(data)) + data[0x220:]
    return data + struct.pack('<i', n) + ents
def _listdemo(r, u):
    patch_heap(u); patch_printf(u)
    patch_fs5(u, demofile(r, True), handles=(r.choice([0, 0x1234, 0x1234, 0x1234]),) * 4)
    u.mem_write(0x748648, struct.pack('<I', r.choice([1, 1, 1, 0])))
    u.mem_write(0x785454, struct.pack('<II', r.random() < 0.1, r.random() < 0.1))
    set_args(u, ['listdemo', r.choice(['demo1', 'x.dem', 'foo/bar'])])
    return []
CASES += [dict(orig=0x01FB60, new='CL_ListDemo_f', args=_listdemo, out=PRINTOUT + FSOUT5 + [(0x78546C, 4, 'bytes')], n=200)]
def _entries(r, u, n):
    ents = SCRATCH + 0x2000
    for i in range(n):
        u.mem_write(ents + i * 0x5C, struct.pack('<i', i > 0) + b'x' * 64 + struct.pack('<iifiii', r.choice([0, 4, 8, 0x10, 0x18, 0x1C, 0x7F, r.randrange(128)]), r.randrange(20), 1.0, 5, 0x300 + i, 9))
    u.mem_write(0x551860, struct.pack('<II', n, ents))
    return ents
def _segfx(r, u):
    patch_printf(u); jmp(u, 0x03B970, sym('w5_cbuf_log'))
    ents = _entries(r, u, 4)
    u.mem_write(0x55185C, struct.pack('<I', r.choice([0, ents, ents + 0x5C, ents + 0xB8, ents + 0x114])))
    u.mem_write(0x74A290, F(r.uniform(0, 100)))
    return []
FADE = [(0x74A244, 0x18, 'bytes'), (0x7D67C0, 10, 'bytes')]
def _nextseg(r, u):
    _segfx(r, u); patch_fs5(u, b'')
    patch_printf(u, 0x05BC40)
    u.mem_write(0x7D6190, struct.pack('<i', r.randrange(-1, 5)))
    u.mem_write(0x3718EC, F(r.choice([1.0, 2.0]))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000)))
    u.mem_write(0x78546C, struct.pack('<I', 0x1234))
    return []
from w5util import jmp, sym
CBUF = [(0x0C010FFC, 4, 'bytes'), (0x0C010000, 0x1000, 'bytes')]
CASES += [
    dict(orig=0x01FEE0, new='CL_DemoSegmentEffects', args=_segfx, out=PRINTOUT + FADE, n=200),
    dict(orig=0x01FFE0, new='CL_NextDemoSegment', args=_nextseg, ret='eax', out=PRINTOUT + FSOUT5 + [(0x785460, 12, 'bytes'), (0x785580, 4, 'bytes'), (0x55185C, 4, 'bytes'), (0x7D6190, 4, 'bytes')], n=200),
]
def _rwa(r, u):
    patch_fs5(u, bytes(r.randrange(256) for _ in range(8))); u.mem_write(0x78546C, struct.pack('<I', 0x1234))
    u.mem_write(0x785454, struct.pack('<I', r.randrange(2))); u.mem_write(0x785460, F(1.0)); return []
CASES += [dict(orig=0x020AF0, new='CL_ReadDemoWeaponAnim', args=_rwa, out=FSOUT5 + [(0x7791E0, 8, 'bytes'), (0x778CAE, 4, 'bytes')], n=50)]
from w5util import patch_strlog
def _stop(r, u):
    patch_heap(u); patch_printf(u); patch_fs5(u, bytes(0x300)); patch_strlog(u, 0x238F72, 1); patch_strlog(u, 0x22CBBB, 2)
    u.mem_write(0x0C006FF8, struct.pack('<I', 0x0C009000 + r.randrange(0x300)))
    u.mem_write(0x748648, struct.pack('<I', r.choice([1, 1, 1, 0])))
    u.mem_write(0x785454, struct.pack('<I', r.choice([1, 1, 1, 0])))
    u.mem_write(0x78546C, struct.pack('<I', 0x1234))
    ents = _entries(r, u, r.randrange(1, 5)); u.mem_write(0x55185C, struct.pack('<I', ents + 0x5C * r.randrange(1)))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x785460, F(r.uniform(0, 100)))
    u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000))); u.mem_write(0x785464, struct.pack('<i', r.randrange(1000)))
    u.mem_write(0x785580, struct.pack('<i', r.randrange(1000)))
    u.mem_write(0x7D61A0, bytes(r.randrange(256) for _ in range(0x220)))
    u.mem_write(0x785478, struct.pack('<I', r.randrange(2)))
    u.mem_write(0x78547C, r.choice([b'demo1.dem', b'abc', b'x' * 200]) [:259] + b'\0')
    return []
CASES += [dict(orig=0x020E30, new='CL_Stop_f', args=_stop, out=PRINTOUT + FSOUT5 + [(0x785454, 0x20, 'bytes'), (0x785580, 8, 'bytes'), (0x551860, 8, 'bytes'), (SCRATCH + 0x2000, 0x200, 'bytes'), (0x0C00B000, 8, 'bytes')], n=200)]
def _record(r, u):
    patch_heap(u); patch_printf(u); patch_fs5(u, bytes(r.randrange(256) for _ in range(0x400)), handles=(r.choice([0, 0x1234, 0x1234, 0x1234]), 0, 0, 0))
    u.mem_write(0x0C006FF8, struct.pack('<I', 0x0C009000 + r.randrange(0x40)))
    set_args(u, r.choice([['record'], ['record', 'demo1'], ['record', 'a/b'], ['record', '../x'], ['record', 'd', '7'], ['record', 'a', 'b', 'c']]))
    u.mem_write(0x785454, struct.pack('<II', r.random() < 0.1, r.random() < 0.1))
    u.mem_write(0x785470, struct.pack('<I', r.choice([0, 0x5555, 0x5555, 0x5555])))
    u.mem_write(0x7812E0, struct.pack('<I', r.choice([5, 5, 5, 3])))
    u.mem_write(0x7481E0, b'cstrike\0'); u.mem_write(SCRATCH + 0x3000, b'maps/de_dust2.bsp\0'); u.mem_write(0x778A68, struct.pack('<I', SCRATCH + 0x3000))
    u.mem_write(0x7791CC, struct.pack('<I', r.randrange(1 << 32)))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x785460, F(r.uniform(0, 100)))
    u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000))); u.mem_write(0x785464, struct.pack('<i', r.randrange(1000)))
    return []
CASES += [dict(orig=0x0210D0, new='CL_Record_f', args=_record, out=PRINTOUT + FSOUT5 + [(0x785454, 0x140, 'bytes'), (0x7D61A0, 0x220, 'bytes'), (0x55185C, 12, 'bytes'), (0x0C00C000, 0xB8, 'bytes')], n=300)]
def _play(r, u):
    patch_heap(u); patch_printf(u); patch_log(u, 0x028F20, 0)
    d = bytearray(demofile(r, True))
    if r.random() < 0.2: d[8:12] = struct.pack('<i', 4)
    patch_fs5(u, bytes(d), handles=(r.choice([0, 0x1234, 0x1234, 0x1234]),) * 4)
    u.mem_write(0x748648, struct.pack('<I', r.choice([1, 1, 1, 0])))
    set_args(u, r.choice([['playdemo'], ['playdemo', 'demo1'], ['playdemo', 'x', '2.5'], ['playdemo', 'x', '0'], ['playdemo', 'x', '-1'], ['playdemo', 'x', '0.001'], ['playdemo', 'a', 'b', 'c']]))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000)))
    u.mem_write(0x6BA5E0, bytes(r.randrange(256) for _ in range(20)))
    return []
from w4util import patch_log, CALLLOG
CASES += [dict(orig=0x021690, new='CL_PlayDemo_f', args=_play, out=PRINTOUT + FSOUT5 + CALLLOG + [(0x3718EC, 4, 'bytes'), (0x7812E0, 0x2600, 'bytes'), (0x785240, 0x560, 'bytes'), (0x7D61A0, 0x220, 'bytes'), (0x551850, 0x20, 'bytes'), (0x7D6190, 4, 'bytes'), (0x438A20, 4, 'bytes'), (0x0C00C000, 0x400, 'bytes')], n=300)]
def _dp(r, u, args=None):
    patch_printf(u)
    u.mem_write(0x438A20, struct.pack('<II', r.choice([0, 1, 1]), r.choice([0, sym('w5_test_demoplayer'), sym('w5_test_demoplayer')])))
    set_args(u, args or r.choice([['dem_speed'], ['dem_speed', '2.5'], ['dem_speed', 'x'], ['dem_speed', '1', '2']]))
    u.mem_write(0x0C006F00, struct.pack('<I', r.choice([0, 1, 0x100, 0x101])))
    return []
def _view(r, u):
    _dp(r, u, r.choice([['viewdemo'], ['viewdemo', 'demo1'], ['viewdemo', 'a', 'b']])); patch_log(u, 0x028F20, 0)
    u.mem_write(0x748648, struct.pack('<I', r.choice([1, 1, 1, 0]))); u.mem_write(0x7481E0, b'C:\\games\\cstrike\0')
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x6BA5E0, bytes(r.randrange(256) for _ in range(20)))
    return []
DPOUT = PRINTOUT + [(0x438A20, 4, 'bytes')]
CASES += [dict(orig=a, new=n, args=_dp, out=DPOUT, n=30) for a, n in ((0x021B00, 'CL_DemPlay_f'), (0x021B30, 'CL_DemPause_f'), (0x021B60, 'CL_DemSpeed_f'), (0x021BF0, 'CL_DemStart_f'))]
CASES += [dict(orig=0x021C10, new='CL_ViewDemo_f', args=_view, out=DPOUT + CALLLOG + [(0x7812E0, 0x2600, 'bytes'), (0x785240, 0x560, 'bytes')], n=200)]
def _td(r, u):
    patch_printf(u)
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000)))
    u.mem_write(0x78558C, F(r.choice([r.uniform(0, 5000), struct.unpack('<d', bytes(u.mem_read(0x6CE040, 8)))[0]])))
    u.mem_write(0x785588, struct.pack('<i', r.randrange(100000))); u.mem_write(0x78545C, struct.pack('<I', 1))
    return []
def _tdcmd(r, u):
    _play(r, u); jmp(u, 0x041F20, sym('w5_strlog1_ret')); jmp(u, 0x041F90, sym('w5_ptrstr_log')); u.mem_write(0x0C005FF8, struct.pack('<I', r.choice([0, SCRATCH + 0x3800])))
    return []
def _fpslog(r, u):
    _td(r, u); patch_fs5(u, b''); jmp(u, 0x0468A0, sym('w5_fprintf_log'))
    patch_log(u, 0x05C9D0, 1); patch_log(u, 0x028F20, 0); jmp(u, 0x041F20, sym('w5_strlog1_ret')); jmp(u, 0x041F90, sym('w5_ptrstr_log')); u.mem_write(0x0C005FF8, struct.pack('<I', r.choice([0, SCRATCH + 0x3800])))
    u.mem_write(0x7481C0, b'1.1.2.1/Xbox\0'); u.mem_write(0x7D63C0, struct.pack('<ii', r.randrange(100), r.randrange(100)))
    n = r.randrange(5); u.mem_write(0x7D67B4, struct.pack('<i', n)); u.mem_write(0x7D67E0, struct.pack('<5i', *[r.randrange(200) for _ in range(5)]))
    set_args(u, ['x'] * r.randrange(3)); u.mem_write(0x7812E0, struct.pack('<I', r.randrange(2)))
    if r.random() < 0.3:   # -noquit on the command line (com_argc 748528, com_argv 74852C)
        u.mem_write(0x748528, struct.pack('<II', 2, SCRATCH + 0x3900)); u.mem_write(SCRATCH + 0x3900, struct.pack('<II', SCRATCH + 0x3A00, SCRATCH + 0x3A10))
        u.mem_write(SCRATCH + 0x3A00, b'cs\0'); u.mem_write(SCRATCH + 0x3A10, b'-noquit\0')
    return []
TD = [(0x785580, 0x10, 'bytes'), (0x78545C, 4, 'bytes')]
CASES += [
    dict(orig=0x021E20, new='CL_FinishTimeDemo', args=_td, out=PRINTOUT + TD, n=100),
    dict(orig=0x021E80, new='CL_TimeDemo_f', args=_tdcmd, out=PRINTOUT + FSOUT5 + CALLLOG + TD + [(0x7812E0, 0x2600, 'bytes'), (0x785240, 0x560, 'bytes')], n=100),
    dict(orig=0x021EE0, new='CL_GG_f', args=_tdcmd, out=PRINTOUT + FSOUT5 + CALLLOG + TD + [(0x7812E0, 0x2600, 'bytes'), (0x785240, 0x560, 'bytes'), (0x7D63C0, 12, 'bytes'), (0x7D67B4, 4, 'bytes'), (0x7D65E0, 4, 'bytes')], n=100),
    dict(orig=0x021F90, new='CL_WriteFpsLog', args=_fpslog, out=PRINTOUT + FSOUT5 + CALLLOG + [(0x5EF7A0, 4, 'bytes'), (0x551F98, 4, 'bytes')], n=200),
]
def _ggs(r, u):
    u.mem_write(0x7D65E0, F(r.choice([0.0, r.uniform(0, 100)])))
    u.mem_write(0x6CE408, F(r.choice([0.0, 0.0, 1.0])))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000)))
    u.mem_write(0x7D63C0, struct.pack('<iii', r.randrange(50000), r.randrange(50000), r.randrange(100000)))
    u.mem_write(0x7D67B4, struct.pack('<i', r.choice([0, 5, 299, 300])))
    t = struct.unpack('<f', bytes(u.mem_read(0x7D65E0, 4)))[0] + r.choice([0.5, 1.0, 1.5, r.uniform(0, 3)])
    return [struct.unpack('<I', F(t))[0]]
def _wbuf(r, u):
    patch_fs5(u, b''); u.mem_write(0x785454, struct.pack('<I', r.choice([0, 1, 1]))); u.mem_write(0x78546C, struct.pack('<I', r.choice([0, 0x1234, 0x1234])))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000))); u.mem_write(SCRATCH + 0x100, bytes(r.randrange(256) for _ in range(64)))
    return [r.choice([-1, 0, 5, 64]), SCRATCH + 0x100]
def _rbuf(r, u):
    patch_printf(u); n = r.choice([0, 1, 7, 100])
    patch_fs5(u, struct.pack('<i', n) + bytes(r.randrange(256) for _ in range(n)))
    u.mem_write(0x7D6D18, struct.pack('<I', r.choice([0, sym('w5_buflog')]))); return []
def _flags(r, u): u.mem_write(0x785454, struct.pack('<III', *[r.choice([0, 1, 0x100]) for _ in range(3)])); return []
CASES += [
    dict(orig=0x022170, new='CL_GGSpeeds', args=_ggs, out=[(0x7D63C0, 12, 'bytes'), (0x7D65E0, 4, 'bytes'), (0x7D67B4, 4, 'bytes'), (0x7D67E0, 0x4B4, 'bytes'), (0x785588, 8, 'bytes')], n=300),
    dict(orig=0x022240, new='Demo_WriteBuffer', args=_wbuf, out=FSOUT5, n=100),
    dict(orig=0x022310, new='CL_ReadDemoBuffer', args=_rbuf, out=PRINTOUT + [(0x7D6D4C, 4, 'bytes')], n=50),
    dict(orig=0x0223B0, new='Demo_IsRecording', args=_flags, ret='eax', n=20),
    dict(orig=0x0223C0, new='Demo_IsPlayingback', args=_flags, ret='eax', n=20),
    dict(orig=0x0223D0, new='Demo_IsTimeDemo', args=_flags, ret='eax', n=20),
]
def _cdata(r, u):
    u.mem_write(0x7D6CB0, struct.pack('<I', r.choice([0, sym('w5_cdata_cb')]))); u.mem_write(0x0C006F00, struct.pack('<I', r.randrange(2)))
    u.mem_write(0x78578C, struct.pack('<I', r.choice([0, 0, 1]))); u.mem_write(0x74A290, struct.pack('<d', r.uniform(0, 1000)))
    u.mem_write(SCRATCH + 0x100, F(*[r.uniform(-100, 100) for _ in range(8)])); patch_printf(u)
    return [SCRATCH + 0x100]
CDOUT = PRINTOUT + [(0x74A120, 12, 'bytes'), (0x377668, 4, 'bytes'), (0x7D6D4C, 4, 'bytes')]
CASES += [dict(orig=0x01CD40, new='CL_DemoClientData', args=_cdata, orig_regs={'esi': 0}, out=CDOUT, n=50)]
def demostream(r, t0):
    """a run of demo commands: (cmd, time, frame) headers with their data"""
    out = b''
    for i in range(r.randrange(1, 6)):
        cmd = r.choice([0, 1, 2, 3, 4, 5, 7, 9, 0, 1])   # 6 and 8: cl_demo_w4.c's CL_ReadDemoEvent/CL_ReadDemoSound call register-argument functions with stack arguments
        tm = t0 + r.uniform(-1, 1)
        out += struct.pack('<Bfi', cmd, tm, r.randrange(1000))
        if cmd in (0, 1):
            out += bytes(r.randrange(256) for _ in range(0x1B4)) + bytes(r.randrange(256) for _ in range(28))
            n = r.choice([0, 5, 40, -1, 0x10001]) if r.random() < 0.2 else r.choice([0, 5, 40])
            out += struct.pack('<i', n) + bytes(r.randrange(256) for _ in range(max(0, min(n, 64))))
            break
        elif cmd == 3: out += (b'echo %d' % r.randrange(100)).ljust(64, b'\0')
        elif cmd == 4: out += F(*[r.uniform(-100, 100) for _ in range(8)])
        elif cmd == 6: out += struct.pack('<iif', r.randrange(4), r.randrange(10), 0.5) + bytes(0x48)
        elif cmd == 7: out += struct.pack('<ii', r.randrange(10), r.randrange(10))
        elif cmd == 8: out += struct.pack('<ii', 1, 5) + b'a.wav' + struct.pack('<ffii', 1.0, 0.8, 0, 100)
        elif cmd == 9: n = r.randrange(20); out += struct.pack('<i', n) + bytes(n)
    return out
def _rdm(r, u):
    patch_printf(u); patch_printf(u, 0x05BC40); jmp(u, 0x03B970, sym('w5_cbuf_log'))
    for a, n in ((0x028F20, 0), (0x05C9D0, 1), (0x031390, 4), (0x0B0E00, 3), (0x02B710, 0), (0x090A90, 1), (0x100F10, 7), (0x1011C0, 7)): patch_log(u, a, n)
    rt = r.uniform(10, 1000); u.mem_write(0x6CE040, struct.pack('<d', rt)); u.mem_write(0x3718EC, F(1.0))
    u.mem_write(0x785460, F(r.uniform(0, 5))); st = struct.unpack('<f', bytes(u.mem_read(0x785460, 4)))[0]
    patch_fs5(u, demostream(r, rt - st)); u.mem_write(0x78546C, struct.pack('<I', r.choice([0x1234] * 9 + [0])))
    u.mem_write(0x78545C, struct.pack('<I', r.choice([0, 0, 1])))
    fc = r.randrange(1000); u.mem_write(0x6CE048, struct.pack('<i', fc)); u.mem_write(0x55186C, struct.pack('<i', r.choice([fc, fc - 1])))
    u.mem_write(0x785588, struct.pack('<i', r.choice([fc - 1, fc - 5])))
    ents = _entries(r, u, 4); seg = r.choice([0, 1, 2, 3]); u.mem_write(0x7D6190, struct.pack('<i', seg)); u.mem_write(0x55185C, struct.pack('<I', ents + 0x5C * seg))
    for i in range(4): u.mem_write(ents + 0x5C * i + 0x4C, F(r.uniform(0, 10)))
    u.mem_write(0x785580, struct.pack('<i', r.choice([0, 1, 2]))); u.mem_write(0x551868, struct.pack('<i', r.randrange(2)))
    u.mem_write(0x6BA588, struct.pack('<I', SCRATCH + 0x8000))
    u.mem_write(0x438A24, b'\0' * 4); u.mem_write(0x7D6CB0, b'\0' * 8)
    return []
CASES += [dict(orig=0x0223E0, new='CL_ReadDemoMessage', args=_rdm, ret='eax', out=PRINTOUT + CALLLOG + FSOUT5[:1] + [(0x0C006FF8, 4, 'bytes'), (0x6BA590, 4, 'bytes'), (SCRATCH + 0x8000, 0x100, 'bytes'), (0x785440, 0x200, 'bytes'), (0x7D6600, 0x1B4, 'bytes'), (0x3AAD48, 0x1B4 * 2, 'bytes'), (0x781320, 28, 'bytes'), (0x7D67C0, 12, 'bytes'), (0x551860, 0x10, 'bytes'), (0x7D6190, 4, 'bytes'), (0x377668, 4, 'bytes'), (0x7791E0, 8, 'bytes')], n=400)]
def _getdm(r, u):
    a = _rdm(r, u); u.mem_write(0x438A20, struct.pack('<II', r.choice([0, 1]), r.choice([0, sym('w5_test_demoplayer')])))
    u.mem_write(0x0C006F04, struct.pack('<I', r.choice([0, 0, 8]))); u.mem_write(0x6BA58C, struct.pack('<I', 0x4000))
    return a
CASES += [dict(orig=0x022940, new='CL_GetDemoMessage', args=_getdm, ret='eax', out=PRINTOUT + CALLLOG + FSOUT5[:1] + [(0x6BA590, 4, 'bytes'), (SCRATCH + 0x8000, 0x100, 'bytes'), (0x785440, 0x200, 'bytes'), (0x781320, 28, 'bytes')], n=200)]
