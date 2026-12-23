#!/usr/bin/env python3
"""layout_check.py: compile every source for x86 (gcc -m32) and ARM (arm-none-eabi-gcc) with debug info and list the structures whose
member offsets or size differ (64-bit members: 4-byte aligned on x86-32, 8-byte on ARM).  Needs pyelftools and arm-none-eabi-gcc."""
import subprocess, sys, os, glob, tempfile, concurrent.futures as cf
from elftools.elf.elffile import ELFFile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(ROOT)
src = [f for f in subprocess.run(['git', 'ls-files', 'src'], capture_output=True, text=True).stdout.split() if f.endswith('.c') and not f.startswith(('src/test/', 'src/platform/'))]
inc = ['-I' + d for d in sorted({os.path.dirname(f) for f in subprocess.run(['git', 'ls-files', 'src'], capture_output=True, text=True).stdout.split() if f.endswith('.h') or f.endswith('.inc')} | {'src/dlls'}) if not d.startswith('src/test')]
C = {'x86': ['gcc', '-m32', '-ffreestanding'], 'arm': ['arm-none-eabi-gcc', '-mcpu=cortex-a9', '-mfpu=neon', '-mfloat-abi=hard', '-fsigned-char']}
tmp = tempfile.mkdtemp()
def layouts(f, k):
    o = '%s/%s_%s.o' % (tmp, f.replace('/', '_'), k)
    r = subprocess.run(C[k] + ['-w', '-g', '-O0', '-std=gnu11', '-fno-eliminate-unused-debug-types', '-D_Static_assert(...)=', '-Dstatic_assert(...)='] + inc + ['-c', f, '-o', o], capture_output=True, text=True)
    if r.returncode: return None, r.stderr.split('\n')[0]
    out = {}
    with open(o, 'rb') as h:
        dw = ELFFile(h).get_dwarf_info()
        for cu in dw.iter_CUs():
            names = {}
            for d in cu.iter_DIEs():
                if d.tag == 'DW_TAG_typedef' and 'DW_AT_type' in d.attributes: names.setdefault(d.attributes['DW_AT_type'].value + cu.cu_offset, d.attributes['DW_AT_name'].value.decode())
            for d in cu.iter_DIEs():
                if d.tag in ('DW_TAG_structure_type', 'DW_TAG_union_type') and 'DW_AT_byte_size' in d.attributes:
                    n = names.get(d.offset) or (d.attributes['DW_AT_name'].value.decode() if 'DW_AT_name' in d.attributes else None)
                    m = tuple((c.attributes['DW_AT_name'].value.decode() if 'DW_AT_name' in c.attributes else '', c.attributes['DW_AT_data_member_location'].value if 'DW_AT_data_member_location' in c.attributes else 0) for c in d.iter_children() if c.tag == 'DW_TAG_member')
                    if n: out[n] = (d.attributes['DW_AT_byte_size'].value, m, d.attributes['DW_AT_decl_line'].value if 'DW_AT_decl_line' in d.attributes else 0)
    os.unlink(o); return out, None
def one(f):
    a, e1 = layouts(f, 'x86'); b, e2 = layouts(f, 'arm')
    if a is None or b is None: return f, None, e1 or e2
    return f, [(n, a[n], b[n]) for n in a if n in b and a[n][:2] != b[n][:2]], None
seen = {}; bad = 0
with cf.ThreadPoolExecutor(2) as ex:
    for f, d, e in ex.map(one, src):
        if d is None: print('does not compile: %s: %s' % (f, e)); bad = 1; continue
        for n, x, y in d: seen.setdefault((n, x, y), []).append(f)
for (n, x, y), fs in sorted(seen.items(), key=lambda q: q[0][0]):
    k = next(((p[0], p[1], q[1]) for p, q in zip(x[1], y[1]) if p != q), ('size', x[0], y[0])); print('%-26s size %X / %X, first difference %s %X / %X  (%s%s)' % (n, x[0], y[0], *k, fs[0], ' +%d' % (len(fs) - 1) if len(fs) > 1 else '')); bad = 1
print('%d sources, %d structures differ' % (len(src), len(seen))); sys.exit(bad)
