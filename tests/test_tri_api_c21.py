"""tri_api_c2.c: the triangle API, fog, shaders"""
from stud21lib import *
def _fog(e): gl(e); e.randomize(0x69DF80, 5, 0, 1); e.randomize(0x69DF64, 2, 0, 9); return []
def _fogp(e): return [e.r.uniform(0, 1), e.r.randrange(3)]
def _setfog(e): a = e.alloc(12); e.f(a, *[e.r.uniform(0, 255) for _ in range(3)]); return [a, e.r.uniform(0, 500), e.r.uniform(0, 5000), e.r.choice([0, 1, 1, 7])]
def _n(*f):
    def s(e): gl(e); return [x(e) for x in f]
    return s
R = lambda e: e.r.uniform(-500, 500)
U = lambda e: e.r.choice([0.0, 1.0, .5, e.r.random(), e.r.random(), e.r.random()])
V = lambda e: (lambda a: (e.f(a, *org(e)), a)[1])(e.alloc(12))
def _col(e): gl(e); e.wi(0x4DF168, e.r.choice([4, 4, 0, 5])); return [U(e) for _ in range(4)]
def _bright(e): gl(e); e.f(0x69DF6C, U(e), U(e)); e.f(0x69DF94, U(e), U(e)); return [U(e) * 2]
def _sprite(e):
    variadic(e, 'Con_Printf'); e.stub('GL_Bind'); m = e.alloc(0x188); n = e.r.randrange(1, 6); s = e.alloc(0x1C + 8 * n); e.wu(m + 0x184, s * B(e, .9)); e.wi(s + 0xC, n)
    for i in range(n): f = e.alloc(0x1C); e.wi(f + 0x18, 0x10000 * i + 77 + i); e.wu(s + 0x1C + 8 * i, B(e, .2), f * B(e, .85))
    return [m, e.r.randrange(-1, n + 2)]
def out(e, name, k=1): e.stub(name, k, lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', 1.5, -2.5, 3.5)))
def _w2s(e): out(e, 'ScreenTransform', B(e)); return [V(e), e.alloc(12)]
def _s2w(e): out(e, 'WorldTransform'); return [V(e), e.alloc(12)]
def _pvs(e): m = e.alloc(0x188); e.wu(m + 0xA4, e.alloc(64)); e.wu(0x778A68, m); e.stub('PVSNode', e.r.choice([0, 0x1234, 1])); return [V(e), V(e)]
def _light(e): e.stub('R_LightPoint', lambda a: a[1], lambda e, a: e.u.mem_write(a[1], struct.pack('<4I', *[e.rs.choice([0, 5, 255, 700, 0x80000001, 0xFFFFFFFF]) for _ in range(4)]))); return [V(e), e.alloc(12)]
def _shaders(e):
    e.stub('Sys_Error'); e.stub('D3DDevice_CreateVertexShader', lambda a: e.rs.choice([0, 0, 0, 1, -5]), lambda e, a: e.u.mem_write(a[2], struct.pack('<I', e.rs.randrange(1 << 31)))); e.stub('XMemAlloc', lambda a: e.alloc(a[0]) if e.rs.random() < .8 else 0); return []
def _vp(e): e.u.mem_write(0x316FE8, struct.pack('<I', 0x314B40)); e.u.mem_write(0x314B40 + 0xC60, struct.pack('<160f', *[e.r.uniform(-9, 9) for _ in range(160)])); return []
CASES = [case('R_RenderFog', _fog, n=20), case('tri_GL_FogParams', _fogp, n=20), case('tri_GL_Fog', _setfog), case('tri_GL_Begin', _n(lambda e: e.r.randrange(7)), n=30), case('tri_GL_End', _n(), n=3),
    case('tri_GL_TexCoord2f', _n(R, R), n=20), case('tri_GL_Vertex3fv', _n(V), n=20), case('tri_GL_Vertex3f', _n(R, R, R), n=20), case('tri_GL_Color4f', _col, n=400), case('tri_GL_Color4fRendermode', _n(U, U, U, U, lambda e: e.r.choice([4, 4, 0, 5]))),
    case('tri_GL_Color4ub', _n(*[lambda e: e.r.randrange(256)] * 4)), case('tri_GL_Brightness', _bright), case('tri_GL_RenderMode', _n(lambda e: e.r.randrange(-1, 8)), n=60), case('tri_GL_CullFace', _n(lambda e: e.r.randrange(3)), n=20),
    case('tri_SpriteTexture', _sprite), case('tri_GetMatrix', _n(lambda e: 0xBA6, lambda e: e.alloc(64)), n=5), case('tri_WorldToScreen', _w2s, n=20), case('tri_ScreenToWorld', _s2w, n=20), case('tri_BoxInPVS', _pvs, n=20),
    case('tri_LightAtPoint', _light), case('GL_CreateShaders', _shaders, n=40), case('GL_SaveViewProjection', _vp, n=40)]
