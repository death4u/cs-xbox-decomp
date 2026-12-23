import sys,random,struct
case=sys.argv[1]; seedi=int(sys.argv[2]); nrec=int(sys.argv[3]) if len(sys.argv)>3 else 12
sys.argv=['x']
__file__='/home/claude/csdecomp-w3/tests/w3run.py'; src=open('w3run.py').read().replace("if __name__ == '__main__': main()","")
exec(src)
m = Machine(ROOT + '/build/decomp.elf')
sys.path.insert(0,'/home/claude/csdecomp-w3/tests'); import test_weapons_w3 as T
from w3lib import *
c=[c for c in T.CASES if c['new']==case][0]
rng=random.Random(1)
for i in range(seedi+1): seed=rng.random()
for which in ('orig','new'):
    m.reset(); r=random.Random(seed); args=c['args'](r,m.u)
    regs=None; a=args
    if which=='orig' and c.get('orig_regs'):
        regs={REG[k]:args[j] for k,j in c['orig_regs'].items()}; a=[x for j,x in enumerate(args) if j not in c['orig_regs'].values()]
    m.call(c['orig'] if which=='orig' else m.sym[c['new']], a, regs)
    d=bytes(m.u.mem_read(LOG,4+0x80*nrec))
    print(which, struct.unpack('<I',d[:4])[0])
    for i in range(min(nrec,struct.unpack('<I',d[:4])[0])):
        rec=d[4+0x80*i:4+0x80*i+0x80].rstrip(b'\0'); print('  ', ' '.join(rec[j:j+4].hex() for j in range(0,len(rec),4)))
