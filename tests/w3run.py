#!/usr/bin/env python3
"""w3run.py TESTFILE [name-substring] [n]: run cases like difftest, but print only the differing bytes (debugging)"""
import sys, os, random, struct, importlib.util
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../tools')
import __main__
import difftest
__main__.Machine = difftest.Machine
from difftest import *
def main():
    t = sys.argv[1]; sub = sys.argv[2] if len(sys.argv) > 2 else ''; n = int(sys.argv[3]) if len(sys.argv) > 3 else 30
    m = Machine(ROOT + '/build/decomp.elf')
    spec = importlib.util.spec_from_file_location('t', ROOT + '/tests/' + t); mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
    for c in mod.CASES:
        if sub not in c.get('name', c['new']): continue
        rng = random.Random(1); bad = 0
        for i in range(n):
            seed = rng.random(); res = []
            for which in ('orig', 'new'):
                m.reset(); r = random.Random(seed); args = c['args'](r, m.u)
                addr = c['orig'] if which == 'orig' else m.sym[c['new']]; regs = None
                if which == 'orig' and 'orig_regs' in c:
                    regs = {REG[k]: args[j] for k, j in c['orig_regs'].items()}
                    args = [a for j, a in enumerate(args) if j not in c['orig_regs'].values()]
                try: eax = m.call(addr, args, regs)
                except Exception as e: eax = 'EXC %s at %x' % (e, m.u.reg_read(UC_X86_REG_EIP)); print(which, eax)
                res.append((eax, [bytes(m.u.mem_read(a, k)) for a, k, _ in c.get('out', [])]))
            (e1, o1), (e2, o2) = res; msgs = []
            if c.get('ret') and e1 != e2: msgs.append('eax %s / %s' % (e1 if isinstance(e1, str) else hex(e1), e2 if isinstance(e2, str) else hex(e2)))
            for (a, k, kind), x, y in zip(c.get('out', []), o1, o2):
                for off in range(0, k, 4):
                    if x[off:off + 4] != y[off:off + 4]:
                        p, q = x[off:off + 4], y[off:off + 4]
                        msgs.append('%08X: %s / %s (%g / %g)' % (a + off, p.hex(), q.hex(), struct.unpack('<f', p.ljust(4, b'\0'))[0], struct.unpack('<f', q.ljust(4, b'\0'))[0]))
            if msgs:
                bad += 1
                if bad <= 3: print('  case %d:' % i, '\n    '.join(msgs[:20]))
        print('%06X %-36s %s' % (c['orig'], c.get('name', c['new']), 'ok' if not bad else '%d/%d bad' % (bad, n)))
if __name__ == '__main__': main()
