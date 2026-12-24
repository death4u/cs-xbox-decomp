#!/usr/bin/env python3
"""real_geom_table.py (p4): the per-function table of the real-data geometry sweep (test_geom_real_p4,
test_pmove_real_p4, test_svmove_real_p4, test_nav_real_p3 query_sides, test_studiohull_real_p4) from tools/real_maps.py's
logs in /home/claude/real_maps: cases and differences summed over the maps, instructions per call (original / C,
averaged over the maps)."""
import os, re, collections
LOGS = '/home/claude/real_maps'
PAT = re.compile(r'^\s+(\S+(?: \(frustum \d+\))?)\s+(\d+) (?:cases|points)\s+(\d+) differ\s+insns/call orig\s+([\d.]+)\s+C\s+([\d.]+)')
def main():
    agg = collections.OrderedDict()
    for f in sorted(os.listdir(LOGS)):
        if not f.endswith('.log'): continue
        for l in open(os.path.join(LOGS, f)):
            g = PAT.match(l)
            if not g: continue
            name = re.sub(r' \(frustum \d+\)', '', g.group(1))
            a = agg.setdefault(name, dict(maps=set(), n=0, bad=0, o=[], c=[]))
            a['maps'].add(f[:-4]); a['n'] += int(g.group(2)); a['bad'] += int(g.group(3)); a['o'].append(float(g.group(4))); a['c'].append(float(g.group(5)))
    print('| function | maps | cases | differ | insns/call original | C |')
    print('|---|---|---|---|---|---|')
    for k, a in agg.items():
        print('| %s | %d | %d | %d | %.0f | %.0f |' % (k, len(a['maps']), a['n'], a['bad'], sum(a['o']) / len(a['o']), sum(a['c']) / len(a['c'])))
if __name__ == '__main__': main()
