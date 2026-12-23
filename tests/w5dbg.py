"""w5dbg.py TESTFILE INDEX [NCASES]: runs one case and prints the differing 4-byte words of its outputs"""
import sys, random, struct, importlib.util, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../tools')
import difftest
ROOT = difftest.ROOT
m = difftest.Machine(ROOT + '/build/decomp.elf')
spec = importlib.util.spec_from_file_location('t', ROOT + '/tests/' + sys.argv[1]); mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
c = mod.CASES[int(sys.argv[2])]; rng = random.Random(1); shown = 0
for i in range(c.get('n', 200)):
    seed = rng.random(); res = []
    for which in ('orig', 'new'):
        m.reset(); r = random.Random(seed); args = c['args'](r, m.u)
        addr = c['orig'] if which == 'orig' else m.sym[c['new']]; regs = None
        if which == 'orig' and 'orig_regs' in c:
            regs = {difftest.REG[k]: args[j] for k, j in c['orig_regs'].items()}
            args = [a for j, a in enumerate(args) if j not in c['orig_regs'].values()]
        eax = m.call(addr, args, regs)
        res.append((eax, [bytes(m.u.mem_read(a, n)) for a, n, k in c.get('out', [])]))
    (e1, o1), (e2, o2) = res
    diffs = []
    for (a, n, k), x, y in zip(c.get('out', []), o1, o2):
        for off in range(0, n, 4):
            if x[off:off+4] != y[off:off+4]:
                diffs.append('%08X: %s/%s (%g/%g)' % (a + off, x[off:off+4].hex(), y[off:off+4].hex(), *(struct.unpack('<f', (x[off:off+4]+b'\0'*4)[:4]) + struct.unpack('<f', (y[off:off+4]+b'\0'*4)[:4]))))
    if c.get('ret') and e1 != e2: diffs.append('eax %x/%x' % (e1, e2))
    if diffs:
        print('case', i, diffs[:12]); shown += 1
        if shown >= int(sys.argv[3] if len(sys.argv) > 3 else 3): break
