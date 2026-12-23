"""agent w42: GL_Set2D, GL_Finish2D"""
from w3lib import Stubs, logout, wr
from w22env import qgl
Q = ['glViewport', 'glMatrixMode', 'glPushMatrix', 'glLoadIdentity', 'glOrtho', 'glDisable', 'glEnable', 'glAlphaFunc', 'glColor4f', 'glPopMatrix']
def _2d(r, u):
    s = Stubs(u); qgl(s, u, Q)
    wr(u, 0x6CE528, 'i', r.randrange(-10, 100)); wr(u, 0x6CE27C, 'i', r.randrange(-10, 100))
    wr(u, 0x6CE3C8, 'i', r.choice([640, 960, 1])); wr(u, 0x6CE274, 'i', r.choice([480, 544, 0]))
    return []
CASES = [dict(orig=0x058F70, new='GL_Set2D', args=_2d, out=[logout(0x14)], n=20),
         dict(orig=0x059060, new='GL_Finish2D', args=_2d, out=[logout(0x10)], n=5)]
