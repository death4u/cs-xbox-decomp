"""gl_tentity_c2.c: the list of transparent entities"""
from stud21lib import *
NUM, MAX, LIST = 0x551EEC, 0x551EF0, 0x551EF4
def _alloc(e): variadic(e, 'Con_Printf'); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(a[0] + 8) + e.rs.choice([0, 0, 1])); e.wu(LIST, e.r.choice([0, 0x7000])); return [e.r.choice([1, 7, 100])]
def pm(e):
    p = e.alloc(0x300); e.wu(0x552C34, p); e.wi(p + 0x240, 5)
    def tr(e, a): e.u.mem_write(a[0], struct.pack('<4i12f', 0, 0, 0, 0, e.rs.choice([1.0, .99, .9, 0.0, .97]), *[7.0] * 11) + struct.pack('<i', 9))
    e.stub('PM_PlayerTraceExt', lambda a: a[0], tr)
def _glow(e): cvars(e); pm(e); view(e); a = ent(e); k = e.r.choice([30, 200, 1000]); e.f(0x6E8770, *org(e, k)); return [a]
def lst(e, n, room=9):
    a = e.alloc(8 * (n + room)); e.wu(LIST, a); e.wi(NUM, n, n + room); d = sorted([e.r.uniform(0, 200000) for _ in range(n)], reverse=True); r = []
    for i in range(n): r.append(ent(e, e.r.randrange(1, 6))); e.wu(a + 8 * i, r[-1]); e.f(a + 8 * i + 4, d[i])
    return r
def _add(e): e.stub('Sys_Error'); view(e); lst(e, e.r.choice([0, 1, 2, 3, 4, 5, 9, 14])); e.wi(MAX, e.r.choice([100, 100, 100, 4])); a = ent(e, 3, e.r.choice([0, 0, 1, 3])); e.wi(a + CUR + 0x28, e.r.choice([4, 4, 2])); return [a]
def _app(e): r = _add(e); e.wi(0x551998, B(e, .1)); return r
def _draw(e):
    cvars(e); gl(e); pm(e); view(e); r = lst(e, e.r.choice([0, 1, 2, 4, 6])); variadic(e, 'Con_Printf'); e.wi(0x551998, B(e, .1)); e.wi(0x69DF9C, B(e)); e.wi(0x74A060, e.r.randrange(1000)); e.wi(0x371CF0, 8)
    if e.r.random() < .8: cvarf(e, 0x3772A8, 1.0)
    e.stub('CL_FxBlend', lambda a: e.rs.choice([0, -5, 1, 128, 255])); at = e.alloc(12); e.f(at, 5.0, 6.0, 7.0); e.stub('R_GetAttachmentPoint', at)
    for n in ('R_DrawSpriteModel', 'R_DrawAliasModel', 'R_DrawBrushModel'): e.stub(n)
    log = lambda e, a: e.log.append(('cur', [('i', e.ru(ENT)), ('f', i2f(e.ru(0x69DFA0))), ('i', e.ru(0x7D6D4C))]))
    s = e.alloc(12); e.wu(0x378C90, s); e.wu(s, 1, e.fn('StudioDrawModel', 'i', 'i', cb=log), e.fn('StudioDrawPlayer', 'i', 'ip', cb=log)); e.wu(0x7D6CFC, e.fn('HUD_DrawTransparentTriangles', cb=log) * B(e, .8)); e.stub('tri_GL_RenderMode', 0, log); return [B(e, .2)]
CASES = [case('AllocateTransObjects', _alloc, n=30), case('GlowBlend', _glow, n=600), case('AddTEntity', _add, n=600), case('AppendTEntity', _app, n=200), case('R_DrawTEntitiesOnList', _draw, n=400)]
