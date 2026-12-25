"""xdata_live_p2.py (p2, round 7): which parts of the original's data image (xdata, 3210C0..807FE0) the port can reach.

The Vita build carries the original data image whole (port/gen/xdata.S) and patches its pointers at start-up
(port/gen/relocs.c). A function pointer in it that resolves to a stub matters only if the object holding it can be
reached by the port's code. This splits xdata into objects and computes the reachable ones:
  - object boundaries: every xdata address the original code names (an immediate or displacement of an instruction of a
    function in ghidra/export/functions.tsv, disassembled with capstone), every target of a relocated data pointer
    (reloc_data), every C symbol in xdata (xdata.S) and every XD(0x...) address in the sources;
    an object runs from one boundary to the next;
  - roots: the objects of the C symbols and XD() addresses (only the port's own code and generated start-up code use
    them; test sources are skipped);
  - closure: a relocated data pointer inside a reachable object makes its target's object reachable.
The original code's references are boundaries but not roots: the port runs C, which names data by symbol or XD().
live(rl_text) -> (reachable(slot_va) -> bool, object_of(slot_va) -> (start, end), code_refs: target -> [function addrs])
The disassembly is cached in build/xdata_coderefs_p2.json (keyed on the image's and functions.tsv's sizes and mtimes)."""
import os, re, json, bisect, struct
XLO, XHI = 0x3210C0, 0x807FE0
IB = 0xFFF8
def _code_refs():
    img = 'ref/cs_image.bin'; ft = 'ghidra/export/functions.tsv'; cache = 'build/xdata_coderefs_p2.json'
    key = '%d-%d-%d-%d' % (os.path.getsize(img), os.path.getmtime(img), os.path.getsize(ft), os.path.getmtime(ft))
    if os.path.exists(cache):
        try:
            c = json.load(open(cache))
            if c.get('key') == key: return {int(k): v for k, v in c['refs'].items()}
        except Exception: pass
    import capstone, csv
    from capstone import x86_const as X
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
    d = open(img, 'rb').read(); refs = {}
    for r in csv.DictReader(open(ft), delimiter='\t'):
        a = int(r['addr'], 16); n = int(r['size'])
        for ins in md.disasm(d[a - IB:a - IB + n], a):
            for op in ins.operands:
                v = op.imm if op.type == X.X86_OP_IMM else op.mem.disp if op.type == X.X86_OP_MEM else None
                if v is None: continue
                v &= 0xFFFFFFFF
                if XLO <= v < XHI: refs.setdefault(v, set()).add(a)
    refs = {k: sorted(v) for k, v in refs.items()}
    os.makedirs('build', exist_ok=True)
    json.dump({'key': key, 'refs': {str(k): v for k, v in refs.items()}}, open(cache, 'w'))
    return refs
def live(rl):
    d = open('ref/cs_image.bin', 'rb').read()
    i = rl.index('reloc_data['); body = rl[i:rl.index('};', i)]
    rdata = [int(x, 16) + XLO for x in re.findall(r'0x([0-9A-Fa-f]+)', body.split('=', 1)[1])]
    rtarget = {s: struct.unpack_from('<I', d, s - IB)[0] for s in rdata}
    roots = set()
    xs = open('port/gen/xdata.S').read()
    roots |= {XLO + int(o, 16) for o in re.findall(r'\.set \w+, xdata_start \+ 0x([0-9A-Fa-f]+)', xs)}
    for top in ('src', 'port'):
        for dp, dn, fns in os.walk(top):
            if '/test' in dp: continue
            for fn in fns:
                if fn.endswith(('.c', '.h', '.inc', '.S')):
                    roots |= {int(v, 16) for v in re.findall(r'\bXD\(0x([0-9A-Fa-f]+)', open(os.path.join(dp, fn), errors='replace').read())}
    roots = {r for r in roots if XLO <= r < XHI}
    code = _code_refs()
    bounds = sorted(set(code) | {t for t in rtarget.values() if XLO <= t < XHI} | roots | {XLO, XHI})
    def obj(va):
        k = bisect.bisect_right(bounds, va) - 1
        return k
    alive = set(); todo = [obj(r) for r in roots]
    by_obj = {}
    for s, t in rtarget.items():
        if XLO <= t < XHI: by_obj.setdefault(obj(s), []).append(t)
    while todo:
        k = todo.pop()
        if k in alive: continue
        alive.add(k)
        for t in by_obj.get(k, ()): todo.append(obj(t))
    return (lambda va: obj(va) in alive), (lambda va: (bounds[obj(va)], bounds[obj(va) + 1])), code
