#!/usr/bin/env python3
"""name_by_strings.py: name image functions from the string literals they use, by finding the function in the
reference sources (HLSDK, ReGameDLL, Xash3D) that contains the same literals.  Writes docs/names_strings.tsv:
addr, name, source file, matched strings, score."""
import re, os, sys, collections
REF = '/home/claude/tools'
roots = {'hlsdk': REF + '/hlsdk', 'regamedll': REF + '/regamedll', 'xash3d': REF + '/xash3d'}
lit_re = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
fn_re = re.compile(r'^(?:[A-Za-z_][\w\s\*&:<>,]*?[\s\*&])?([A-Za-z_][\w:~]*)\s*\(([^;{]*)\)\s*(?:const\s*)?(?:\{|$)')
def unescape(s): return s.encode('latin1', 'replace').decode('unicode_escape', 'replace') if '\\' in s else s
index = collections.defaultdict(set)   # literal -> {(func, file)}
for tag, root in roots.items():
    for dp, dn, fns in os.walk(root):
        if '/.git' in dp: continue
        for fn in fns:
            if not fn.endswith(('.c', '.cpp', '.h')): continue
            p = os.path.join(dp, fn)
            try: lines = open(p, errors='replace').read().split('\n')
            except Exception: continue
            cur = None; depth = 0
            for ln in lines:
                if depth == 0:
                    m = fn_re.match(ln)
                    if m and m.group(1) not in ('if', 'while', 'for', 'switch', 'return', 'sizeof'): cur = m.group(1)
                depth += ln.count('{') - ln.count('}')
                if depth < 0: depth = 0
                if cur and depth > 0:
                    for s in lit_re.findall(ln):
                        s = unescape(s)
                        if len(s) >= 6: index[s].add((cur, tag + '/' + os.path.relpath(p, root)))
                if depth == 0 and '}' in ln: cur = None
img = collections.defaultdict(list)
for l in open('ghidra/strings.tsv', errors='replace'):
    p_ = l.rstrip('\n').split('\t', 2)
    if len(p_) < 3: continue
    a, sa, s = p_
    img[a].append(s.replace('\\n', '\n').replace('\\t', '\t'))
out = []
for a, ss in img.items():
    votes = collections.Counter(); hits = collections.defaultdict(list)
    for s in set(ss):
        c = index.get(s)
        if not c or len(c) > 6: continue
        w = 1.0 / len(c)
        for k in c: votes[k] += w; hits[k].append(s)
    if not votes: continue
    (name, f), sc = votes.most_common(1)[0]
    out.append((a, name, f, len(hits[(name, f)]), sc, '|'.join(hits[(name, f)])[:120].replace('\n', '\\n').replace('\t', ' ')))
out.sort()
with open('docs/names_strings.tsv', 'w') as w:
    w.write('addr\tname\tsource\tmatched\tscore\tstrings\n')
    for r in out: w.write('%s\t%s\t%s\t%d\t%.2f\t%s\n' % r)
print('functions with strings: %d, named: %d' % (len(img), len(out)))
