#!/usr/bin/env python3
"""difftest.py: run an original function of the image and its decompiled C side by side in Unicorn (x86-32) with the
same inputs and compare the results.  The decompiled sources are built with gcc -m32 -ffreestanding and linked flat
at 0x10000000 in the same address space as the image (build/decomp.elf, tools/build_test.sh).

A test (tests/test_*.py) defines CASES = [dict(orig=0x240220, new='Vec3TransformRowMat4', conv='stdcall',
args=lambda rng, mem: [...], out=[(addr, nbytes, 'f32')], ret='eax'|'st0'|None, n=200)]."""
import sys, struct, random, subprocess, importlib.util, math, os
from unicorn import *
from unicorn.x86_const import *
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = open(ROOT + '/ref/cs_image.bin', 'rb').read(); IB = 0xFFF8
SCRATCH = 0x0C000000; STACK_TOP = 0x0E000000; RET = 0x0F000000; CODE = 0x10000000
# a stub that ends the run on purpose (a longjmp, a fatal exit) calls emu_stop: remember it, so that strict mode can
# tell that stop from the instruction / time limit
_emu_stop0 = Uc.emu_stop
def _emu_stop(self):
    self._p4_stopped = True
    return _emu_stop0(self)
Uc.emu_stop = _emu_stop
def syms(elf):
    out = {}
    for l in subprocess.run(['nm', elf], capture_output=True, text=True).stdout.split('\n'):
        p = l.split()
        if len(p) == 3: out[p[2].split('@')[0].lstrip('_')] = int(p[0], 16)
    return out
class Machine:
    def __init__(self, elf):
        self.u = Uc(UC_ARCH_X86, UC_MODE_32)
        self.u.mem_map(0, 0x08200000); self.u.mem_write(IB, IMG)
        self.u.mem_map(SCRATCH, 0x01000000); self.u.mem_map(STACK_TOP - 0x100000, 0x100000)
        self.u.mem_map(RET, 0x1000); self.u.mem_write(RET, b'\xf4')
        data = open(elf, 'rb').read()
        self.u.mem_map(CODE, 0x01000000)
        for l in subprocess.run(['readelf', '-lW', elf], capture_output=True, text=True).stdout.split('\n'):
            p = l.split()
            if p and p[0] == 'LOAD':
                off, va, fsz = int(p[1], 16), int(p[2], 16), int(p[4], 16)
                self.u.mem_write(va, data[off:off + fsz])
        self.sym = syms(elf)
        self.snap = self.u.context_save()
        # only writable game data is restored between cases (.data .. .XTLID), plus the scratch area
        self.mem0 = bytes(self.u.mem_read(0x36C000, 0x808000 - 0x36C000))
        # strict (the default; DIFFTEST_STRICT=0 turns it off): a call that stops at the instruction or time limit
        # (instead of returning) is an error, not a result to compare (two runs cut off at the same place would
        # otherwise pass)
        self.strict = os.environ.get('DIFFTEST_STRICT', '1') != '0'
        self.cur = None; self.calltime = {}          # (file, function) -> longest call in seconds
        # DIFFTEST_INSCOUNT=1: cases with insns=True report the instructions of their last original and C call
        # (tools/inscount.py: a native block hook, cheap enough for whole-map loads)
        self.inscount = None; self.counts = []; self.count_now = False
        if os.environ.get('DIFFTEST_INSCOUNT'):
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            from inscount import InsCount; self.inscount = InsCount(self.u)
    def reset(self):
        self.u.mem_write(0x36C000, self.mem0)
        self.u.mem_write(SCRATCH, b'\0' * 0x10000)
    def call(self, addr, args, regs=None):
        u = self.u; sp = STACK_TOP - 0x1000
        for a in reversed(args): sp -= 4; u.mem_write(sp, struct.pack('<I', a & 0xFFFFFFFF))
        sp -= 4; u.mem_write(sp, struct.pack('<I', RET))
        for r in (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP): u.reg_write(r, 0)
        for k, v in (regs or {}).items(): u.reg_write(k, v & 0xFFFFFFFF)
        u.reg_write(UC_X86_REG_ESP, sp)
        u.reg_write(UC_X86_REG_FPCW, 0x027F)   # MSVC default: 53-bit precision, exceptions masked (a test's fldcw must not leak into the next)
        u.reg_write(UC_X86_REG_FPSW, 0); u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)   # empty x87 stack: st0 returns must not pile up across calls
        # (a case may raise it: Machine.limit = (timeout us, instructions)).  50M instructions take about a second; the
        # 30-s timeout is only a backstop, so that a loaded machine (shared CPUs) does not turn a slow call into an error
        tmo, cnt = getattr(self, "limit", (30_000_000, 50_000_000))
        import time as _t; t0 = _t.time()
        u._p4_stopped = False
        ic = self.inscount if getattr(self, 'count_now', False) else None
        if ic: ic.start()
        try: u.emu_start(addr, RET, timeout=tmo, count=cnt)
        finally:
            if ic: self.counts.append((addr, ic.stop()))
        dt = _t.time() - t0
        if self.cur and dt > self.calltime.get(self.cur, 0): self.calltime[self.cur] = dt
        if getattr(self, 'strict', False) and u.reg_read(UC_X86_REG_EIP) != RET and not u._p4_stopped:   # stopped by the limit, not by the return or a stub
            raise RuntimeError('call %08X stopped at %08X before returning (%s limit)' % (addr, u.reg_read(UC_X86_REG_EIP), 'time (%.1f s)' % dt if dt >= tmo / 1e6 * 0.95 else 'instruction (%d)' % cnt))
        return u.reg_read(UC_X86_REG_EAX)
REG = {'eax': UC_X86_REG_EAX, 'ecx': UC_X86_REG_ECX, 'edx': UC_X86_REG_EDX, 'ebx': UC_X86_REG_EBX, 'esi': UC_X86_REG_ESI, 'edi': UC_X86_REG_EDI, 'ebp': UC_X86_REG_EBP}
def f32(b): return struct.unpack('<%df' % (len(b) // 4), b)
def close(a, b, rel=2e-6):
    if math.isnan(a) and math.isnan(b): return True
    return a == b or abs(a - b) <= rel * max(1.0, abs(a), abs(b))
def run_case(m, c, rng):
    bad = 0
    for i in range(c.get('n', 200)):
        seed = rng.random()
        res = []
        for which in ('orig', 'new'):
            m.reset(); r = random.Random(seed)
            args = c['args'](r, m.u)
            addr = c['orig'] if which == 'orig' else m.sym[c['new']]
            regs = None
            if which == 'orig' and 'orig_regs' in c:   # LTCG register arguments: {register: argument index}, the rest on the stack
                regs = {REG[k]: args[i] for k, i in c['orig_regs'].items()}
                args = [a for i, a in enumerate(args) if i not in c['orig_regs'].values()]
            eax = m.call(addr, args, regs)
            outs = [bytes(m.u.mem_read(a, n)) for a, n, k in c.get('out', [])]
            res.append((eax if c.get('ret') == 'eax' else (eax & 0xFF) if c.get('ret') == 'eax_lo8' else None, outs))
        (e1, o1), (e2, o2) = res
        ok = e1 == e2
        for (a, n, k), x, y in zip(c.get('out', []), o1, o2):
            if k == 'f32': ok = ok and all(close(p, q) for p, q in zip(f32(x), f32(y)))
            else: ok = ok and x == y
        if not ok:
            bad += 1
            if bad <= 3: print('  mismatch case %d: eax %s / %s, out %s / %s' % (i, e1, e2, [f32(x) if k == 'f32' else x.hex() for (a, n, k), x in zip(c.get('out', []), o1)], [f32(y) if k == 'f32' else y.hex() for (a, n, k), y in zip(c.get('out', []), o2)]))
    return bad
def main():
    if len(sys.argv) == 1:   # whole suite: one process per test file, so no file sees another's leftover patches or state
        tests = sorted(f for f in os.listdir(ROOT + '/tests') if f.startswith('test_') and f.endswith('.py'))
        # run the files in parallel (DIFFTEST_JOBS, default: CPU count), printing each file's output in order
        jobs = int(os.environ.get('DIFFTEST_JOBS', os.cpu_count() or 1)); rc = 0; run = []; pend = list(tests)
        import collections; done_out = {}
        while pend or run:
            while pend and len(run) < jobs:
                t = pend.pop(0); run.append((t, subprocess.Popen([sys.executable, '-B', os.path.abspath(__file__), t], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)))
            t, p = run.pop(0); out = p.communicate()[0]; rc |= p.returncode
            sys.stdout.write(out.decode(errors='replace')); sys.stdout.flush()
        sys.exit(1 if rc else 0)
    elf = ROOT + '/build/decomp.elf'; m = Machine(elf); total = 0
    sys.path.insert(0, ROOT + "/tests")
    tests = sys.argv[1:] or sorted(f for f in os.listdir(ROOT + '/tests') if f.startswith('test_') and f.endswith('.py'))
    for t in tests:
        spec = importlib.util.spec_from_file_location(t[:-3], ROOT + '/tests/' + os.path.basename(t)); mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
        for c in mod.CASES:
            m.cur = (t, c['new'])
            m.counts = []; m.count_now = bool(m.inscount and (c.get('insns') or os.environ.get('DIFFTEST_INSCOUNT') == 'all'))
            try:
                bad = c['run'](m, c, random.Random(1)) if 'run' in c else run_case(m, c, random.Random(1))
                extra = (' [%s]' % c['label'] if c.get('label') else '')
                if c.get('_insns'): extra += ' insns orig %s C %s' % (c['_insns'].get('orig', '-'), c['_insns'].get('new', '-'))
                elif m.count_now:
                    o = [n for a, n in m.counts if a == c['orig']]; w = [n for a, n in m.counts if a == m.sym.get(c['new'])]
                    extra += ' insns orig %s C %s' % (max(o) if o else '-', max(w) if w else '-')
                print('%-40s %06X -> %-28s %s%s' % (t, c['orig'], c['new'], 'ok (%d cases)' % c.get('n', 200) if not bad else '%d MISMATCHES' % bad, extra))
            except Exception as x:
                if not m.strict: raise
                bad = 1; print('%-40s %06X -> %-28s ERROR %s%s' % (t, c['orig'], c['new'], str(x)[:200], ' [%s]' % c['label'] if c.get('label') else ''))
            m.count_now = False
            total += bad
    if os.environ.get('DIFFTEST_STATS'):         # the longest call of each function (seconds), for docs/strict_suite.md
        with open(os.environ['DIFFTEST_STATS'], 'a') as f:
            for (t, n), dt in sorted(m.calltime.items()): f.write('%s\t%s\t%.3f\n' % (t, n, dt))
    sys.exit(1 if total else 0)
if __name__ == '__main__': main()
