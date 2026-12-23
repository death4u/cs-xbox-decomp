from clc23 import *
SNIPER, ANGLES, ZOOM = 0x552C28, 0x543A50, 0x543A68
def demoapi(e): x = e.alloc(0x20); e.wi(0x54323C, x); clput(e, x, {3: 'demo.WriteBuffer v ip'}, 0x1F8)
def _w(e):
    cl(e); demoapi(e); n = e.r.choice([4, 28, 29, 31, 3, 0, 1000]); b = e.alloc(1024); rbytes(e, b, 1024); dst = e.alloc(1024)
    def keep(e, a): e.w(dst, e.rd(a[1], a[0]))
    clset(e, 'demo.WriteBuffer', fn=keep); return [e.r.randrange(3), n, b]
def _r(e):
    cl(e); b = e.alloc(64); e.wi(b, e.r.choice([0, 0, 1, 2, -1])); e.wi(b + 4, e.r.choice([0, 1, 7]), e.r.randrange(100)); e.f(b + 12, *vec(e), *vec(e))
    e.wi(SNIPER, 5, 6); e.f(ANGLES, 1, 2, 3, 4, 5, 6, 7); return [36, b]
CASES = [case('ClientDemo_WriteBuffer', _w, n=60), case('Demo_ReadBuffer', _r, n=80)]
size(a19EB20=0x72)
