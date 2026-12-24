#!/usr/bin/env python3
"""proto_tables.py: stage 6 of tools/proto_check.py (--tables): calls through function-pointer tables.

The C calls through a table by its struct type (enginefuncs_t, cl_enginefunc_t, DLL_FUNCTIONS, the event / efx / net /
triangle APIs, the interface vtables ...) or through a virtual-call wrapper with a slot number (V_Class_Method in
classes_c2.h, VFN(obj, off, ret, args) in the weapon headers).  What sits in each slot on the Vita is:
  - for tables in the original data image: the C function relocs.c puts there (port/gen/relocs.c reloc_func), or, for a
    pointer to another table, the table that pointer leads to (the word in ref/cs_image.bin, followed recursively);
  - for tables the original code fills at run time (cl_funcs, ...): the function a `mov dword ptr [slot], offset` in the
    original code stores there; the same stores of data addresses give the vtable pointers constructors set and the
    interface pointers start-up code sets (g_pFileSystem = &obj), so a walk through `obj->vtbl->Slot` reaches the vtable (all functions of ghidra/export/functions.tsv, disassembled once, cached);
  - for tables that are copies of another (gEngfuncs <- cl_enginefuncs, g_engfuncs <- g_engfuncsExportedToDlls): COPIES.
The struct layouts and slot types come from gcc itself: every Vita source compiled with -g -O0 (build/proto/dbg, cached)
and read with pyelftools; every global declared in a source whose name is a symbol of port/gen/xdata.S is a root, with
the type that source gives it.  Each slot's function-pointer type is compared with the C definition of the function
in the slot, with the same kinds and rules as stage 1 (proto_check.compatible).
For the slot-number wrappers: every vtable symbol (`*_vtbl`, `*_vftable`, `*_vtable` in xdata.S) whose slot N holds a
function named `<Class>_<Method>` with the wrapper's method name is an override the wrapper can reach; each is compared.
Needs pyelftools (pip install pyelftools) and capstone."""
import os, re, struct, json, subprocess, collections, concurrent.futures as cf

XBASE, XEND, IMGB = 0x3210C0, 0x807FE0, 0xFFF8
COPIES = {0x5430E8: 0x371610,      # gEngfuncs (client) <- cl_enginefuncs, copied by Initialize
          0x527AA0: 0x379D48}      # g_engfuncs (game dll) <- g_engfuncsExportedToDlls, copied by GiveFnptrsToDll

def load_image(root):
    img = open(root + '/ref/cs_image.bin', 'rb').read()
    def word(va):
        o = va - IMGB
        return struct.unpack('<I', img[o:o + 4])[0] if 0 <= o and o + 4 <= len(img) else None
    return img, word

def xdata_symbols(root):
    S = open(root + '/port/gen/xdata.S').read()
    return {n: int(o, 16) + XBASE for n, o in re.findall(r'\.set (\w+), xdata_start \+ 0x([0-9A-Fa-f]+)', S)}

def reloc_funcs(root):
    R = open(root + '/port/gen/relocs.c').read()
    return {int(o, 16) + XBASE: t for o, t in re.findall(r'\{ 0x([0-9A-Fa-f]+), (\w+) \}', R)}

def code_stores(root, out):
    """{slot VA: function start or data address} from `mov dword ptr [abs], imm` in the original code (cached in out)"""
    if os.path.exists(out) and os.path.getmtime(out) >= os.path.getmtime(root + '/ghidra/export/functions.tsv'):
        return {int(k): v for k, v in json.load(open(out)).items()}
    import capstone
    img = open(root + '/ref/cs_image.bin', 'rb').read()
    fns = []
    for l in open(root + '/ghidra/export/functions.tsv'):
        p = l.split('\t')
        if p[0] == 'addr': continue
        fns.append((int(p[0], 16), int(p[1])))
    starts = {a for a, n in fns}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rx = re.compile(r'^dword ptr \[0x([0-9a-f]+)\], 0x([0-9a-f]+)$')
    res = {}
    for a, n in fns:
        for i in md.disasm(img[a - IMGB:a - IMGB + n], a):
            if i.mnemonic != 'mov': continue
            m = rx.match(i.op_str)
            if m:
                slot, val = int(m.group(1), 16), int(m.group(2), 16)
                if (val in starts or XBASE <= val < XEND) and XBASE <= slot < XEND: res.setdefault(slot, val)   # a function, or a table / object (vtable pointers set by constructors)
    json.dump({str(k): v for k, v in res.items()}, open(out, 'w'))
    return res

def function_names(root):
    """address -> the C name gen_skeleton links there (symbols.ld `name = target`, functions.tsv names, comments)"""
    names = {}
    for l in open(root + '/ghidra/export/functions.tsv'):
        p = l.split('\t')
        if p[0] != 'addr': names[int(p[0], 16)] = p[2]
    return names

# ---- DWARF
def dbg_obj(args):
    root, src, out, cc, incs, newest = args
    if os.path.exists(out) and os.path.getmtime(out) >= max(os.path.getmtime(src), newest): return out
    r = subprocess.run([cc, '-c', '-g', '-O0', '-fsigned-char', '-w', '-std=gnu11', '-DPLATFORM_VITA',
                        '-Wno-error=incompatible-pointer-types', '-o', out] + incs + [src], cwd=root,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return out if r.returncode == 0 else None

def _strip(d):
    while d is not None and d.tag in ('DW_TAG_typedef', 'DW_TAG_const_type', 'DW_TAG_volatile_type', 'DW_TAG_restrict_type'):
        d = d.get_DIE_from_attribute('DW_AT_type') if 'DW_AT_type' in d.attributes else None
    return d

def dkind(d):
    d = _strip(d)
    if d is None: return 'v'
    t = d.tag
    if t == 'DW_TAG_base_type':
        enc, size = d.attributes['DW_AT_encoding'].value, d.attributes['DW_AT_byte_size'].value
        if enc == 4: return 'F' if size == 4 else 'D'
        return 'L' if size == 8 else 'I'
    if t in ('DW_TAG_pointer_type', 'DW_TAG_array_type'): return 'P'
    if t in ('DW_TAG_structure_type', 'DW_TAG_union_type'): return 'S'
    if t == 'DW_TAG_enumeration_type': return 'I'
    return '?'

def fnsig(sub):
    ret = dkind(sub.get_DIE_from_attribute('DW_AT_type')) if 'DW_AT_type' in sub.attributes else 'v'
    args = []
    for c in sub.iter_children():
        if c.tag == 'DW_TAG_formal_parameter': args.append(dkind(c.get_DIE_from_attribute('DW_AT_type')))
        elif c.tag == 'DW_TAG_unspecified_parameters': args.append('...')
    if 'DW_AT_prototyped' not in sub.attributes and not args: return None     # unprototyped: nothing to compare
    return (ret, tuple(args))

def walk(d, va, path, depth, ctx, seen):
    """visit every function-pointer slot of the object of type d at va"""
    d = _strip(d)
    if d is None or depth > 6: return
    if d.tag in ('DW_TAG_structure_type', 'DW_TAG_union_type'):
        for m in d.iter_children():
            if m.tag != 'DW_TAG_member' or 'DW_AT_type' not in m.attributes: continue
            if 'DW_AT_bit_size' in m.attributes: continue
            loc = m.attributes.get('DW_AT_data_member_location')
            off = loc.value if loc is not None and isinstance(loc.value, int) else 0
            nm = m.attributes['DW_AT_name'].value.decode() if 'DW_AT_name' in m.attributes else '?'
            walk(m.get_DIE_from_attribute('DW_AT_type'), va + off, path + '.' + nm, depth + 1, ctx, seen)
    elif d.tag == 'DW_TAG_array_type':
        el = d.get_DIE_from_attribute('DW_AT_type')
        es = _strip(el)
        size = es.attributes['DW_AT_byte_size'].value if es is not None and 'DW_AT_byte_size' in es.attributes else (4 if es is not None and es.tag == 'DW_TAG_pointer_type' else None)
        n = None
        for c in d.iter_children():
            if c.tag == 'DW_TAG_subrange_type':
                if 'DW_AT_upper_bound' in c.attributes and isinstance(c.attributes['DW_AT_upper_bound'].value, int): n = c.attributes['DW_AT_upper_bound'].value + 1
                elif 'DW_AT_count' in c.attributes: n = c.attributes['DW_AT_count'].value
                break
        if not size or not n or n > 4096: return
        for i in range(n): walk(el, va + i * size, '%s[%d]' % (path, i), depth + 1, ctx, seen)
    elif d.tag == 'DW_TAG_pointer_type':
        t = _strip(d.get_DIE_from_attribute('DW_AT_type')) if 'DW_AT_type' in d.attributes else None
        if t is None: return
        if t.tag == 'DW_TAG_subroutine_type':
            ctx['slot'](va, path, fnsig(t))
        elif t.tag in ('DW_TAG_structure_type', 'DW_TAG_union_type') and depth < 4:
            w = ctx['word'](va)
            if w is not None and XBASE <= w < XEND and (w, t.offset) not in seen:
                seen.add((w, t.offset))
                walk(t, w, path + '->', depth + 1, ctx, seen)

def tables_from_dwarf(objs, syms, ctx):
    from elftools.elf.elffile import ELFFile
    byva = {}
    for n, va in syms.items(): byva.setdefault(n, va)
    for o in objs:
        with open(o, 'rb') as f:
            elf = ELFFile(f)
            if not elf.has_dwarf_info(): continue
            dw = elf.get_dwarf_info()
            for cu in dw.iter_CUs():
                top = cu.get_top_DIE()
                for d in top.iter_children():
                    if d.tag != 'DW_TAG_variable' or 'DW_AT_name' not in d.attributes or 'DW_AT_type' not in d.attributes: continue
                    n = d.attributes['DW_AT_name'].value.decode()
                    if n not in byva: continue
                    va = byva[n]
                    va = COPIES.get(va, va)
                    ctx['where'] = os.path.basename(o)[:-2].replace('__', '/')
                    walk(d.get_DIE_from_attribute('DW_AT_type'), va, n, 0, ctx, set())

# ---- slot-number wrappers (classes_c2.h V_*, VFN macros)
def wrappers(root):
    """[(class or None, method, slot, ret type text, [arg type texts], where)]"""
    out = []
    for dp, dn, fs in os.walk(root + '/src'):
        if '/src/test' in dp + '/': continue
        for f in fs:
            if not f.endswith(('.h', '.c')): continue
            p = os.path.join(dp, f); rel = os.path.relpath(p, root)
            for ln, l in enumerate(open(p, errors='replace'), 1):
                m = re.search(r'static inline .*?\bV_(\w+?)_(\w+)\(.*?\(\((.+?) \(THISCALL \*\)\((.*?)\)\)\(\*\(void \*\*\*\)self\)\[(\d+)\]\)', l)
                if m:
                    out.append((m.group(1), m.group(2), int(m.group(5)), m.group(3), [a.strip() for a in m.group(4).split(',')], '%s:%d' % (rel, ln)))
                    continue
                m = re.search(r'#define (\w+)\(.*?\)\s+VFN\(\w+, (0x[0-9A-Fa-f]+|\d+), ([^,]+), ([^)]*)\)', l)
                if m:
                    args = ['void *'] + [a.strip() for a in m.group(4).split(',') if a.strip()]
                    out.append((None, m.group(1), int(m.group(2), 0) // 4, m.group(3).strip(), args, '%s:%d' % (rel, ln)))
    return out

def hierarchy(root):
    """class -> base, from `class NAME [: BASE]` lines of src/dlls/fields_c2*.txt"""
    import glob
    h = {}
    for f in glob.glob(root + '/src/dlls/fields_c2*.txt'):
        for l in open(f, errors='replace'):
            m = re.match(r'class (\w+)\s*(?::\s*(\w+))?', l)
            if m: h[m.group(1)] = m.group(2) or h.get(m.group(1))
    return h

def derives(h, c, base):
    seen = set()
    while c and c not in seen:
        if c == base: return True
        seen.add(c); c = h.get(c)
    return False
