#!/usr/bin/env python3
"""gen_relocs.py: relocations for the original data image the Vita build incbins (port/gen/xdata.S, 0x3210C0-0x807FE0).

Every pointer stored in that data still holds an Xbox address (vtables, function tables, pointers to strings and other
tables). This tool finds them and writes port/gen/relocs.c:
  - plat_apply_relocs(): patches xdata at start-up, before anything else runs;
  - plat_run_static_ctors(): the game's static constructors (__xc_a..__xc_z, walked by the CRT at 0x206E5B), in order;
  - stubs for the kernel imports (the IAT at 0x3210C0, 145 slots) and for code addresses that have no C symbol yet.
It is run by tools/gen_skeleton.py (which passes its address -> name tables); `python3 tools/gen_relocs.py --review`
prints the candidates with weak evidence (for port/reloc_overrides.tsv).

The rules (the XBE has no relocation table, so pointers are found by value; see the report printed at the end):
  slots    4-aligned words in the initialised part of .rdata, .data, .data1 (BSS is zero; DOLBY = DSP code,
           DSKERDAT = DirectSound kernel data, XON_RD = XOnline, $$XTIMAGE/$$XSIMAGE/.XTLID: not used on the Vita)
  func     value == the start of a function in ghidra/export/functions.tsv (or one listed in reloc_overrides.tsv)
           -> the C function (decompiled name, named stub, FUN_xxxxxxxx stub, native name for XAPI/CRT, or a
              generated RELOC_FN_xxxxxx stub when nothing else exists);
           value == an address in a gap between known functions that looks like a function start (16-aligned or after
           int3/ret/nop padding) AND a neighbouring slot is a known function pointer (vtables with entries Ghidra
           did not make functions) -> a generated FUN_xxxxxxxx stub (weak; a decompiled header later takes over)
  data     value in [0x3210C0, 0x807FE0) -> xdata_start + (value - 0x3210C0), unless the value looks like two
           16-bit numbers or a round number and has no evidence (see `weak` below)
  iat      the 145 IAT slots themselves (Xbox: 0x800000nn ordinals filled by the loader) -> a native function of the
           same name from src/platform when one exists, else a kimp_<Name> stub that logs the import and stops
           (data exports such as KeTickCount get a zeroed object instead). Pointers TO the IAT are data pointers.
  weak     a data candidate whose low 16 bits are 0 (round size/flag values: 0x400000 ...) is only relocated with
           evidence: the target is a string start, a known global, referenced by code, or a neighbour slot is a
           pointer. The rest is left alone and listed with --review.
  overrides port/reloc_overrides.tsv: `SLOT<TAB>skip|data|func[=Name]` (SLOT = the VA of the word, or LO-HI range).
"""
import os, re, sys, csv, struct, bisect, collections
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = 0xFFF8
XDATA_LO, XDATA_HI = 0x3210C0, 0x807FE0
IAT_LO, IAT_HI = 0x3210C0, 0x321300
TEXT_LO, TEXT_HI = 0x12000, 0x321000          # .text + library sections (D3D, DSOUND, XNET, ... XPP)
GAME_HI = 0x240220                             # gen_skeleton.py makes FUN_ stubs for 0x12000..0x240220
LIB_LO = 0x1FE800                              # XAPI / CRT / libm from here
SCAN = [('.rdata', 0x3210C0, 0x3210C0 + 0x4B7C0), ('.data', 0x36C8A0, 0x36C8A0 + 0x38B48), ('.data1', 0x7DF4A0, 0x7DF4A0 + 0xB0)]
XC_LO, XC_HI = 0x36C8B0, 0x36CD0C              # __xc_a..__xc_z (C++ dynamic initialisers), walked by 0x206E5B
ATEXIT = 0x22C31D
FLAGOPS = {'test', 'and', 'or', 'xor', 'add', 'sub', 'imul', 'shl', 'shr', 'sar', 'adc', 'sbb'}
KDATA = set('''KeTickCount IoFileObjectType XboxHDKey XboxSignatureKey XboxAlternateSignatureKeys ExEventObjectType
PsThreadObjectType HalDiskCachePartitionCount LaunchDataPage XePublicKeyData XboxHardwareInfo HalBootSMCVideoMode
XeImageFileName XboxKrnlVersion IdexChannelObject XboxLANKey HalDiskSerialNumber HalDiskModelNumber'''.split())

def load_image():
    return open(ROOT + '/ref/cs_image.bin', 'rb').read()

def u32(d, va): return struct.unpack_from('<I', d, va - B)[0]

def code_refs(d, funcs):
    """data addresses the code uses as an immediate or a displacement (capstone over every known function)"""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rx = re.compile(r'0x([0-9a-f]{6})\b'); refs = set()
    for a, sz in funcs.items():
        for _, _, mn, ops in md.disasm_lite(d[a - B:a - B + sz], a):
            if mn in FLAGOPS and '[' not in ops: continue      # test/and/or eax, 0x400000: a constant, not an address
            for h in rx.findall(ops):
                v = int(h, 16)
                if XDATA_LO <= v < XDATA_HI: refs.add(v)
    return refs

def is_wstring_start(d, va):
    """an UTF-16 string (L"Anonymous") starts here"""
    if va % 2: return False
    o = va - B; n = 0
    while n < 256 and d[o + 2 * n] and d[o + 2 * n + 1] == 0 and 32 <= d[o + 2 * n] < 127: n += 1
    return n >= 2 and d[o + 2 * n] == 0 and d[o + 2 * n + 1] == 0 and d[va - 2 - B:va - B] == b'\0\0'

def is_string_start(d, va, mid=False):
    if not mid and va > XDATA_LO and d[va - 1 - B] != 0: return False
    o = va - B; n = 0
    while n < 512 and o + n < len(d) and d[o + n] != 0:
        c = d[o + n]
        if not (32 <= c < 127 or c in (9, 10, 13)): return False
        n += 1
    if n < 1 or o + n >= len(d): return False
    if va % 4 == 0 and n <= 3 and (XDATA_LO <= u32(d, va) < 0x3A53E8 or TEXT_LO <= u32(d, va) < TEXT_HI): return False   # "$F5" = a pointer to .rdata
    return True

def text_like(d, slot):
    """the word reads as text: 3 printable bytes + NUL (a string tail), or two UTF-16/16-bit halves (byte 1 == 0)"""
    b = d[slot - B:slot - B + 4]
    pr = lambda c: 32 <= c < 127
    return (pr(b[0]) and pr(b[1]) and pr(b[2]) and b[3] == 0) or b[1] == 0

def in_text(d, slot):
    """the word sits inside a string: the word before is 4 printable bytes, or it and a neighbour are UTF-16 text"""
    pr = lambda c: 32 <= c < 127
    p = d[slot - 4 - B:slot - B]; n = d[slot + 4 - B:slot + 8 - B]; b = d[slot - B:slot + 4 - B]
    if all(pr(c) for c in p): return True
    if b[3] == 0 and pr(b[0]) and pr(b[1]) and pr(b[2]) and all(pr(c) for c in n): return True   # "0.5" then more text
    def wide(a):
        b = d[a - B:a - B + 4]
        return b[1] == 0 and b[3] == 0 and pr(b[0]) and (pr(b[2]) or b[2] == 0)
    return wide(slot) and (wide(slot - 4) or wide(slot + 4))

def load_overrides():
    ov = []
    p = ROOT + '/port/reloc_overrides.tsv'
    if os.path.exists(p):
        for l in open(p):
            l = l.split('#')[0].strip()
            if not l: continue
            f = l.split()
            a = f[0].split('-'); lo = int(a[0], 16); hi = int(a[1], 16) if len(a) > 1 else lo
            ov.append((lo, hi, f[1]))
    return ov

def override(ov, slot):
    r = None
    for lo, hi, act in ov:
        if lo <= slot <= hi: r = act
    return r

def classify(d, funcs, extra_starts=(), named_globals=()):
    """-> (relocs, stats, review): relocs = list of (slot, kind, value) with kind in func/gapfunc/data"""
    starts = sorted(funcs); S = set(starts) | set(extra_starts)
    sizes = funcs
    crefs = code_refs(d, funcs)
    ov = load_overrides()
    words = {}
    for name, lo, hi in SCAN:
        for va in range(lo, hi, 4):
            if IAT_LO <= va < IAT_HI: continue
            words[va] = u32(d, va)
    def isfun(v): return v in S
    def gap_start(v):
        if not (TEXT_LO <= v < TEXT_HI) or v in S: return False
        i = bisect.bisect_right(starts, v) - 1
        if i >= 0 and v < starts[i] + sizes[starts[i]]: return False
        prev = d[v - 1 - B]
        return v % 16 == 0 or prev in (0xCC, 0xC3, 0x90) or (d[v - 3 - B] == 0xC2 and d[v - B] != 0)
    gnamed = set(named_globals or ())
    def data_evidence(v):
        ev = []
        if is_string_start(d, v): ev.append('str')
        elif is_wstring_start(d, v): ev.append('wstr')
        if v in crefs: ev.append('code')
        if v in gnamed: ev.append('named')
        if IAT_LO <= v < IAT_HI and v % 4 == 0: ev.append('iat')
        if v % 4 == 0 and v + 4 <= XDATA_HI:
            t = u32(d, v)
            if t in S or (XDATA_LO <= t < XDATA_HI and not text_like(d, v)): ev.append('table')
        return ev
    def anchor(slot):
        w = words.get(slot, 0)
        return w in S or (XDATA_LO <= w < XDATA_HI and not text_like(d, slot) and not in_text(d, slot) and bool(data_evidence(w)))
    def nbp(slot):
        w = words.get(slot, 0)
        return w in S or (XDATA_LO <= w < XDATA_HI and not text_like(d, slot))
    # runs of consecutive slots that are all function starts or gap starts (vtables): a gap start in a run that holds
    # at least one known function counts as a function (Ghidra missed some vtable-only functions)
    gaprun = set(); run = []
    for va in sorted(words) + [None]:
        w = words.get(va, 0) if va is not None else 0
        if va is not None and run and va != run[-1] + 4: w = None
        if va is not None and w is not None and (w in S or gap_start(w)): run.append(va); continue
        if len(run) >= 2 and any(words[r] in S for r in run): gaprun.update(r for r in run if words[r] not in S)
        run = [va] if va is not None and w is None and (words.get(va, 0) in S or gap_start(words.get(va, 0))) else []
    relocs = []; stats = collections.Counter(); review = []
    for va, v in sorted(words.items()):
        act = override(ov, va)
        if act == 'skip': stats['override skip'] += 1; continue
        if act and act.startswith('func'):
            relocs.append((va, 'func', v, act[5:] or None)); stats['override func'] += 1; continue
        if act == 'data':
            relocs.append((va, 'data', v, None)); stats['override data'] += 1; continue
        if v == 0: continue
        if isfun(v):
            nb = isfun(words.get(va - 4, 0)) or isfun(words.get(va + 4, 0))
            if v < LIB_LO: stats['func game'] += 1
            else: stats['func lib'] += 1
            if not nb: stats['func (no pointer neighbour)'] += 1
            relocs.append((va, 'func', v, None)); continue
        if gap_start(v):
            if va in gaprun:
                relocs.append((va, 'gapfunc', v, None)); stats['func gap (undiscovered)'] += 1
            else: stats['code value left alone'] += 1
            continue
        if TEXT_LO <= v < TEXT_HI: stats['code value left alone'] += 1; continue
        if XDATA_LO <= v < XDATA_HI:
            ev = data_evidence(v)
            textlike = text_like(d, va)
            intext = in_text(d, va)
            if v & 0xFFFF == 0: ev = [e for e in ev if e in ('str', 'named', 'table')]   # 0x400000 ...: a constant
            if intext: ev = [e for e in ev if e in ('str', 'named')]
            if textlike: ev = [e for e in ev if e != 'code']        # mov eax, 0x800080: two shorts, not an address
            if not ev and textlike and not intext and v & 0xFFFF and v % 4 == 0 and any(anchor(va + k) for k in (-8, -4, 4, 8)): ev = ['text-like, anchored']
            if not ev:
                if textlike or v % 4:
                    why = 'text-like' if textlike else 'unaligned target'
                    stats['data candidate left alone (%s)' % why] += 1
                    review.append((va, v, 'left alone: ' + why)); continue
                hi = words.get(va + 4, 0) >> 20
                if va % 8 == 0 and (0x3E0 <= hi <= 0x40F or 0xBE0 <= hi <= 0xC0F) and not is_string_start(d, v, mid=True):
                    stats['data candidate left alone (low half of a double)'] += 1
                    review.append((va, v, 'left alone: low half of a double')); continue
                ev = ['aligned']
                if not (nbp(va - 4) or nbp(va + 4)): review.append((va, v, 'relocated: aligned, no evidence, no pointer neighbour'))
            relocs.append((va, 'data', v, None))
            stats['data' + (' -> IAT' if IAT_LO <= v < IAT_HI else '')] += 1
            stats['data evidence ' + ev[0]] += 1
    return relocs, stats, review

def static_ctors(d):
    return [u32(d, a) for a in range(XC_LO, XC_HI, 4)]

def decode_ctor(d, a):
    """what one dynamic initialiser of __xc does, from its code (the compiler emits a few fixed shapes):
      ('atexit',)                       push DTOR; call atexit; pop ecx; ret   (the object is static data: nothing to do)
      ('ctor', reg, OBJ, CTOR)          [push esi;] mov reg, OBJ; call CTOR; [push DTOR; call atexit; ...] ret
      ('link', NAME, FUNC)              the LINK_ENTITY_TO_CLASS registration: ExportTable_Insert(ExportTable_Get(), {NAME, FUNC})
      ('movs', [(dst, src)...])         only moves of constants/globals: mov [X], imm / mov eax, [X]; mov [Y], eax / xor
      None                              anything else (needs its C)"""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    ins = []
    for i in md.disasm(d[a - B:a - B + 512], a):
        ins.append((i.mnemonic, i.op_str))
        if i.mnemonic == 'ret' or len(ins) > 60: break
    H = lambda t: int(t, 16)
    X = r'(0x[0-9a-f]+)'
    ops = ['%s %s' % t for t in ins]
    if re.fullmatch(r'push %s;call %s;pop ecx;ret ' % (X, hex(ATEXIT)), ';'.join(ops)): return ('atexit',)
    body = [o for o in ops if o not in ('push esi', 'pop esi', 'push edi', 'pop edi', 'push ebx', 'pop ebx', 'ret ')]
    m = re.fullmatch(r'mov (eax|ecx|esi|edi|ebx), %s;call %s(;push %s;call %s;(pop ecx|add esp, 4))?' % (X, X, X, hex(ATEXIT)), ';'.join(body))
    if m: return ('ctor', m.group(1), H(m.group(2)), H(m.group(3)))
    m = re.fullmatch(r'sub esp, 0x10;push ebx;call 0xc25d0;lea ecx, \[esp \+ 0xc\];push ecx;lea ebx, \[esp \+ 8\];'
                     r'mov dword ptr \[esp \+ 8\], %s;mov dword ptr \[esp \+ 0xc\], %s;call 0xc2980;pop ebx;add esp, 0x10;ret ' % (X, X), ';'.join(ops))
    if m: return ('link', H(m.group(1)), H(m.group(2)))
    regs = {}; movs = []
    for mn, op in ins:
        if mn == 'ret': return ('movs', movs)
        m1 = re.fullmatch(r'(e[a-d]x), \1', op) if mn == 'xor' else None
        m2 = re.fullmatch(r'(e[a-d]x), dword ptr \[%s\]' % X, op) if mn == 'mov' else None
        m3 = re.fullmatch(r'dword ptr \[%s\], (e[a-d]x|0x[0-9a-f]+|\d+)' % X, op) if mn == 'mov' else None
        m4 = re.fullmatch(r'(e[a-d]x), (0x[0-9a-f]+|\d+)', op) if mn == 'mov' else None
        if m1: regs[m1.group(1)] = ('imm', 0)
        elif m2: regs[m2.group(1)] = ('mem', H(m2.group(2)))
        elif m4: regs[m4.group(1)] = ('imm', int(m4.group(2), 0))
        elif m3:
            src = m3.group(2)
            if src in regs: movs.append((H(m3.group(1)), regs[src]))
            elif src.startswith('e'): return None
            else: movs.append((H(m3.group(1)), ('imm', int(src, 0))))
        else: return None
    return None

def c_params(names):
    """name -> number of parameters of its C definition in src/ (missing when not found)"""
    want = set(names); res = {}
    for dp, _, fs in os.walk(ROOT + '/src'):
        if '/test' in dp: continue
        for f in fs:
            if not f.endswith('.c'): continue
            t = open(os.path.join(dp, f), errors='replace').read()
            for m in re.finditer(r'^(?!static\b)[A-Za-z_][\w \*]*?\b(\w+)\s*\(([^;{)]*)\)\s*\{', t, re.M):
                if m.group(1) in want and m.group(1) not in res:
                    a = m.group(2).strip()
                    res[m.group(1)] = 0 if a in ('', 'void') else a.count(',') + 1
    return res

CTOR_DOC = '''
/* The static-constructor table __xc_a..__xc_z (0x%X-0x%X), walked by the CRT (0x206E5B) after the C initialisers
 * (__xi at 0x36CD10: CRT, not needed) and XAPI's list (0x36C8A0 via 0x206EB3: not needed). Library entries (CRT,
 * DirectSound, XPP, XGRAPHICS) are left out. Each game entry, in order: its C if the initialiser itself is decompiled;
 * else what tools/gen_relocs.py read from its code (CTOR(OBJ), a LINK_ENTITY_TO_CLASS registration, plain moves; the
 * atexit destructors are not registered: the game never returns on the Vita); else it is logged and skipped, unless
 * PLAT_CTORS_STRICT is defined (then its stub stops the run like any other missing function). */
void plat_run_static_ctors(void)
{
    unsigned skipped = 0;
'''

APPLY = '''};

/* patch xdata in place: call once, first thing at start-up */
void plat_apply_relocs(void)
{
    uint32_t delta = (uint32_t)(uintptr_t)xdata_start - 0x%XU;
    unsigned i;
    for (i = 0; i < sizeof reloc_data / sizeof reloc_data[0]; i++) *(uint32_t *)(xdata_start + reloc_data[i]) += delta;
    for (i = 0; i < sizeof reloc_func / sizeof reloc_func[0]; i++) *(uint32_t *)(xdata_start + reloc_func[i].off) = (uint32_t)(uintptr_t)reloc_func[i].to;
    plat_log("relocs: %%u data pointers, %%u function pointers patched\\n", (unsigned)(sizeof reloc_data / sizeof reloc_data[0]), (unsigned)(sizeof reloc_func / sizeof reloc_func[0]));
}
'''

def run(done, defname, named, defined, libc, game, out):
    """called by gen_skeleton.py with its tables: done {addr: header name}, defname {addr: defined C name},
    named {name: addr}, defined (C names), libc (native names), game (functions.tsv rows 0x12000..0x240220)"""
    d = load_image()
    funcs = {int(r['addr'], 16): int(r['size']) for r in csv.DictReader(open(ROOT + '/ghidra/export/functions.tsv'), delimiter='\t')}
    gameset = set(int(r['addr'], 16) for r in game)
    xapi = {}
    for l in open(ROOT + '/docs/xapi_names.tsv'):
        f = l.rstrip('\n').split('\t')
        if len(f) >= 2 and re.fullmatch(r'[0-9A-Fa-f]{6}', f[0]) and re.fullmatch(r'\w+', f[1]): xapi[int(f[0], 16)] = f[1]
    byaddr = collections.defaultdict(list)
    for n, a in sorted(named.items()): byaddr[a].append(n)
    for a, n in xapi.items(): byaddr[a].append(n)
    # function starts Ghidra missed but the decompiled C names by its header comment (030FB0 CL_ParseRoomType in
    # cl_parsefuncs[]: a 12-byte table, so no vtable run marked it; left raw, the client jumped to 0x30FB0 when a map
    # sent svc_roomtype - de_training, round 20)
    extra = [a for a in defname if TEXT_LO <= a < TEXT_HI and a not in funcs]
    relocs, stats, review = classify(d, funcs, extra_starts=extra, named_globals=[a for a in named.values() if XDATA_LO <= a < XDATA_HI])
    gen_stubs = {}   # symbol -> addr  (stubs generated in relocs.c)
    def thunk_to(a):
        """mov eax, [esp+4]; jmp X: the cdecl export of a function that takes its one argument in eax (LINK_ENTITY_TO_CLASS
        exports jump to the register-convention GetClassPtr helper); its C takes the argument normally, so X's C serves"""
        o = a - B
        if d[o:o + 5] != b'\x8b\x44\x24\x04\xe9': return None
        t = (a + 9 + struct.unpack_from('<i', d, o + 5)[0]) & 0xFFFFFFFF
        n = defname.get(t) or (done.get(t) if done.get(t) in defined else None)
        return n
    def resolve(a, gap=False):
        if a in defname: return defname[a]
        if a not in done and thunk_to(a): return thunk_to(a)
        if a in done and done[a] in defined: return done[a]
        for n in byaddr.get(a, []):
            if n in defined or n in libc: return n
        if a in gameset and a not in done: return 'FUN_%08x' % a
        for n in byaddr.get(a, []):
            if a < XDATA_LO and n not in defined and n not in libc and (a not in done or a not in defname): return n   # gen_skeleton's named stub
        s = ('FUN_%08x' if gap else 'RELOC_FN_%06X') % a
        gen_stubs[s] = a
        return s
    def isdec(a): return a in defname or (a in done and done[a] in defined)
    def cval(v):
        """C expression for a 32-bit value found in code: a function, a data address, or a number"""
        if v in funcs: return '(uint32_t)(uintptr_t)%s' % resolve(v)
        if XDATA_LO <= v < XDATA_HI: return '(uint32_t)(uintptr_t)XD(0x%X)' % v
        return '0x%XU' % v
    ftab = []; dtab = []; kinds = collections.Counter()
    for va, kind, v, forced in relocs:
        if kind == 'data': dtab.append(va - XDATA_LO); continue
        sym = forced or resolve(v, kind == 'gapfunc')
        kinds['decompiled' if isdec(v) or sym in defined else 'native' if sym in libc else 'stub'] += 1
        ftab.append((va - XDATA_LO, sym, v))
    # kernel imports: the IAT slots
    kimp = []
    for l in open(ROOT + '/docs/kernel_imports.tsv'):
        f = l.split()
        if len(f) >= 3 and re.fullmatch(r'[0-9A-Fa-f]{6}', f[0]): kimp.append((int(f[0], 16), int(f[1]), f[2]))
    # static constructors
    ctors = []
    for a in static_ctors(d):
        if a in (0, 0xFFFFFFFF): continue
        if not (TEXT_LO <= a < LIB_LO or 0x23C800 <= a < 0x23F330): ctors.append((a, 'lib', None)); continue
        dec = decode_ctor(d, a)
        if isdec(a): ctors.append((a, 'call', resolve(a)))
        elif dec is None: ctors.append((a, 'missing', None))
        elif dec[0] == 'ctor' and dec[3] >= LIB_LO: ctors.append((a, 'lib', dec))
        else: ctors.append((a, dec[0], dec))
    nparams = c_params([resolve(c[2][3]) for c in ctors if c[1] == 'ctor'] + ['ExportTable_Get', 'ExportTable_Insert'])
    body = [CTOR_DOC % (XC_LO, XC_HI)]   # the static-constructor function, written after the declarations it needs
    ccount = collections.Counter()
    for a, kind, dec in ctors:
        if kind == 'lib': body.append('    /* %06X: library */\n' % a); ccount[kind] += 1; continue
        if kind == 'atexit': body.append('    /* %06X: atexit(destructor) only */\n' % a); ccount[kind] += 1; continue
        if kind == 'call': body.append('    ((void (*)(void))%s)();   /* %06X */\n' % (dec, a)); ccount[kind] += 1; continue
        if kind == 'movs':
            body.append('    /* %06X:%s */\n' % (a, '' if dec[1] else ' nothing to do'))
            for dst, (sk, sv) in dec[1]:
                src = '*(uint32_t *)XD(0x%X)' % sv if sk == 'mem' else cval(sv)
                body.append('    *(uint32_t *)XD(0x%X) = %s;\n' % (dst, src))
            ccount[kind] += 1; continue
        if kind == 'ctor':
            sym = resolve(dec[3])
            if isdec(dec[3]) and nparams.get(sym) == 1:
                obj = '(void *)XD(0x%X)' % dec[2] if XDATA_LO <= dec[2] < XDATA_HI else '(void *)0x%X' % dec[2]
                body.append('    ((void (*)(void *))%s)(%s);   /* %06X: %s = %06X, call %06X */\n' % (sym, obj, a, dec[1], dec[2], dec[3]))
                ccount['ctor (callable)'] += 1; continue
            what = 'ctor %06X on %06X%s' % (dec[3], dec[2], '' if not isdec(dec[3]) else ': its C does not take one parameter')
        elif kind == 'link':
            if isdec(0xC25D0) and isdec(0xC2980) and nparams.get(resolve(0xC2980)) == 3:
                body.append('    { struct { const void *name, *fn; } p = { XD(0x%X), (const void *)%s }; char r[8];   /* %06X: LINK_ENTITY_TO_CLASS */\n'
                            '      ((void *(*)(void *, const void *, void *))%s)(((void *(*)(void))%s)(), &p, r); }\n'
                            % (dec[1], resolve(dec[2]), a, resolve(0xC2980), resolve(0xC25D0)))
                ccount['link (callable)'] += 1; continue
            what = 'export %06X' % dec[2]
        else: what = 'initialiser'
        ccount[kind + ' (not decompiled)'] += 1
        body.append('#ifdef PLAT_CTORS_STRICT\n    ((void (*)(void))%s)();\n#else\n    plat_log("static ctor %06X (%s) not decompiled: skipped\\n"); skipped++;\n#endif\n' % (resolve(a), a, what))
    body.append('    plat_log("static ctors: %d game entries, %%u skipped\\n", skipped);\n}\n' % len([c for c in ctors if c[1] != 'lib']))
    # kernel imports
    kslots = []; kdefs = []
    for va, ordn, name in kimp:
        if name in defined or name in libc: kslots.append((va, name)); continue
        if name in KDATA: kdefs.append('static uint32_t kimp_%s[64];   /* data export: zeroed */\n' % name)
        else: kdefs.append('static void kimp_%s(void) { kimp_missing("%s", %d); }\n' % (name, name, ordn))
        kslots.append((va, 'kimp_' + name))
    # declarations: every symbol as an incomplete object (the tables need only its address; no clash with real types)
    btxt = ''.join(body)
    syms = set(s for _, s, _ in ftab) | set(s for _, s in kslots if not s.startswith('kimp_'))
    syms |= set(re.findall(r'\(\(void \*?\(\*\)\([^)]*\)\)(\w+)\)', btxt))
    syms |= set(re.findall(r'\(uintptr_t\)(\w+)', btxt)) | set(re.findall(r'\(const void \*\)(\w+)', btxt))
    syms -= {'XD'}
    w = open(out + '/relocs.c', 'w')
    w.write('/* generated by tools/gen_relocs.py (run by tools/gen_skeleton.py): pointers inside the original data image.\n'
            ' * %d function pointers, %d data pointers, %d kernel import slots, %d game static initialisers.\n'
            ' * Statistics and the list of doubtful words: port/gen/relocs_stats.txt. Corrections: port/reloc_overrides.tsv. */\n'
            '#include <stdint.h>\n#include "decomp_missing.h"\nvoid plat_log(const char *fmt, ...);\nextern unsigned char xdata_start[];\n'
            '#define XD(va) (xdata_start + ((va) - 0x%XU))\n' % (len(ftab), len(dtab), len(kimp), len([c for c in ctors if c[1] != 'lib']), XDATA_LO))
    for s in sorted(syms):
        if s not in gen_stubs: w.write('extern char %s[];\n' % s)
    for s, a in sorted(gen_stubs.items()):
        w.write('__attribute__((weak)) void %s(void) { decomp_missing(0x%06X); }\n' % (s, a))
    w.write('\n/* kernel imports (the IAT at 0x%X): native where src/platform has the name, else a stub naming the import */\n'
            'static void kimp_missing(const char *name, unsigned ord)\n{\n    plat_log("stopped: kernel import %%s (ordinal %%u) has no Vita version\\n", name, ord);\n    decomp_missing(0x3210C0);\n}\n' % IAT_LO)
    w.write(''.join(kdefs))
    w.write('\nstatic const struct { uint32_t off; const void *to; } reloc_func[%d] = {\n' % (len(ftab) + len(kslots)))
    for va, s in kslots: w.write('    { 0x%X, %s },\n' % (va - XDATA_LO, s))
    for off, s, v in ftab: w.write('    { 0x%X, %s },   /* %06X */\n' % (off, s, v))
    w.write('};\n\n/* words that point into the data image: += xdata_start - 0x%X */\nstatic const uint32_t reloc_data[%d] = {\n' % (XDATA_LO, len(dtab)))
    for i in range(0, len(dtab), 8): w.write('    ' + ', '.join('0x%X' % o for o in dtab[i:i + 8]) + ',\n')
    w.write(APPLY % XDATA_LO)
    w.write(btxt)
    w.close()
    print('relocs: %d function pointers (%s), %d data pointers, %d IAT slots (%d native); static ctors: %s'
          % (len(ftab), ', '.join('%s %d' % kv for kv in sorted(kinds.items())), len(dtab), len(kslots),
             len([1 for _, s in kslots if not s.startswith('kimp_')]), ', '.join('%s %d' % kv for kv in sorted(ccount.items()))))
    with open(out + '/relocs_stats.txt', 'w') as f:
        f.write('# tools/gen_relocs.py statistics (slots scanned: .rdata, .data, .data1)\n')
        for k, v in sorted(stats.items()): f.write('%-48s %d\n' % (k, v))
        for k, v in sorted(kinds.items()): f.write('%-48s %d\n' % ('function pointer target ' + k, v))
        for k, v in sorted(ccount.items()): f.write('%-48s %d\n' % ('static ctor ' + k, v))
        f.write('\n# review: slot value reason (candidates left alone, and data pointers relocated on alignment alone)\n')
        for va, v, why in review: f.write('%06X\t%08X\t%s\n' % (va, v, why))

if __name__ == '__main__':
    d = load_image()
    funcs = {int(r['addr'], 16): int(r['size']) for r in csv.DictReader(open(ROOT + '/ghidra/export/functions.tsv'), delimiter='\t')}
    relocs, stats, review = classify(d, funcs)
    for k, v in sorted(stats.items()): print('%-48s %d' % (k, v))
    if '--review' in sys.argv:
        for va, v, why in review: print('%06X\t%08X\t%s' % (va, v, why))
