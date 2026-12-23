"""helpers of the tests of the studio renderer, the transparent entities and the triangle API: OpenGL stubs, entities, models"""
from sv21lib import *
QGL = '''6A88C0 PushMatrix -|6A8CA8 PopMatrix -|6A8990 End -|6A8C6C Begin i|6A8534 ShadeModel i|6A8898 DepthMask i|6A8BF0 CullFace i|6A8B54 Hint ii|6A8800 Fogi ii|6A8E24 Fogf if|6A8BA4 AlphaFunc if
6A863C Fogfv iq|6A8F08 GetFloatv ip|6A85F0 Vertex3f fff|6A86C4 Vertex3fv v|6A8870 TexCoord2f ff|6A8670 Color4ub bbbb|6A8608 TexEnvf iif|6A8B24 TexEnvi iii|6A89E8 Enable i|6A862C Disable i
6A86D8 BlendFunc ii|6A8AA0 BindTexture ii|6A8DE0 Color4f ffff'''.replace('\n', '|')
ENT, FRAME, CUR = 0x6E7FA4, 0x1B60, 0x1FE
def gl(e):
    for l in QGL.split('|'):
        a, n, t = l.split(); e.wu(int(a, 16), e.fn('qgl' + n, 'v', '' if t == '-' else t.replace('q', 'p'), 'r'))
    e.stub('GL_SelectTexture'); e.wi(0x377630, B(e, .4))
def cvars(e, **kw):
    for a, vals in ((0x3772A8, (1, 1, 1, 0, 2, 3, 4)), (0x377398, (0, 1)), (0x3772E4, (0, 0, 1, 2, 3)), (0x377258, (0, 1)), (0x372948, (0, 0, 1)), (0x37744C, (0, 1)), (0x377DC0, (0, 0, 1)), (0x37B0F4, (0, 0, 1))): cvarf(e, a, e.r.choice(vals))
def org(e, k=200): return [e.r.uniform(-k, k) for _ in range(3)]
def view(e):
    for a in (0x6E7FD0, 0x6E7FE0, 0x6E7AC0, 0x6E8890): e.f(a, *org(e))
def model(e, t=None):
    m = e.alloc(0x188); e.w(m, b'models/x%d.mdl\0' % e.r.randrange(9)); e.wi(m + 0x44, e.r.randrange(4) if t is None else t); e.f(m + 0x54, *[-abs(x) for x in org(e, 60)], *[abs(x) for x in org(e, 60)]); return m
def ent(e, i=1, t=None):
    """cl_entity_t"""
    a = e.alloc(0x74C); c = a + CUR; e.wi(a, i, B(e, .3)); e.randomize(a + 0x300, 0x20 * 8 + 0x40); e.f(a + 0x6C0, *org(e), *org(e)); e.f(a + 0x6D8, *org(e), *org(e), *org(e), *org(e)); e.wu(a + 0x70C, model(e, t)); e.wi(a + 0x708, 1)
    e.b(c + 5, e.r.randrange(4)); e.b(c + 7, e.r.choice([0, 100, 255])); e.b(c + 8, e.r.choice([0, 12, 12, 5])); e.h(c + 0x12, e.r.choice([0, 0, 1, 2, 5]), e.r.choice([0, 2, 3]), e.r.randrange(1, 5)); e.f(c + 0x20, e.r.uniform(0, 9), 1.0)
    e.wi(c + 0x28, e.r.randrange(6), e.r.choice([0, 0, 14, 19])); e.f(c + 0x30, e.r.uniform(0, 50), e.r.choice([1.0, .5, 2.0])); e.wi(c + 0x38, e.r.randrange(6)); e.f(c + 0x44, *org(e), *org(e)); return a
