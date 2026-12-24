#!/usr/bin/env python3
# proto_check.py (p1): functions declared with the same number of parameters but different kinds (P pointer, I integer,
# F floating) in different files: swapped or mistyped arguments that the Vita build (-w, one header per module) does not
# report.  Found Cmd_ExecuteString (c2 headers had text, src).  HANDLE/int and void*/int differences are harmless on
# 32-bit; float/int and swapped positions are not.
import re, os, collections
decl = collections.defaultdict(set)
rx = re.compile(r'^[ \t]*(?:static\s+inline\s+|extern\s+)?[A-Za-z_][\w \*]*?[\s\*](\w+)\s*\(([^;{)]*(?:\([^)]*\)[^;{)]*)*)\)\s*(;|\{)', re.M)
for dp, dn, fs in os.walk('src'):
    if '/test' in dp: continue
    for f in fs:
        if not f.endswith(('.c', '.h')): continue
        txt = open(os.path.join(dp, f), errors='replace').read()
        txt = re.sub(r'/\*.*?\*/', '', txt, flags=re.S)
        for m in rx.finditer(txt):
            name, params = m.group(1), m.group(2)
            if name in ('if', 'while', 'for', 'switch', 'return', 'sizeof'): continue
            if '(' in params: continue
            ps = [p.strip() for p in params.split(',')] if params.strip() not in ('', 'void') else []
            if any('...' in p for p in ps): continue
            if any(len(re.findall(r'[A-Za-z_]\w*', p)) < 2 and '*' not in p for p in ps): continue
            if any(re.search(r'["\'\-+&]|->|\.', p) for p in ps): continue
            kinds = tuple('P' if ('*' in p or '[' in p) else ('F' if re.search(r'\b(float|double|xreal|vec_t)\b', p) else 'I') for p in ps)
            decl[name].add((kinds, os.path.join(dp, f)))
for name, s in sorted(decl.items()):
    ks = {k for k, _ in s}
    if len(ks) > 1:
        lens = {len(k) for k in ks}
        if len(lens) == 1:   # same count, different kinds: swapped or retyped arguments
            print(name, '; '.join(f'{"".join(k)}@{f}' for k, f in sorted(s)))
