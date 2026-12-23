"""w11dbg.py TESTFILE ORIG [seed...]: runs one case of a w11 test on both sides and prints the differing output bytes"""
import sys, os, random, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../tools')
import difftest, importlib
t = importlib.import_module(sys.argv[1].replace('.py', ''))
m = difftest.Machine(os.path.dirname(os.path.abspath(__file__)) + '/../build/decomp.elf')
c = [c for c in t.CASES if c['orig'] == int(sys.argv[2], 16)][0]
rng = random.Random(1)
seeds = [rng.random() for _ in range(c.get('n', 200))]
for idx in [int(x) for x in sys.argv[3:]] or [0]:
    res = []
    for which in ('orig', 'new'):
        m.reset(); r = random.Random(seeds[idx]); args = c['args'](r, m.u)
        regs = None
        if which == 'orig' and 'orig_regs' in c:
            regs = {difftest.REG[k]: args[i] for k, i in c['orig_regs'].items()}
            args = [a for i, a in enumerate(args) if i not in c['orig_regs'].values()]
        eax = m.call(c['orig'] if which == 'orig' else m.sym[c['new']], args, regs)
        res.append((eax, [bytes(m.u.mem_read(a, n)) for a, n, k in c.get('out', [])]))
    print('case', idx, 'eax', hex(res[0][0]), hex(res[1][0]))
    for (a, n, k), x, y in zip(c.get('out', []), res[0][1], res[1][1]):
        d = [i for i in range(n) if x[i] != y[i]]
        if d: print(' %08X: %d bytes differ, first at +%X: %s / %s' % (a, len(d), d[0], x[d[0]:d[0]+16].hex(), y[d[0]:d[0]+16].hex()))
