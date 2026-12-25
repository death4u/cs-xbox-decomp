#!/usr/bin/env python3
"""progress.py: decompiled functions (the `/* XXXXXX: Name ... */` headers in src/) against the game functions of the image."""
import re, os, csv, sys, collections
done = {}
for dp, dn, fns in os.walk('src'):
    for fn in fns:
        if fn.endswith('.c'):
            for m in re.finditer(r'/\* ([0-9A-F]{6}): (\w+)', open(os.path.join(dp, fn)).read()): done[m.group(1)] = (m.group(2), os.path.join(dp, fn))
# game code: .text up to the statically linked XAPI/CRT (0x1FE800), without the XACT engine linked into .text
def is_game(a): return 0x12000 <= a < 0x1FE800 and not (0x103800 <= a < 0x107900)
game = [r for r in csv.DictReader(open('ghidra/export/functions.tsv'), delimiter='\t') if is_game(int(r['addr'], 16))]
gb = sum(int(r['size']) for r in game); db = sum(int(r['size']) for r in game if r['addr'] in done)
with open('docs/progress.tsv', 'w') as w:
    w.write('addr\tname\tfile\n')
    for a in sorted(done): w.write('%s\t%s\t%s\n' % (a, done[a][0], done[a][1]))
print('decompiled %d of %d game functions (%d of %d bytes, %.2f%%)' % (len([r for r in game if r['addr'] in done]), len(game), db, gb, 100.0 * db / gb))
# addresses recorded in docs/fragments_c2.tsv are not separate functions (tails, labels, SEH funclets) or replaced library code
frag = set()
if os.path.exists('docs/fragments_c2.tsv'):
    for r in csv.DictReader(open('docs/fragments_c2.tsv'), delimiter='\t'): frag.add(r['address'].strip().upper().zfill(6))
fr = [r for r in game if r['addr'] not in done and r['addr'] in frag]
op = [r for r in game if r['addr'] not in done and r['addr'] not in frag]
print('accounted for (decompiled or recorded as fragment/library): %d of %d functions, %.2f%% of bytes; still open: %d (%d bytes)' % (
    len(game) - len(op), len(game), 100.0 * (gb - sum(int(r['size']) for r in op)) / gb, len(op), sum(int(r['size']) for r in op)))
# named stubs: functions the decompiled C calls by name that are in no header (not in Ghidra's list, so not counted
# above); read from port/gen/stubs.c (tools/gen_skeleton.py), game range only
if os.path.exists('port/gen/stubs.c'):
    ns = re.findall(r'__attribute__\(\(weak\)\) void (\w+)\(void\) \{ decomp_missing\(0x([0-9A-F]{6})\)', open('port/gen/stubs.c').read())
    tn = re.compile(r'^[a-z]+\d*o_')   # test thunk names (w18o_X, c2o_X, p4o_X): the test image's originals, not called by the Vita build's C
    # names defined through macros (STL template instantiations, GetClassPtr_*) are invisible to gen_skeleton's scan and
    # still get a weak stub; the linked Vita ELF tells: a symbol still weak ('W') there is the stub
    elf = 'port/vita/build/csx.elf'
    if os.path.exists(elf) and os.path.getmtime(elf) >= os.path.getmtime('port/gen/stubs.c'):
        import subprocess, collections
        weak = set(l.split()[-1] for l in subprocess.run([os.environ.get('VITASDK', '/home/claude/vitasdk') + '/bin/arm-vita-eabi-nm', elf], capture_output=True, text=True).stdout.split('\n') if ' W ' in l)
        ns = [(n, a) for n, a in ns if n in weak]
        src = 'weak in port/vita/build/csx.elf'
    else: src = 'port/gen/stubs.c; link the Vita build for the exact count'
    byad = {}
    for n, a in ns:
        if is_game(int(a, 16)): byad.setdefault(a, []).append(n)
    ng = sorted((a, ([n for n in v if not tn.match(n)] or v)[0]) for a, v in byad.items() if any(not tn.match(n) for n in v))
    ghid = set(r['addr'] for r in game)
    nfrag = [x for x in ng if x[0] in ghid]
    ng = [x for x in ng if x[0] not in ghid]
    nlog = [x for x in ng if re.match(r'log[A-Z]', x[1])]   # the qgl logging layer (gl_log 1 only): 07BEE0..
    ng = [x for x in ng if not re.match(r'log[A-Z]', x[1])]
    print('named stubs left in the qgl logging layer (log*, reached only with GL logging on): %d' % len(nlog))
    print('named stubs left in Ghidra\'s list but recorded as fragment/library (still stubs on the Vita, %s): %d%s' % (src, len(nfrag), (': ' + ' '.join('%s %s' % x for x in nfrag[:12]) + (' ...' if len(nfrag) > 12 else '')) if nfrag else ''))
    print('named stubs left (game range, not in Ghidra\'s list, %s, distinct addresses): %d%s' % (src, len(ng), (': ' + ' '.join('%s %s' % x for x in ng[:12]) + (' ...' if len(ng) > 12 else '')) if ng else ''))
    if os.path.exists('port/gen/relocs_stats.txt'):
        m = re.search(r'static ctor missing \(not decompiled\)\s+(\d+)', open('port/gen/relocs_stats.txt').read())
        print('static constructors not decompiled (port/gen/relocs_stats.txt): %s' % (m.group(1) if m else 0))
    if os.path.exists('port/gen/relocs.c'):
        gs = re.findall(r'__attribute__\(\(weak\)\) void (FUN_|RELOC_FN_)(\w+)\(void\) \{ decomp_missing\(0x([0-9A-F]{6})\)', open('port/gen/relocs.c').read())
        print('game functions only reached through data pointers, not decompiled (port/gen/relocs.c): %d' % len([1 for _, _, a in gs if is_game(int(a, 16))]))
else: print('named stubs: run tools/gen_skeleton.py first')
# ---- p2 (round 7): every stub of the game range (0x12000..0x1FE800, the XACT engine's range included: game classes
# such as SoundSystem have methods there) that the Vita build still contains and that something can reach.
#  - from code: a name the decompiled C calls (gen_skeleton's weak stub, still weak in the linked csx.elf);
#  - from data: a function pointer of the original's data image (port/gen/relocs.c's table) that resolves to a stub.
# Test-image thunk names (w18o_X ...) are not counted: only the test build calls them. The reachable-from-data ones are
# listed by kind from docs/fragments_c2.tsv (EH funclets, replaced library code, mid-function addresses).
if os.path.exists('port/gen/stubs.c') and os.path.exists('port/gen/relocs.c'):
    import subprocess
    st = open('port/gen/stubs.c').read(); rl = open('port/gen/relocs.c').read()
    defs = re.findall(r'(__attribute__\(\(weak\)\) )?void (\w+)\(void\) \{ decomp_missing\(0x([0-9A-F]{6})\)', st + rl)
    elf = 'port/vita/build/csx.elf'
    kind = {}
    if os.path.exists(elf):
        for l in subprocess.run([os.environ.get('VITASDK', '/home/claude/vitasdk') + '/bin/arm-vita-eabi-nm', elf], capture_output=True, text=True).stdout.split('\n'):
            p = l.split()
            if len(p) == 3: kind[p[2]] = p[1]
    inrel = set(re.findall(r'\{ 0x[0-9A-F]+, (\w+) \}', rl))
    called = set()
    for dp, dn, fns in os.walk('src'):
        if '/test' in dp: continue
        for fn in fns:
            if fn.endswith(('.c', '.h', '.inc')): called |= set(re.findall(r'\b\w+\b', open(os.path.join(dp, fn), errors='replace').read()))
    tn = re.compile(r'^[a-z]+\d*o_')
    frag_reason = {}
    if os.path.exists('docs/fragments_c2.tsv'):
        for r in csv.DictReader(open('docs/fragments_c2.tsv'), delimiter='\t'): frag_reason[int(r['address'].strip(), 16)] = r['reason']
    reach = {}
    for w, n, a in defs:
        a = int(a, 16)
        if not (0x12000 <= a < 0x1FE800) or tn.match(n): continue
        if w and kind.get(n, 'W') != 'W': continue          # a weak stub replaced by a definition at link time
        how = 'data' if n in inrel else 'code' if (w and n in called) else None
        if how: reach.setdefault(a, (n, how))
    # a data slot counts only if the port can reach the object holding it (tools/xdata_live_p2.py): a vtable or table
    # that only the original's replaced library code or its exception tables name is never read by the port
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from xdata_live_p2 import live, XLO
    is_live, obj_of, coderefs = live(rl)
    slots = collections.defaultdict(list)
    for off, n in re.findall(r'\{ 0x([0-9A-F]+), (\w+) \}', rl): slots[n].append(XLO + int(off, 16))
    dead = {}
    for a, (n, how) in list(reach.items()):
        if how == 'data' and not any(is_live(s) for s in slots[n]): dead[a] = reach.pop(a)
    print('stubs reachable from game code or data: %d (from code %d, from data %d)' % (len(reach), sum(1 for v in reach.values() if v[1] == 'code'), sum(1 for v in reach.values() if v[1] == 'data')))
    by = collections.defaultdict(list)
    for a, (n, how) in sorted(reach.items()): by[frag_reason.get(a, 'not recorded (a game function to decompile)')].append('%06X' % a)
    for why, l in sorted(by.items(), key=lambda x: -len(x[1])): print('    %3d  %s: %s' % (len(l), why, ' '.join(l[:12]) + (' ...' if len(l) > 12 else '')))
    print('stubs named only by data the port cannot reach (dead vtables / exception tables of replaced or unused code): %d' % len(dead))
    held = collections.defaultdict(list)
    for a, (n, how) in sorted(dead.items()):
        o = sorted({obj_of(s) for s in slots[n]})
        held[tuple(o)].append('%06X' % a)
    for o, l in sorted(held.items()):
        who = sorted({'%06X' % f for (b, e) in o for f in coderefs.get(b, [])})
        print('    %3d  in %s (named by the original code of %s): %s' % (len(l), ' '.join('%06X..%06X' % be for be in o), ' '.join(who) or 'nothing', ' '.join(l)))
