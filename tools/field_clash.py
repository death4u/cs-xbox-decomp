import re,collections
F=collections.defaultdict(list);cur=None;import glob
V=collections.defaultdict(set)
for f in sorted(glob.glob('src/dlls/fields_c2*.txt')):
    for l in open(f):
        l=l.split('#')[0].rstrip()
        m=re.match(r'class (\w+)',l)
        if m:cur=m[1];continue
        if l.startswith('virtual'):
            p=l.split();V[(p[1],p[2])].add((f[-7:-4],' '.join(p[3:])));continue
        m=re.match(r'\s+0x([0-9A-Fa-f]+)\s+(.+?);?$',l)
        if m:
            n=re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$',m[2])
            F[(cur,n[1] if n else m[2])].append((f[-7:-4],int(m[1],16),re.sub(r'\s+',' ',m[2])))
for k,v in F.items():
    if len({x[1:] for x in v})>1:print(k,[(a,hex(b),c) for a,b,c in v])
for k,v in V.items():
    if len({x[1] for x in v})>1:print(k,v)
