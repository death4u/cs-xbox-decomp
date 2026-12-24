#!/usr/bin/env python3
"""gen_c2.py: generate the shared glue of the game-DLL modules (chat2, 0x100000-0x1A0000).  Run by tools/build_test.sh.

src/test/sigs_c2*.txt   one line per original function that the C calls or defines:
    ADDR NAME RET CONV ARG...      ARG = LOC:TYPE:name   LOC = eax ecx edx ebx esi edi ebp or s (next stack slot)
    RET: v void, i int, b al, h ax, f st0 float, p pointer, s string     CONV: c caller pops, r callee pops (ret N)
    a line ending in `...` is a variadic cdecl function (Con_Printf): no thunk, the C calls the original directly
    TYPE: i int, h 16 bit, b 8 bit, f float, d double (2 slots), p pointer, s string, v const vec3 pointer, o output pointer (not logged)
  -> src/test/thunks_c2.c  weak cdecl C entry points NAME() that call the original; a real C definition replaces them.
src/dlls/fields_c2*.txt
    class NAME [: BASE]            then  "  0xOFF C-declaration"  lines
    virtual CLASS SLOT RET NAME TYPE...      (vtable slot number; TYPEs without the this pointer; RET x: a float the
                                             C returns as xreal: float in the x87 test image, double (d0) on the Vita)
    typedef C-declaration          verbatim typedef line emitted first
  -> src/dlls/classes_c2.h  each class as a union of offset-placed members (derived classes include their base's), and
     V_CLASS_NAME(self, ...) inline calls through the object's vtable (thiscall in the test image)."""
import glob, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def lines(pat):
    for f in sorted(glob.glob(ROOT + '/' + pat)):
        for n, l in enumerate(open(f), 1):
            l = l.split('#')[0].rstrip()
            if l.strip(): yield '%s:%d' % (os.path.basename(f), n), l
def die(w, m): sys.exit('gen_c2: %s: %s' % (w, m))
VARIADIC = set()
def small():
    """functions of up to 16 bytes: the linker folded identical ones (empty methods, return 0 ...), so one address can be several functions"""
    try: return {int(l.split('\t')[0], 16) for l in open(ROOT + '/ghidra/export/functions.tsv').read().split('\n')[1:] if l and int(l.split('\t')[1]) <= 16}
    except OSError: return set()
def load_sigs():
    S = {}; A = {}; tiny = small()
    for w, l in lines('src/test/sigs_c2*.txt'):
        p = l.split()
        try:
            a, name, ret, conv = int(p[0], 16), p[1], p[2], p[3]
            if p[-1] == '...': VARIADIC.add(name); p.pop()      # variadic: all on the stack, called directly, no thunk
            args = [tuple(x.split(':')) for x in p[4:]]
            assert ret in ('v', 'i', 'b', 'h', 'f', 'p', 's') and conv in ('c', 'r')
            for x in args: assert x[0] in ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp', 's') and x[1] in tuple('ihbfdpsvo') and len(x) in (2, 3)
            r = [x[0] for x in args if x[0] != 's']; assert len(set(r)) == len(r)
        except (AssertionError, ValueError, IndexError): die(w, 'bad signature line: ' + l)
        new = (a, ret, conv, tuple((x[0], x[1]) for x in args))
        if name in S and S[name] != new: die(w, '%s: conflicting signature with an earlier line' % name)
        if a in A and A[a] != name and a not in tiny: die(w, '%06X already named %s (also %s)' % (a, A[a], name))
        S[name] = new; A[a] = name
    return S
def load_classes():
    C = {}; V = []; T = []; cur = None
    for w, l in lines('src/dlls/fields_c2*.txt'):
        if l.startswith('typedef '):
            l = re.sub(r'\s+', ' ', l).rstrip('; ')
            if l not in T: T.append(l)
        elif l.startswith('class '):
            m = re.fullmatch(r'class (\w+)(?:\s*:\s*(\w+))?', l) or die(w, 'bad class line')
            cur = m.group(1); b = m.group(2); C.setdefault(cur, [None, {}])
            if b:
                if C[cur][0] not in (None, b): die(w, 'two bases for ' + cur)
                C[cur][0] = b
        elif l.startswith('virtual '):
            p = l.split(); v = (p[1], int(p[2]), p[3], p[4], tuple(p[5:]))
            for o in V:
                if o[0] == v[0] and (o[1] == v[1]) != (o[3] == v[3]) or (o[0] == v[0] and o[3] == v[3] and o != v): die(w, 'conflicting virtual %s (%s)' % (v[3], o))
            if v not in V: V.append(v)
        else:
            m = re.fullmatch(r'\s+0x([0-9A-Fa-f]+)\s+(.+?);?', l)
            if not m or not cur: die(w, 'bad field line: ' + l)
            nm = re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', m.group(2)) or re.search(r'\(\s*\*\s*(\w+)', m.group(2))
            nm = nm.group(1); f = (int(m.group(1), 16), re.sub(r'^double ', 'double_a4 ', re.sub(r'^(?:bool|byte) ', 'unsigned char ', re.sub(r'\s+', ' ', m.group(2)))))
            o = C[cur][1].get(nm)
            if o and o[0] == f[0] and o != f and '*' in o[1] and '*' in f[1]:      # void * / int * and a real pointer type: keep the real one
                if o[1].startswith(('void', 'int')) or f[1].startswith(('void', 'int')): f = f if o[1].startswith(('void', 'int')) else o; C[cur][1][nm] = f
            if nm in C[cur][1] and C[cur][1][nm] != f: die(w, '%s.%s declared differently before: %s' % (cur, nm, C[cur][1][nm]))
            C[cur][1][nm] = f
    return C, V, T
def main():
    S = load_sigs(); out = ['/* generated by tools/gen_c2.py from src/test/sigs_c2*.txt: C entry points for original functions (test image) */', '#ifdef DECOMP_TEST']
    if S:
        out.append('__asm__(')
        for name in sorted(S):
            a, ret, conv, args = S[name]
            if name in VARIADIC: out += ['".globl c2o_%s\\n"' % name, '".set c2o_%s, 0x%X\\n"' % (name, a), '".weak %s\\n"' % name, '".set %s, 0x%X\\n"' % (name, a)]; continue
            pos = []; o = 0
            for l, t in args: pos.append(o); o += 2 if t == 'd' else 1
            st = [q for (l, t), k in zip(args, pos) if l == 's' for q in ((k, k + 1) if t == 'd' else (k,))]
            regs = [(l, k) for (l, t), k in zip(args, pos) if l != 's']
            # library functions (XAPI/CRT at 0x1FE800+): no plain-name alias, so other modules keep their own
            # (stdcall) binding; chat2's code reaches them through c2_redirect.h
            c = ([] if a >= 0x1FE800 and not 0x23C800 <= a < 0x240220 else ['.weak %s' % name, '.set %s, c2o_%s' % (name, name)]) + ['.globl c2o_%s' % name, '.type c2o_%s, @function' % name, 'c2o_%s:' % name] + [' pushl %%%s' % r for r in ('ebx', 'esi', 'edi', 'ebp')]
            for j, k in enumerate(reversed(st)): c.append(' pushl %d(%%esp)' % (20 + 4 * k + 4 * j))
            for l, k in regs: c.append(' movl %d(%%esp), %%%s' % (20 + 4 * k + 4 * len(st), l))
            c.append(' call __orig_%06X' % a)
            if conv == 'c' and st: c.append(' addl $%d, %%esp' % (4 * len(st)))
            c += [' popl %ebp', ' popl %edi', ' popl %esi', ' popl %ebx', ' ret', '.set __orig_%06X, 0x%X' % (a, a)]
            out += ['"%s\\n"' % x for x in c]
        out.append(');')
    out += ['#endif', '']
    out_extra = []
    # the chat2 modules' tests call the ORIGINAL of each signature-listed callee that another module (the main chat)
    # has decompiled, through c2o_NAME (src/test/c2_redirect.h, force-included for *_c2*.c by tools/test.mk)
    other = set()
    for dp, _, fs in os.walk(ROOT + '/src'):
        if '/test' in dp or '/platform' in dp: continue
        for f in fs:
            if f.endswith('.c') and not re.search(r'_c2\d*\.c$', f):
                other |= set(re.findall(r'^(?!static\b)[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;{]*\)\s*\{', open(os.path.join(dp, f), errors='replace').read(), re.M))
    rd = ['/* generated by tools/gen_c2.py */', '#ifdef DECOMP_TEST'] + ['#define %s c2o_%s' % (n, n) for n in sorted(S) if n in other or (S[n][0] >= 0x1FE800 and not 0x23C800 <= S[n][0] < 0x240220 and n not in VARIADIC)]   # 23C800..240220: the game's static initialisers and atexit destructors
    # functions the chat2 .ld files bind by address (PROVIDE(name = addr), cdecl) that another module now defines
    for f in sorted(glob.glob(ROOT + '/src/test/globals_c2*.ld')):
        for m in re.finditer(r'PROVIDE\s*\(\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*\)', open(f).read()):
            n, a = m.group(1), int(m.group(2), 16)
            if a < 0x3210C0 and n in other and n not in S and ('#define %s ' % n) not in '\n'.join(rd):
                rd.append('#define %s c2o_%s' % (n, n)); out_extra.append('".globl c2o_%s\\n.set c2o_%s, 0x%X\\n"' % (n, n, a))
    rd += ['#endif', '']
    wr(ROOT + '/src/test/c2_redirect.h', '\n'.join(rd))
    if out_extra: out[-2:-2] = ['__asm__('] + out_extra + [');']
    wr(ROOT + '/src/test/thunks_c2.c', '\n'.join(out))
    C, V, T = load_classes()
    CT = {'v': 'void', 'i': 'int', 'b': 'int', 'h': 'int', 'f': 'float', 'd': 'double', 'p': 'void *', 's': 'const char *', 'x': 'C2_XRET'}
    AT = dict(CT, v='const float *', o='void *', b='int', h='int')
    h = ['/* generated by tools/gen_c2.py from src/dlls/fields_c2*.txt: class layouts of the Xbox build */', '#ifndef CLASSES_C2_H', '#define CLASSES_C2_H',
         '#ifdef DECOMP_TEST', '#define C2_XRET float    /* x87: st0 either way (a float-typed call result keeps its excess precision) */', '#else',
         '#define C2_XRET double   /* the C returns xreal: double in d0, not s0 */', '#endif']
    h += [t if t.endswith(';') else t + ';' for t in T]
    for c in C: h.append('typedef union %s %s;' % (c, c))
    def allf(c, seen=()):
        if c not in C: sys.exit('gen_c2: unknown base class ' + c)
        if c in seen: sys.exit('gen_c2: class loop ' + c)
        b = allf(C[c][0], seen + (c,)) if C[c][0] else {}
        for k, f in C[c][1].items():
            if k in b and b[k] != f: sys.exit('gen_c2: %s.%s hides a base field at another place (%s / %s)' % (c, k, f, b[k]))
            b[k] = f
        return b
    done = []
    # classes embedded by value must come first: emit in dependency order
    fl = {c: allf(c) for c in C}
    def dep(c, stack=()):
        if c in done: return
        if c in stack: sys.exit('gen_c2: %s contains itself' % c)
        for off, d in fl[c].values():
            m = re.match(r'(?:const |struct |union )*(\w+)\s+(?!\*)', d)
            if m and m.group(1) in C and '*' not in d.split(m.group(1), 1)[1].split('(')[0]: dep(m.group(1), stack + (c,))
        done.append(c)
        h.append('union %s {' % c)
        for nm, (off, d) in sorted(fl[c].items(), key=lambda x: x[1][0]):
            h.append('    struct { %s%s; };' % ('char _o%s[0x%X]; ' % (nm, off) if off else '', d))
        if not fl[c]: h.append('    char _empty[1];')
        h.append('};')
        for nm, (off, d) in fl[c].items(): h.append('_Static_assert(__builtin_offsetof(%s, %s) == 0x%X, "%s.%s is not aligned to its type");' % (c, nm, off, c, nm))
    for c in C: dep(c)
    for cl, slot, ret, nm, at in sorted(V):
        ps = ''.join(', %s a%d' % (AT[t], i) for i, t in enumerate(at)); tys = ''.join(', ' + AT[t] for t in at)
        rt = {'b': 'unsigned char', 'h': 'short'}.get(ret, CT[ret])
        h.append('static inline %s V_%s_%s(void *self%s) { %s((%s (THISCALL *)(void *%s))(*(void ***)self)[%d])(self%s); }' % (CT[ret], cl, nm, ps, '' if ret == 'v' else 'return ', rt, tys, slot, ''.join(', a%d' % i for i in range(len(at)))))
    h += ['#endif', '']
    wr(ROOT + '/src/dlls/classes_c2.h', '\n'.join(h))
def wr(f, s):
    if not os.path.exists(f) or open(f).read() != s: open(f, 'w').write(s)
if __name__ == '__main__': main()
