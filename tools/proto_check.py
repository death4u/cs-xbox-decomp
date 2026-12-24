#!/usr/bin/env python3
"""proto_check.py: do the declarations the Vita build's C calls through agree with the definitions they link to?

The difftests stub callees, so they cannot see a caller and a callee that disagree about the arguments (count, order,
pointer / integer / float / double / 64-bit / struct by value) or the result: on the Xbox the original called the
original; on the Vita the decompiled C calls the decompiled C (or a native function), and a mismatch reads garbage.
Sources of truth checked here:
  1. every external function declared (or called through a declaration) in one Vita translation unit and defined in
     another: gcc -aux-info of each source (src/**/*.c, as port/vita/Makefile compiles them), declarations vs the definition;
  2. every alias `name = target;` of port/gen/symbols.ld (two names of one original address): name's declarations vs
     target's definition;
  3. the register / stack argument lists of tests/*thunks*.py (the C argument order the original is called with) and of
     src/test/sigs_c2*.txt against the C definition of the same name.
Types are compared by kind (P pointer, I int-sized integer, L 64-bit integer, F float, D double, S struct by value,
v void, ... variadic); typedefs are resolved from the sources' `typedef` lines.  Known-benign findings are listed with a
reason in docs/proto_check.md (`- NAME: reason`, NAME may be PREFIX* or *SUFFIX); the rest are printed.  Exit status 1 when anything unlisted remains.
  5. moved arguments (folded in from p1's same-count-different-kind check): two prototypes of one function with the
     same argument count where a named argument type (struct / typedef, agent prefixes like w34_ dropped) sits at
     different positions, e.g. Draw_CacheReload (wad, file, pic, pic, pLump) vs (wad, pLump, file, pic, name), or an
     int and a pointer that changed places.  Pointers of every kind are alike to the kind check and to gcc's LTO
     check, so this is the one that sees swapped pointer arguments.  Declarations are compared with the definition, or
     with each other when the tree has no definition (a native or an original-only function).
  4. (--lto) gcc's own link-time check: every source compiled with -flto and linked with -Wlto-type-mismatch (a
     relocatable link, nothing kept).  This sees what the kind check above treats as compatible: an int and a pointer
     argument that changed places, a pointer to a different struct, a char/short against an int.  Mismatches where
     every differing pair is two integer types (byte/short/bool vs int) are reported as benign by rule (the callers'
     values fit: AAPCS widens them); global variables are skipped.
p1's earlier tools/proto_check.py (a regex pass over declarations, docs/p1_proto_check.txt) is folded in as stage 5.
  6. (--tables) calls through function-pointer tables and virtual-call slots: tools/proto_tables.py.
  7. (--dual) names that stand for two original addresses: tools/dual_names.py (needs port/vita/build).
usage: proto_check.py [-j N] [--all] [--lto] [--tables] [--dual] (--all also prints the whitelisted ones)"""
import os, re, sys, glob, subprocess, collections, concurrent.futures as cf
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VITASDK = os.environ.get('VITASDK', '/home/claude/vitasdk')
CC = VITASDK + '/bin/arm-vita-eabi-gcc'
OUT = ROOT + '/build/proto'
ARGS = sys.argv[1:]
JOBS = int(ARGS[ARGS.index('-j') + 1]) if '-j' in ARGS else 2

def sources():
    s = []
    for dp, dn, fs in os.walk(ROOT + '/src'):
        if '/src/test' in dp + '/': continue
        s += [os.path.join(dp, f) for f in fs if f.endswith('.c')]
    return sorted(s)
INCS = ['-I' + dp for dp, dn, fs in os.walk(ROOT + '/src') if '/src/test' not in dp + '/']
NEWEST_HEADER = max([os.path.getmtime(os.path.join(dp, f)) for dp, dn, fs in os.walk(ROOT + '/src') for f in fs if f.endswith(('.h', '.inc'))] or [0])
def aux(src):
    rel = os.path.relpath(src, ROOT)
    out = OUT + '/' + rel.replace('/', '__') + '.aux'
    if os.path.exists(out) and os.path.getmtime(out) >= max(os.path.getmtime(src), NEWEST_HEADER):
        return out
    r = subprocess.run([CC, '-fsyntax-only', '-fsigned-char', '-w', '-std=gnu11', '-Wno-error=incompatible-pointer-types', '-aux-info', out] + INCS + [src], cwd=ROOT,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if r.returncode:
        FAILED.append((rel, (r.stderr.strip().split('\n') or [''])[0][:160]))
    return out
FAILED = []

# ---- type kinds
TYPEDEF = {}
INTS = {'char', 'short', 'int', 'long', 'unsigned', 'signed', '_Bool', 'bool'}
def load_typedefs():
    td = {'int64_t': 'L', 'uint64_t': 'L', 'size_t': 'I', 'uint32_t': 'I', 'int32_t': 'I', 'uint16_t': 'I', 'int16_t': 'I',
          'uint8_t': 'I', 'int8_t': 'I', 'uintptr_t': 'I', 'intptr_t': 'I', 'va_list': 'P', '__builtin_va_list': 'P',
          'FILE': 'S', 'SceUID': 'I', 'SceSize': 'I', 'SceOff': 'L', 'wchar_t': 'I', 'char16_t': 'I', 'off_t': 'L', 'time_t': 'L',
          'SceUInt': 'I', 'SceInt': 'I', 'BOOL': 'I', 'DWORD': 'I', 'WORD': 'I', 'BYTE': 'I', 'HANDLE': 'P', 'LONG': 'I',
          'ULONG': 'I', 'UINT': 'I', 'HRESULT': 'I', 'xreal': 'D', 'C2_XRET': 'D', 'qboolean': 'I', 'byte': 'I', 'string_t': 'I', 'vec_t': 'F'}
    raw = {}
    for dp, dn, fs in os.walk(ROOT + '/src'):
        for f in fs:
            if not f.endswith(('.h', '.c', '.inc')): continue
            t = open(os.path.join(dp, f), errors='replace').read()
            t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)
            for m in re.finditer(r'\btypedef\b([^;{]*(?:\{[^{}]*(?:\{[^{}]*\}[^{}]*)*\})?[^;]*);', t):
                body = ' '.join(m.group(1).split())
                fp = re.search(r'\(\s*[A-Z_a-z]*\s*\*\s*(\w+)\s*\)\s*\(', body)          # function pointer typedef
                if fp: raw.setdefault(fp.group(1), 'P'); continue
                n = re.search(r'(\w+)\s*(\[[^\]]*\])*\s*$', body)
                if not n: continue
                name = n.group(1)
                if n.group(2): raw.setdefault(name, 'A'); continue                     # array typedef (vec3_t): decays to P
                head = body[:n.start(1)]
                raw.setdefault(name, head.strip())
    def kind_of_head(h, seen):
        h = h.strip()
        if '{' in h: return 'S' if re.match(r'(struct|union)\b', h) or '{' in h and not h.startswith('enum') else 'I'
        if '*' in h: return 'P'
        if h in ('P', 'A', 'S', 'I', 'L', 'F', 'D'): return h
        if re.search(r'\b(struct|union)\b', h): return 'S'
        if re.search(r'\benum\b', h): return 'I'
        return base_kind(h, seen)
    def base_kind(h, seen=()):
        words = [w for w in re.findall(r'\w+', h) if w not in ('const', 'volatile', 'register', 'static', 'extern', 'inline', '__restrict', 'restrict')]
        if not words: return '?'
        if 'double' in words: return 'D'
        if 'float' in words: return 'F'
        if words.count('long') >= 2 or '__int64' in words: return 'L'
        if 'void' in words: return 'v'
        if any(w in INTS for w in words): return 'I'
        w = words[-1]
        if w in td: return td[w]
        if w in raw and w not in seen: return kind_of_head(raw[w], seen + (w,))
        return '?'
    for n, h in raw.items():
        if n not in td: td[n] = kind_of_head(h, (n,)) if h not in ('P', 'A') else h
    TYPEDEF.update(td)
    return base_kind

def kind(t, base_kind):
    t = ' '.join(t.split())
    t = re.sub(r'\b(const|volatile|register|__restrict__|__restrict|restrict)\b', '', t).strip()
    if t == '...': return '...'
    if '(' in t or '*' in t or '[' in t: return 'P'                # pointers, arrays, function pointers
    if re.search(r'\b(struct|union)\s+\w+\s*$', t) or re.search(r'\b(struct|union)\s+\w+\s+\w+$', t): return 'S'
    if re.search(r'\benum\b', t): return 'I'
    # a trailing parameter name: drop it when the rest still names a type
    w = t.split()
    if len(w) >= 2 and not (w[-1] in INTS or w[-1] in ('float', 'double', 'void')) and w[-2] not in ('struct', 'union', 'enum'): t = ' '.join(w[:-1])
    k = base_kind(t)
    return 'P' if k == 'A' else k

def split_params(p):
    out, depth, cur = [], 0, ''
    for c in p:
        if c == '(' : depth += 1
        elif c == ')': depth -= 1
        if c == ',' and depth == 0: out.append(cur); cur = ''
        else: cur += c
    if cur.strip(): out.append(cur)
    return [x.strip() for x in out]

LINE = re.compile(r'^/\* (\S+?):(\d+):(N|O)(C|F) \*/ (extern |static )?(.*?)\b(\w+) \((.*)\);(?: /\*.*\*/)?$')
def parse(path, base_kind, decls, defs):
    for l in open(path, errors='replace'):
        m = LINE.match(l.rstrip())
        if not m or m.group(5) == 'static ': continue
        f, line, cf_, ret, name, params = m.group(1), m.group(2), m.group(4), m.group(6), m.group(7), m.group(8)
        if m.group(3) == 'O' or params.strip() == '': continue              # unprototyped (K&R "()"): no argument information
        if ret.strip().endswith('(*') : continue                              # functions returning function pointers: skip
        ps = [] if params.strip() in ('void', '') else split_params(params)
        sig = (kind(ret, base_kind) if ret.strip() else 'I', tuple(kind(p, base_kind) for p in ps), params.strip(), ret.strip())
        where = '%s:%s' % (os.path.relpath(f, ROOT) if f.startswith('/') else f, line)
        if cf_ == 'F': defs[name].add((sig, where))
        else: decls[name].add((sig, where))

PRIM = INTS | {'void', 'float', 'double', 'const', 'volatile', 'struct', 'union', 'enum', 'xreal', 'vec_t', 'byte', 'BYTE',
               'DWORD', 'WORD', 'BOOL', 'qboolean', 'bool_t', 'size_t', 'HANDLE', 'LPVOID', 'PVOID', 'uint8_t', 'uint16_t',
               'uint32_t', 'int8_t', 'int16_t', 'int32_t', 'wchar16', 'wchar_t', 'WCHAR', 'CHAR', 'LPSTR', 'LPCSTR'}
def type_name(p):
    """the struct / typedef an argument names (agent prefixes dropped), None for primitives and void pointers"""
    words = re.findall(r'[A-Za-z_]\w*', p.split('(')[0])
    words = [w for w in words if w not in ('const', 'volatile', 'struct', 'union', 'enum', 'unsigned', 'signed', 'restrict', '__restrict')]
    if not words or words[0] in PRIM: return None
    t = re.sub(r'^(?:[wcp]\d+[a-z]?_)', '', words[0])
    while True:
        u = re.sub(r'_(?:xbox|xb|t|s)$', '', t)
        if u == t: break
        t = u
    return t.lower()

def compatible(a, b):
    """a: a declaration's kinds, b: the definition's"""
    if a[0] != b[0] and not ({a[0], b[0]} <= {'I', 'P'}) and not (a[0] == 'v' or b[0] == 'v') and '?' not in (a[0], b[0]): return 'result %s / %s' % (a[0], b[0])
    pa, pb = list(a[1]), list(b[1])
    va, vb = '...' in pa, '...' in pb
    pa = [x for x in pa if x != '...']; pb = [x for x in pb if x != '...']
    if not (va or vb) and len(pa) != len(pb): return '%d / %d arguments' % (len(pa), len(pb))
    for i, (x, y) in enumerate(zip(pa, pb)):
        if x == y or '?' in (x, y): continue
        if {x, y} <= {'I', 'P'}: continue                                     # both 32-bit integer registers: same ABI on ARM
        return 'argument %d: %s / %s' % (i + 1, x, y)
    return None

def whitelist():
    """docs/proto_check.md: lines "- `NAME`: reason" (NAME may end in * for a prefix)"""
    w = {}
    p = ROOT + '/docs/proto_check.md'
    if os.path.exists(p):
        for l in open(p):
            m = re.match(r'^- `?([\w*]+)`?: (.*)', l)
            if m: w[m.group(1)] = m.group(2)
    return w
def listed(wl, n):
    if n in wl: return wl[n]
    for k, v in wl.items():
        if k.endswith('*') and n.startswith(k[:-1]): return v
        if k.startswith('*') and n.endswith(k[1:]): return v
    return None

# ---- 4. link-time type check
def lto_obj(src):
    rel = os.path.relpath(src, ROOT)
    out = OUT + '/lto/' + rel.replace('/', '__') + '.o'
    if os.path.exists(out) and os.path.getmtime(out) >= max(os.path.getmtime(src), NEWEST_HEADER): return out
    r = subprocess.run([CC, '-c', '-flto', '-O0', '-fsigned-char', '-w', '-std=gnu11', '-Wno-error=incompatible-pointer-types',
                        '-o', out] + INCS + [src], cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if r.returncode:
        FAILED.append((rel + ' (lto)', (r.stderr.strip().split('\n') or [''])[0][:160])); return None
    return out
INTTYPE = re.compile(r"^(?:(?:const|volatile|signed|unsigned|short|long|int|char|_Bool|bool|byte|BYTE|WORD|DWORD|BOOL|qboolean|uint\d+_t|int\d+_t|word|uint|UINT|USHORT|UCHAR|ULONG|LONG|INT|SHORT|CHAR|wchar16|WCHAR|bool_t|qboolean_t)\s*)+$")
def lto(srcs, funcs):
    """[(name, benign, text)] from gcc's -Wlto-type-mismatch over the whole tree"""
    os.makedirs(OUT + '/lto', exist_ok=True)
    with cf.ThreadPoolExecutor(JOBS) as ex: objs = [o for o in ex.map(lto_obj, srcs) if o]
    lst = OUT + '/lto/objs.txt'
    open(lst, 'w').write('\n'.join(objs) + '\n')
    r = subprocess.run([CC, '-flto', '-O0', '-r', '-nostdlib', '-flinker-output=nolto-rel', '-Wlto-type-mismatch',
                        '-o', OUT + '/lto/all.o', '@' + lst], cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    out, cur = [], None
    for l in r.stderr.split('\n'):
        m = re.search(r"warning: type of '(\w+)' does not match original declaration", l)
        if m:
            cur = [m.group(1), [], []]; out.append(cur); continue
        if cur is None: continue
        m = re.search(r'(\S+:\d+):\d+: note: (.*)', l)
        if not m: continue
        note = m.group(2)
        if 'previously declared' in note or 'misoptimized' in note: continue
        cur[1].append(re.sub(r'^.*?/src/', 'src/', m.group(1)) + ': ' + note)
        m = re.match(r"type '(.*)' should match type '(.*)'", note)
        if m: cur[2].append((m.group(1), m.group(2)))
    res = []
    for n, notes, pairs in out:
        if n not in funcs: continue                     # a global variable (array bounds, struct layout): not a call
        mism = [x for x in notes if 'mismatch' in x]
        benign = bool(mism) and len(pairs) == len(mism) and all(INTTYPE.match(a) and INTTYPE.match(b) for a, b in pairs)
        res.append((n, benign, '; '.join(notes)))
    return res

# ---- 6. function-pointer tables and virtual slots
def tables(srcs, defs, base_kind):
    import proto_tables as pt
    sys.setrecursionlimit(10000)
    os.makedirs(OUT + '/dbg', exist_ok=True)
    jobs = [(ROOT, s, OUT + '/dbg/' + os.path.relpath(s, ROOT).replace('/', '__') + '.o', CC, INCS, NEWEST_HEADER) for s in srcs]
    with cf.ThreadPoolExecutor(JOBS) as ex: objs = [o for o in ex.map(pt.dbg_obj, jobs) if o]
    img, word = pt.load_image(ROOT)
    syms = pt.xdata_symbols(ROOT)
    rf = pt.reloc_funcs(ROOT)
    alias = dict(re.findall(r'^(\w+) = (\w+);', open(ROOT + '/port/gen/symbols.ld').read(), re.M))
    done = {}
    for s in srcs:
        for m in re.finditer(r'/\* ([0-9A-F]{6}): (\w+)', open(s, errors='replace').read()): done.setdefault(int(m.group(1), 16), m.group(2))
    stores = pt.code_stores(ROOT, OUT + '/code_stores2.json')
    def target(va):
        n = rf.get(va)
        if n is None and va in stores: n = done.get(stores[va])
        if n is None and not word(va) and va in stores: n = done.get(stores[va])
        return alias.get(n, n) if n else None
    out, seen = [], set()
    checked = set()
    def slot(va, path, sig):
        n = target(va)
        if not n or sig is None or n not in defs: return
        checked.add(va)
        dsig, dwhere = sorted(defs[n])[0]
        r = compatible(sig, dsig)
        key = (n, path.split('[')[0], sig)
        if r and key not in seen:
            seen.add(key)
            out.append((n, 'table', '%s: slot %s (0x%06X) %s(%s) in %s vs definition %s %s(%s)' % (r, path, va, sig[0], ','.join(sig[1]), ctx['where'], dwhere, dsig[0], ','.join(dsig[1]))))
    def word2(va):
        w = word(va)
        return stores.get(va) if (not w or not (pt.XBASE <= w < pt.XEND)) and va in stores else w
    ctx = {'word': word2, 'slot': slot, 'where': ''}
    pt.tables_from_dwarf(objs, syms, ctx)
    # slot-number wrappers against every vtable whose slot holds the same method
    vt = [(n, va) for n, va in syms.items() if re.search(r'_(vtbl|vftable|vtable)$', n)]
    vchecked = set()
    h = pt.hierarchy(ROOT)
    for cls, meth, k, ret, args, where in pt.wrappers(ROOT):
        sig = (kind(ret, base_kind), tuple(kind(a, base_kind) for a in args if a not in ('void', '')))
        for vn, va in vt:
            vc = re.sub(r'_(vtbl|vftable|vtable)$', '', vn)
            if not pt.derives(h, vc, cls or 'CBaseEntity'): continue     # only classes the wrapper's object can be
            n = target(va + 4 * k)
            if not n or not (n.endswith('_' + meth) or n == meth) or n not in defs: continue
            vchecked.add(va + 4 * k)
            dsig, dwhere = sorted(defs[n])[0]
            r = compatible(sig, dsig)
            key = (n, meth, k, sig)
            if r and key not in seen:
                seen.add(key)
                out.append((n, 'vslot', '%s: %s slot %d (%s) via %s %s(%s) vs definition %s %s(%s)' % (r, vn, k, meth, where, sig[0], ','.join(sig[1]), dwhere, dsig[0], ','.join(dsig[1]))))
    print('tables: %d table slots and %d virtual slots compared with their C definitions' % (len(checked), len(vchecked)), file=sys.stderr)
    return out

def main():
    os.makedirs(OUT, exist_ok=True)
    srcs = sources()
    with cf.ThreadPoolExecutor(JOBS) as ex: auxes = list(ex.map(aux, srcs))
    base_kind = load_typedefs()
    decls, defs = collections.defaultdict(set), collections.defaultdict(set)
    for a in auxes:
        if os.path.exists(a): parse(a, base_kind, decls, defs)
    findings = []
    def fmt(sig): return '%s(%s)' % (sig[0], ','.join(sig[1]))
    # 1. declarations vs definitions
    for n, ds in sorted(decls.items()):
        if n not in defs: continue
        dsig, dwhere = sorted(defs[n])[0]
        for sig, where in sorted(ds):
            r = compatible(sig, dsig)
            if r: findings.append((n, 'decl', '%s: %s %s vs definition %s %s' % (r, where, fmt(sig), dwhere, fmt(dsig))))
    # 2. aliases
    for n, t in re.findall(r'^(\w+) = (\w+);', open(ROOT + '/port/gen/symbols.ld').read(), re.M):
        if t not in defs or n not in decls: continue
        dsig, dwhere = sorted(defs[t])[0]
        for sig, where in sorted(decls[n]):
            r = compatible(sig, dsig)
            if r: findings.append((n, 'alias', '%s = %s: %s: %s %s vs %s %s' % (n, t, r, where, fmt(sig), dwhere, fmt(dsig))))
    # 3. thunk tables and c2 signatures: the C argument order the original is called with
    def words(sig):
        """argument words of a C definition (None when a struct passes by value: its size is not known here)"""
        if 'S' in sig[1]: return None
        return sum(2 if k in ('L', 'D') else 1 for k in sig[1] if k != '...') + (sig[0] == 'S')   # a struct result: its hidden pointer
    for f in sorted(glob.glob(ROOT + '/tests/*thunks*.py')):
        t = open(f).read()
        for m in re.finditer(r"\(\s*'(\w+)'\s*,\s*0x[0-9A-Fa-f]+\s*,\s*(\[[^\]]*\](?:\s*[+*]\s*(?:\[[^\]]*\]|\d+))*)", t):
            n = m.group(1)
            try: locs = eval(m.group(2), {})
            except Exception: continue
            if n not in defs: continue
            dsig, dwhere = sorted(defs[n])[0]
            nw = words(dsig)
            if nw is not None and len(locs) != nw and '...' not in dsig[1]:
                findings.append((n, 'thunk', '%s passes %d argument words, the C definition %s takes %d' % (os.path.basename(f), len(locs), dwhere, nw)))
    CK = {'f': 'F', 'd': 'D', 'p': 'P', 's': 'P', 'o': 'P', 'v': 'P', 'i': 'I', 'h': 'I', 'b': 'I'}
    for f in sorted(glob.glob(ROOT + '/src/test/sigs_c2*.txt')):
        for l in open(f):
            p = l.split('#')[0].split()
            if len(p) < 4 or not re.fullmatch(r'[0-9A-Fa-f]{6}', p[0]): continue
            n = p[1]
            if n not in defs: continue
            var = p[-1] == '...'
            args = [a for a in p[4:] if a != '...']
            dsig, dwhere = sorted(defs[n])[0]
            nw = words(dsig)
            sw = sum(2 if a.split(':')[1] == 'd' else 1 for a in args)
            if nw is None or var or '...' in dsig[1]: continue
            if sw != nw:
                findings.append((n, 'sig', '%s: %s has %d argument words, the C definition %s %s takes %d' % (os.path.basename(f), n, sw, dwhere, fmt(dsig), nw)))
                continue
            if 'L' in dsig[1]: continue
            ks = tuple(CK.get(a.split(':')[1], '?') for a in args)
            r = compatible(('v', ks), ('v', (('P',) if dsig[0] == 'S' else ()) + dsig[1]))
            if r: findings.append((n, 'sig', '%s: %s %s vs C definition %s %s' % (os.path.basename(f), n, r, dwhere, fmt(dsig))))
    if '--tables' in ARGS: findings += tables(srcs, defs, base_kind)
    if '--lto' in ARGS:
        for n, benign, text in lto(srcs, set(defs) | set(decls)):
            findings.append((n, 'lto-int' if benign else 'lto', text))
    # 5. moved arguments
    def moved(pa, pb):
        ka, kb = [type_name(x) for x in pa], [type_name(x) for x in pb]
        for t in set(ka) - {None}:
            A = {i for i, x in enumerate(ka) if x == t}; B = {i for i, x in enumerate(kb) if x == t}
            if B and not (A & B): return '%s at argument %s / %s' % (t, ','.join(str(i + 1) for i in sorted(A)), ','.join(str(i + 1) for i in sorted(B)))
        ia = [i for i, x in enumerate(pa) if kind_raw(x) == 'P'] ; ib = [i for i, x in enumerate(pb) if kind_raw(x) == 'P']
        if len(ia) == len(ib) and ia != ib and len(ia) and len(pa) - len(ia) and all(kind_raw(x) in 'IP' for x in pa + pb):
            return 'pointer arguments at %s / %s' % (','.join(str(i + 1) for i in ia), ','.join(str(i + 1) for i in ib))
        return None
    def kind_raw(p): return kind(p, base_kind)
    for n in sorted(decls):
        ref = sorted(defs[n])[0] if n in defs else sorted(decls[n])[0]
        rp = split_params(ref[0][2]) if ref[0][2] not in ('void', '') else []
        for sig, where in sorted(decls[n]):
            if (sig, where) == ref: continue
            pp = split_params(sig[2]) if sig[2] not in ('void', '') else []
            if len(pp) != len(rp) or '...' in sig[2]: continue
            r = moved(pp, rp)
            if r: findings.append((n, 'moved', '%s: %s (%s) vs %s %s (%s)' % (r, where, sig[2], 'definition' if n in defs else 'declaration', ref[1], ref[0][2])))
    wl = whitelist(); left = 0
    seen = set()
    for n, k, msg in findings:
        if (n, msg) in seen: continue
        seen.add((n, msg))
        why = 'integer widths only (rule)' if k == 'lto-int' else listed(wl, n)
        if why:
            if '--all' in ARGS: print('[ok: %s] %s %s' % (why, k, msg))
            continue
        left += 1; print('%s %s %s' % (k, n, msg))
    if '--dual' in ARGS:
        r = subprocess.run([sys.executable, ROOT + '/tools/dual_names.py'] + (['--all'] if '--all' in ARGS else []), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        sys.stdout.write(r.stdout)
        if r.returncode: left += 1
    for rel, why in FAILED: print('aux-info failed: %s: %s' % (rel, why), file=sys.stderr)
    print('proto_check: %d declarations/aliases/thunks checked against %d definitions; %d findings, %d whitelisted, %d left'
          % (sum(len(v) for v in decls.values()), len(defs), len(seen), len(seen) - left, left), file=sys.stderr)
    sys.exit(1 if left else 0)
if __name__ == '__main__': main()
