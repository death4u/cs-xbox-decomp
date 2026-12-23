#!/usr/bin/env python3
"""progress.py: decompiled functions (the `/* XXXXXX: Name ... */` headers in src/) against the game functions of the image."""
import re, os, csv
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
