#!/usr/bin/env python3
"""w3trace.py CASE SEEDIDX [orig|new]: last executed addresses before the end/exception (debugging)"""
import sys, random
case, si = sys.argv[1], int(sys.argv[2]); which = sys.argv[3] if len(sys.argv) > 3 else 'orig'
sys.argv = ['x']; __file__ = '/home/claude/csdecomp-w3/tests/w3run.py'
exec(open(__file__).read().replace("if __name__ == '__main__': main()", ""))
sys.path.insert(0, '/home/claude/csdecomp-w3/tests'); import test_weapons_w3 as T, w3lib
from unicorn import UC_HOOK_CODE
m = Machine(ROOT + '/build/decomp.elf')
c = [c for c in T.CASES if c['new'] == case][0]
rng = random.Random(1)
for i in range(si + 1): seed = rng.random()
m.reset(); r = random.Random(seed); args = c['args'](r, m.u); tr = []
w3lib._hooks.append(m.u.hook_add(UC_HOOK_CODE, lambda uc, a, sz, ud: tr.append(a)))
regs = None
if which == 'orig' and c.get('orig_regs'):
    regs = {REG[k]: args[j] for k, j in c['orig_regs'].items()}; args = [x for j, x in enumerate(args) if j not in c['orig_regs'].values()]
try: m.call(c['orig'] if which == 'orig' else m.sym[c['new']], args, regs); print('ok')
except Exception as e: print(e)
t2 = [x for i, x in enumerate(tr) if i == 0 or tr[i - 1] != x]
print(' '.join('%x' % x for x in t2[-60:]))
