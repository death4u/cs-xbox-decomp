#!/usr/bin/env python3
"""progress.py: decompiled functions (the `/* XXXXXX: Name ... */` headers in src/) against the game functions of the image."""
import re, os, csv
done = {}
for dp, dn, fns in os.walk('src'):
    for fn in fns:
        if fn.endswith('.c'):
            for m in re.finditer(r'/\* ([0-9A-F]{6}): (\w+)', open(os.path.join(dp, fn)).read()): done[m.group(1)] = (m.group(2), os.path.join(dp, fn))
game = [r for r in csv.DictReader(open('ghidra/export/functions.tsv'), delimiter='\t') if 0x12000 <= int(r['addr'], 16) < 0x240220]
gb = sum(int(r['size']) for r in game); db = sum(int(r['size']) for r in game if r['addr'] in done)
with open('docs/progress.tsv', 'w') as w:
    w.write('addr\tname\tfile\n')
    for a in sorted(done): w.write('%s\t%s\t%s\n' % (a, done[a][0], done[a][1]))
c2 = [r for r in game if 0x100000 <= int(r['addr'], 16) < 0x1A0000]
print('chat2 range: %d of %d functions (%d of %d bytes, %.2f%%)' % (len([r for r in c2 if r['addr'] in done]), len(c2), sum(int(r['size']) for r in c2 if r['addr'] in done), sum(int(r['size']) for r in c2), 100.0 * sum(int(r['size']) for r in c2 if r['addr'] in done) / sum(int(r['size']) for r in c2)))
print('decompiled %d of %d game functions (%d of %d bytes, %.2f%%)' % (len([a for a in done if 0x12000 <= int(a, 16) < 0x240220]), len(game), db, gb, 100.0 * db / gb))
