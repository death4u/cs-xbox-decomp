#!/usr/bin/env python3
"""call_args.py: do the decompiled C calls pass their arguments in the original's order? (a review aid)

For every decompiled function (a `/* XXXXXX: Name` header in src/) this lists the calls the original code makes to
functions that have a C name, and, for each, the argument words the original pushes (and the registers it loads, for
callees with a register-argument list in tests/*thunks*.py or src/test/sigs_c2*.txt) next to the C calls of the same
callee in the C body.  Constants are compared mechanically: an immediate, a string (the pushed address of a string in
the image) or a float (its bits) that the original passes at argument i and the C passes at argument j != i, with no
C call of that callee passing it at i, is flagged.  Those are the swapped-same-kind arguments that proto_check (types)
and the difftests (stubbed callees) cannot see.
usage: call_args.py [--all] [NAME ...]   (--all lists every call, not only the flagged ones)"""
import os, re, sys, glob, struct, collections
import capstone
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMGB = 0xFFF8
img = open(ROOT + '/ref/cs_image.bin', 'rb').read()
ARGS = sys.argv[1:]

def cstr(va):
    o = va - IMGB
    if not (0 <= o < len(img)): return None
    e = img.find(b'\0', o, o + 512)
    if e < 0: return None
    s = img[o:e]
    return s.decode('latin1') if s and all(32 <= c < 127 or c in (9, 10) for c in s) else None

# ---- names: address -> C name (decompiled), and the C bodies
done, body = {}, {}
for dp, dn, fs in os.walk(ROOT + '/src'):
    if '/src/test' in dp + '/': continue
    for f in fs:
        if not f.endswith('.c'): continue
        p = os.path.join(dp, f)
        t = open(p, errors='replace').read()
        for m in re.finditer(r'/\* ([0-9A-F]{6}): (\w+)', t):
            a, n = int(m.group(1), 16), m.group(2)
            done.setdefault(a, n)
            # the body: the first `{` after the header up to its matching `}`
            i = t.find('{', m.end())
            if i < 0: continue
            j, d = i, 0
            while j < len(t):
                if t[j] == '{': d += 1
                elif t[j] == '}':
                    d -= 1
                    if d == 0: break
                j += 1
            body.setdefault(a, (os.path.relpath(p, ROOT), t.count('\n', 0, m.start()) + 1, t[i:j + 1]))
names = dict((a, n) for a, n in done.items())
for f in glob.glob(ROOT + '/tests/*thunks*.py'):
    for m in re.finditer(r"\(\s*'(\w+)'\s*,\s*0x([0-9A-Fa-f]+)", open(f).read()): names.setdefault(int(m.group(2), 16), m.group(1))
# register lists: name -> ['s', 'ecx', ...] in C order
locs = {}
for f in glob.glob(ROOT + '/tests/*thunks*.py'):
    for m in re.finditer(r"\(\s*'(\w+)'\s*,\s*0x([0-9A-Fa-f]+)\s*,\s*(\[[^\]]*\](?:\s*[+*]\s*(?:\[[^\]]*\]|\d+))*)", open(f).read()):
        try: locs.setdefault(m.group(1), eval(m.group(3), {}))
        except Exception: pass
for f in glob.glob(ROOT + '/src/test/sigs_c2*.txt'):
    for l in open(f):
        p = l.split('#')[0].split()
        if len(p) >= 4 and re.fullmatch(r'[0-9A-Fa-f]{6}', p[0]):
            names.setdefault(int(p[0], 16), p[1])
            ls = []
            for a in p[4:]:
                if a == '...': continue
                r, k = a.split(':')[:2]
                ls += [r] * (2 if k == 'd' else 1)
            locs.setdefault(p[1], ls)
sizes = {}
for l in open(ROOT + '/ghidra/export/functions.tsv'):
    p = l.split('\t')
    if p[0] != 'addr': sizes[int(p[0], 16)] = int(p[1])

# ---- C side
MACROS = {}
for dp, dn, fs in os.walk(ROOT + '/src'):
    if '/src/test' in dp + '/': continue
    for f in fs:
        if f.endswith(('.h', '.c')):
            for m in re.finditer(r'^\s*#\s*define\s+(\w+)\s+\(?\s*(-?[0-9][0-9a-fA-FxX.]*[fFuUlL]*)\s*\)?\s*(?:/[*/].*)?$', open(os.path.join(dp, f), errors='replace').read(), re.M):
                MACROS.setdefault(m.group(1), set()).add(m.group(2))
            for m in re.finditer(r'\benum\s*\w*\s*\{([^}]*)\}', open(os.path.join(dp, f), errors='replace').read()):
                v = -1
                for item in m.group(1).split(','):
                    item = re.sub(r'/\*.*?\*/', '', item, flags=re.S).strip()
                    mm = re.fullmatch(r'(\w+)\s*(?:=\s*(-?(?:0[xX][0-9a-fA-F]+|\d+)))?', item)
                    if not mm: break
                    v = int(mm.group(2), 0) if mm.group(2) else v + 1
                    MACROS.setdefault(mm.group(1), set()).add(str(v))
def split_args(s):
    out, d, cur, q = [], 0, '', None
    i = 0
    while i < len(s):
        c = s[i]
        if q:
            cur += c
            if c == '\\': cur += s[i + 1]; i += 1
            elif c == q: q = None
        elif c in '"\'': q = c; cur += c
        elif c in '([{': d += 1; cur += c
        elif c in ')]}': d -= 1; cur += c
        elif c == ',' and d == 0: out.append(cur.strip()); cur = ''
        else: cur += c
        i += 1
    if cur.strip(): out.append(cur.strip())
    return out
def c_calls(text, name):
    res = []
    for m in re.finditer(r'\b%s\s*\(' % re.escape(name), text):
        i, d = m.end() - 1, 0
        for j in range(i, len(text)):
            if text[j] == '(': d += 1
            elif text[j] == ')':
                d -= 1
                if d == 0: res.append(split_args(text[i + 1:j])); break
    return res
def c_const(e):
    """the 32-bit word (or string) a C argument expression is, None when it is not a constant"""
    e = e.strip()
    while e.startswith('(') and e.endswith(')') and e.count('(') == 1: e = e[1:-1].strip()
    e = re.sub(r'^\((?:const )?\w+\s*\**\)\s*', '', e)
    m = re.fullmatch(r'"((?:[^"\\]|\\.)*)"', e)
    if m: return ('s', bytes(m.group(1), 'latin1').decode('unicode_escape'))
    if e in MACROS and len(MACROS[e]) == 1: e = next(iter(MACROS[e]))     # a numeric #define / enum with one value
    if e in ('NULL', 'FALSE', 'false'): return ('i', 0)
    if e in ('TRUE', 'true'): return ('i', 1)
    m = re.fullmatch(r'(-?)(0[xX][0-9a-fA-F]+|\d+)[uUlL]*', e)
    if m:
        g = m.group(2); v = int(g, 16) if g[:2] in ('0x', '0X') else int(g, 8) if len(g) > 1 and g[0] == '0' else int(g)
        return ('i', (-v if m.group(1) else v) & 0xFFFFFFFF)
    m = re.fullmatch(r'(-?\d+\.\d*(?:[eE][-+]?\d+)?|-?\d*\.\d+(?:[eE][-+]?\d+)?)[fF]?', e)
    if m: return ('f', struct.unpack('<I', struct.pack('<f', float(m.group(1))))[0])
    m = re.fullmatch(r"'(\\?.)'", e)
    if m: return ('i', ord(bytes(m.group(1), 'latin1').decode('unicode_escape')))
    return None

# ---- original side
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
REGS = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
def orig_calls(a):
    """[(callee address, [stack words: ('imm', v) | ('reg', r) | ('mem', text)], {reg: source})]"""
    n = sizes.get(a)
    if not n: return []
    res, pushes, regs = [], [], {}
    for i in md.disasm(img[a - IMGB:a - IMGB + n], a):
        mn, op = i.mnemonic, i.op_str
        if mn == 'push':
            pushes.append(('imm', int(op, 16) & 0xFFFFFFFF) if re.fullmatch(r'0x[0-9a-f]+|\d+', op) else (('reg', op) if op in REGS else ('mem', op)))
        elif mn == 'call':
            m = re.fullmatch(r'0x([0-9a-f]+)', op)
            if m: res.append((int(m.group(1), 16), list(reversed(pushes)), dict(regs)))
            pushes, regs = [], {}
        elif mn in ('mov', 'lea') and op.split(',')[0] in REGS:
            dst, src = op.split(', ', 1)
            regs[dst] = ('imm', int(src, 16) & 0xFFFFFFFF) if mn == 'mov' and re.fullmatch(r'0x[0-9a-f]+|\d+', src) else ('src', mn + ' ' + src)
        elif mn == 'xor' and len(set(op.split(', '))) == 1 and op.split(', ')[0] in REGS:
            regs[op.split(', ')[0]] = ('imm', 0)
        elif mn.startswith('add') and op.startswith('esp'):
            pass
    return res

def word_matches(c, w):
    """does the C constant c equal the original word w (an immediate, a string address, float bits)?"""
    if w is None or w[0] != 'imm': return False
    v = w[1]
    if c[0] == 's': return cstr(v) == c[1]
    return c[1] == v

compared = [0]
def main():
    sel = [a for a in ARGS if not a.startswith('--')]
    flagged = 0; total = 0; global compared
    for a in sorted(body):
        caller = done[a]
        if sel and caller not in sel: continue
        where, line, text = body[a]
        oc = collections.defaultdict(list)
        for t, stack, regs in orig_calls(a):
            n = names.get(t)
            if n: oc[n].append((stack, regs))
        for callee, calls in oc.items():
            cc = c_calls(text, callee)
            if not cc: continue
            ncc = len(cc)
            loc = locs.get(callee)
            for stack, regs in calls:
                total += 1
                # the original's argument words in C order
                if loc:
                    words, si = [], 0
                    for r in loc:
                        if r == 's': words.append(stack[si] if si < len(stack) else None); si += 1
                        else: words.append(regs.get(r))
                else:
                    words = stack
                # only calls whose every stack word the original pushed (floats stored with fstp / mov [esp+n] shift the pushes)
                if loc: nstack = loc.count('s')
                else: nstack = len(words)
                same = [c for c in cc if len(c) == len(words)] if all(w is not None and w[0] != 'src' for w in words) and len(stack) >= nstack else []     # argument i = word i only without 64-bit / struct arguments
                consts = [(i, w) for i, w in enumerate(words) if w is not None and w[0] == 'imm'] if same else []
                if same: compared[0] += 1
                bad = []
                for i, w in consts:
                    at_i = [c for c in cc if i < len(c) and c_const(c[i]) is not None and word_matches(c_const(c[i]), w)]
                    if at_i: continue
                    elsewhere = [(j, c) for c in same for j, e in enumerate(c) if j != i and c_const(e) is not None and word_matches(c_const(e), w)
                                 and not (w[1] in (0, 1) and c_const(e)[0] == 'i')]      # 0 / 1 are everywhere: only strings, floats and other numbers count
                    if elsewhere and all(not (i < len(c) and c_const(c[i]) is not None and word_matches(c_const(c[i]), w)) for c in cc):
                        bad.append((i, w, elsewhere[0][0]))
                if bad or '--all' in ARGS:
                    flagged += bool(bad)
                    desc = ', '.join(('"%s"' % cstr(w[1]) if cstr(w[1]) else hex(w[1])) if w and w[0] == 'imm' else (w[1] if w else '?') for w in words)
                    print('%s %s:%d %s -> %s: original (%s)' % ('FLAG' if bad else '    ', where, line, caller, callee, desc))
                    for c in cc: print('        C %s(%s)' % (callee, ', '.join(c)))
                    for i, w, j in bad: print('        argument %d of the original is at C argument %d' % (i + 1, j + 1))
    print('call_args: %d original calls have a C call of the same callee; %d of them could be compared word by word; %d flagged' % (total, compared[0], flagged), file=sys.stderr)
if __name__ == '__main__': main()
