"""small helpers of the Xbox version (src/engine/xbox_util_c2.c)"""
from eng24lib import *
def _sel(e):
    def f(e, a):
        for p in a[1:4]:
            if p: n = e.ru(p); e.log[-1][1].append(('s', e.rd(p, 4 + 4 * n)))
        e.log[-1][1].append(('s', e.rd(a[4], 8)))
    e.stub_addr(0x2630C8, 'select', 'i', 'r', [('s', 'i')] + [('s', 'o')] * 4, lambda a: e.rs.choice([0, 1, 1, -1, 2]), fn=f)
    s = e.alloc(4); e.wi(s, e.r.randrange(-1, 99)); o = [e.r.choice([0, e.alloc(4)]) for _ in range(3)]; return [o[0], s, o[1], o[2]]
def clock(e): e.stub('QueryPerformanceCounter', 1, fn=lambda e, a: e.w(a[0], b) if DATA0 <= a[0] < STK0 and (b := struct.pack('<q', e.rs.randrange(1 << 40))) else e.u.mem_write(a[0], struct.pack('<q', e.rs.randrange(1 << 40))))
def watch(e): p = e.alloc(0x20); e.f(p, e.r.choice([1.36e-9, 1.0, 0.0])); e.w(p + 8, struct.pack('<qqi', e.r.randrange(1 << 40), e.r.randrange(1 << 40), B(e))); return p
def _watch(e):
    clock(e); e.stub_addr(0x200E3D, 'QueryPerformanceFrequency', 'i', 'r', [('s', 'o')], 1, fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', e.rs.choice([733333333, 1, 5000]))))
    return [watch(e)]
def pads(e, p=.5):
    for i in range(4): e.wu(0x385048 + 4 + 0xE0 * i, e.r.choice([0, 0x55]) if B(e, .8) else 0, 0, B(e, .3))
def ctl(e):
    e.stub('Cbuf_AddText'); e.stub('Xbox_IsTraining', B(e)); e.stub('UI_BackIfNotPaused'); e.stub('UI_FindOpenDialog', e.r.choice([0, 0x99])); e.stub('XBInput_GetInput')
    launcher(e); e.wi(0x3852F8, e.r.randrange(4)); e.b(0x55230A, B(e), 0, B(e, .3)); e.b(0x5BD994, B(e), B(e)); e.b(0x55230D, B(e, .95))
    d, d2 = e.alloc(0x398), e.alloc(0x398); e.wi(d + 0xBC, e.r.choice([0, 500, 999, 1000, 1001])); e.wi(d2 + 0xBC, e.r.choice([0, 500, 501])); e.wu(d + 0x37C, e.r.choice([0, d2])); e.wu(0x5523D4, e.r.choice([0, d, d])); pads(e)
def launcher(e): e.wi(0x551854, B(e, .4)); e.wi(0x552084, B(e, .2)); e.wi(0x552080, B(e, .2)); e.wi(0x5259E0, e.r.choice([0, 1, 2, 3, 3, 4])); e.wi(0x74A27C, B(e, .2)); e.b(0x552309, B(e))
def _show(e): ctl(e); e.wi(0x3852F8, e.r.choice([0, 1, 2, 3, 4, -1])); return [B(e, .1), B(e)]
def _upd(e):
    ctl(e); l = e.alloc(0xC00); e.wi(l, e.r.choice([1, 1, 2]), 0, e.r.randrange(4)); e.stub('GetLaunchData', e.r.choice([0, l, l])); e.wi(0x55184C, B(e)); e.wu(0x7D6CCC, e.r.choice([0, e.fn('IN_MouseEvent', args='i')])); e.wi(0x526D44, e.r.randrange(8)); return []
def _done(e): clock(e); e.b(0x552D68, B(e, .3), B(e, .7)); e.wu(0x552D6C, e.r.choice([0, 7, 7])); e.stub_addr(0x200C04, 'GetExitCodeThread', 'i', 'r', [('s', 'p'), ('s', 'o')], 1, fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<I', e.rs.choice([0, 1, 1, 259])))); e.wi(0x552D88, 1); return []
CASES = [case('Socket_Select', _sel), case('CStopwatch_Construct', _watch), case('CStopwatch_Start', _watch), case('CStopwatch_Stop', _watch), case('CStopwatch_GetSeconds', _watch),
    case('Controller_ShowUnplugged', _show, n=400), case('Controller_Update', _upd, n=600), case('CacheCopy_CheckDone', _done)]
