"""c2lib: test harness of the game-DLL modules (chat2).  See docs/C2_GUIDE.md.

A test file (tests/test_<module>_c2N.py) does
    from c2lib import *
    def _setup(e): p = e.player(); return [p]          # returns the C arguments
    CASES = [case('BuyZoneIcon_Set', _setup)]
The function's address and calling convention come from its line in src/test/sigs_c2*.txt.  For every case the original
and the C run with identical memory; compared are: the return value, every byte of the game's writable data and of the
scratch memory that either side wrote, and the ordered list of calls to stubs / engine functions / fake virtuals with
their arguments.  Coverage of the original's instructions is measured; a case below mincov (70 %) fails."""
import sys, struct, random, math, os, csv, re, bisect
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'tools'))
from unicorn import *
from unicorn.x86_const import *
import capstone
import difftest as _d
import gen_c2
from engfuncs_c2 import ENGFUNCS
assert len(ENGFUNCS) == 146
ROOT, IMG, IB, RET = _d.ROOT, _d.IMG, _d.IB, _d.RET
R = _d.REG
SIGS = gen_c2.load_sigs(); CLASSES, VIRTUALS, _ = gen_c2.load_classes()
VIRTUALS = [(c, s, 'f' if r == 'x' else r, n, a) for c, s, r, n, a in VIRTUALS]   # x: a float result (st0) that the Vita C returns as double
VT_BY_NAME = {(v[0], v[3]): v for v in VIRTUALS}
SCR = 0x0C000000; SCR_END = SCR + 0x00E00000; FAKE = SCR + 0x00F00000     # allocations; fake code addresses
DATA0, DATA1 = 0x36C000, 0x808000
STK0, STK1 = _d.STACK_TOP - 0x100000, _d.STACK_TOP
G_ENGFUNCS, G_GLOBALS, G_STRBASE, G_GAMERULES = 0x527AA0, 0x527CE8, 0x3791EC, 0x552ADC
PG = 0x1000
def f2i(x): return struct.unpack('<I', struct.pack('<f', x))[0]
def i2f(x): return struct.unpack('<f', struct.pack('<I', x & 0xFFFFFFFF))[0]
def fclose(a, b, tol=4e-6, atol=0.0):
    if a == b or (math.isnan(a) and math.isnan(b)): return True
    if math.isnan(a) or math.isnan(b) or math.isinf(a) or math.isinf(b): return False
    return abs(a - b) <= max(tol * max(abs(a), abs(b)), atol)
class Fault(Exception): pass
class M:
    """one unicorn machine, dirty pages tracked"""
    def __init__(self):
        self.m = _d.Machine(ROOT + '/build/decomp.elf'); self.u = self.m.u; self.sym = self.m.sym
        u = self.u; self.dirty = set(); self.act = {}; self.mem0 = {}
        self.name_at = {}
        for n, a in self.sym.items(): self.name_at.setdefault(a, n)
        self.orig_of = {self.sym[n]: s[0] for n, s in SIGS.items() if n in self.sym}
        self.u.mem_write(FAKE, b'\xf4' * 0x10000)
        u.hook_add(UC_HOOK_MEM_WRITE, self._w, begin=DATA0, end=DATA1 - 1)
        u.hook_add(UC_HOOK_MEM_WRITE, self._w, begin=SCR, end=SCR_END - 1)
        self.hooked = set(); self.cov = None; self._covh = None
        self.newdata = None
        u.hook_add(UC_HOOK_CODE, self._fake, begin=FAKE, end=FAKE + 0xFFFF)
    def _w(self, u, acc, a, n, v, ud): self.dirty.add(a & ~(PG - 1)); self.dirty.add((a + n - 1) & ~(PG - 1))
    def _fake(self, u, a, n, ud): self._hit(u, a, n, ud)
    def _hit(self, u, a, n, ud):
        s = self.act.get(a)
        if s: s(u)
        elif a >= FAKE and a < FAKE + 0x10000: self.err = 'call of an undeclared fake %08X (vtable slot / engine function %d)' % (a, (a - FAKE) >> 4 & 0xFF); u.emu_stop()
    def hook(self, a, fn):
        self.act[a] = fn
        if not FAKE <= a < FAKE + 0x10000 and a not in self.hooked: self.hooked.add(a); self.u.hook_add(UC_HOOK_CODE, self._hit, begin=a, end=a); self.u.ctl_flush_tb()   # already translated blocks have no hook
    def page0(self, p):
        if p >= SCR: return b'\0' * PG
        o = p - IB; b = IMG[o:o + PG]; return b + b'\0' * (PG - len(b))
    def reset(self):
        for p in self.dirty: self.u.mem_write(p, self.page0(p))
        self.dirty.clear(); self.act.clear(); self.err = None
_m = None
def machine():
    global _m
    if _m is None: _m = M()
    return _m
_fsize = None
def fsize(a):
    global _fsize
    if _fsize is None: _fsize = {int(r['addr'], 16): int(r['size']) for r in csv.DictReader(open(ROOT + '/ghidra/export/functions.tsv'), delimiter='\t')}
    return _fsize.get(a, 0)
class _U:
    """the emulator as test code sees it: direct writes to compared memory are tracked too, so nothing leaks into the next case"""
    def __init__(self, mc): self._mc, self._u = mc, mc.u
    def __getattr__(self, n): return getattr(self._u, n)
    def mem_write(self, a, b):
        self._u.mem_write(a, bytes(b))
        if (DATA0 <= a < DATA1) or (SCR <= a < SCR_END):
            for p in range(a & ~(PG - 1), a + max(len(b), 1), PG): self._mc.dirty.add(p)
class Env:
    """what a setup function gets: random numbers (e.r), memory, objects, stubs.  The same seed runs for both sides."""
    def __init__(self, mc, side, seed):
        self.mc, self.u, self.side = mc, _U(mc), side; self.r = random.Random(seed); self.rs = random.Random(seed ^ 0x5bd1)
        self.brk = SCR + 0x1000; self.log = []; self.nfake = 0x200; self.ents = []; self.eng = {}; self.on = {}; self.ignored = []
        self.str0 = None; self.cvars = {}
        gv = self.globals = self.alloc(0x100)
        self.wu(G_GLOBALS, gv); self.f(gv, self.r.uniform(1, 2000)); self.f(gv + 4, 0.01)
        self.wi(gv + 0x90, 32)                         # maxClients
        self.strs = self.alloc(0x8000); self.strp = self.strs + 1
        self.wu(G_STRBASE, self.strs); self.wu(gv + 0x98, self.strs)     # pStringBase
        for i, (n, ret, at) in enumerate(ENGFUNCS):
            self.wu(G_ENGFUNCS + 4 * i, FAKE + 16 * i)
            self.mc.act[FAKE + 16 * i] = self._mk(n, ret, [('s', t) for t in at], 'c', None, self._engdef(n, ret))
    # --- memory
    def alloc(self, n, align=16):
        a = (self.brk + align - 1) & -align; self.brk = a + n
        assert self.brk < SCR_END; return a
    def w(self, a, b):
        self.u.mem_write(a, bytes(b))
        if (DATA0 <= a < DATA1) or (SCR <= a < SCR_END):
            for p in range(a & ~(PG - 1), a + max(len(b), 1), PG): self.mc.dirty.add(p)
        elif not (STK0 <= a < STK1): raise ValueError('write outside the writable game data: %08X' % a)
    def wu(self, a, *v): self.w(a, b''.join(struct.pack('<I', x & 0xFFFFFFFF) for x in v))
    wi = wu
    def f(self, a, *v): self.w(a, struct.pack('<%df' % len(v), *v))
    def h(self, a, *v): self.w(a, b''.join(struct.pack('<H', x & 0xFFFF) for x in v))
    def b(self, a, *v): self.w(a, bytes(x & 0xFF for x in v))
    def rd(self, a, n): return bytes(self.u.mem_read(a, n))
    def ru(self, a): return struct.unpack('<I', self.rd(a, 4))[0]
    def ri(self, a): return struct.unpack('<i', self.rd(a, 4))[0]
    def rf(self, a): return struct.unpack('<f', self.rd(a, 4))[0]
    def rv(self, a, n=3): return struct.unpack('<%df' % n, self.rd(a, 4 * n))
    def cs(self, a): return _cstr(self.u, a)
    def off(self, cls, field):
        c = cls
        while c:
            if field in CLASSES[c][1]: return CLASSES[c][1][field]
            c = CLASSES[c][0]
        raise KeyError('%s.%s' % (cls, field))
    def set(self, obj, cls, **kw):
        """e.set(p, 'CBasePlayer', m_iTeam=2, ...): fields by name; int, float, or list; char fields one byte, short two"""
        for k, v in kw.items():
            o, d = self.off(cls, k); self._put(obj + o, d, v)
    def get(self, obj, cls, k):
        o, d = self.off(cls, k)
        t = d.split()[0]; a = obj + o
        if '*' in d: return self.ru(a)
        return self.rv(a) if t == 'vec3_t' else self.rf(a) if t == 'float' else self.rd(a, 1)[0] if 'char' in d or t in ('bool', 'qbyte') else struct.unpack('<H', self.rd(a, 2))[0] if 'short' in d else self.ri(a)
    def _put(self, a, d, v):
        isf = d.split()[0] in ('float', 'vec3_t') and '*' not in d; c = ('char' in d or d.split()[0] == 'bool') and '*' not in d; s = 'short' in d and '*' not in d
        if isinstance(v, (bytes, bytearray)): return self.w(a, v)
        for i, x in enumerate(v if isinstance(v, (list, tuple)) else [v]):
            if isf: self.f(a + 4 * i, x)
            elif c: self.b(a + i, x)
            elif s: self.h(a + 2 * i, x)
            elif isinstance(x, float): self.f(a + 4 * i, x)
            else: self.wu(a + 4 * i, x)
    # --- strings
    def cstr(self, s):
        s = s.encode('latin1') if isinstance(s, str) else s
        a = self.alloc(len(s) + 1, 4); self.w(a, s + b'\0'); return a
    def string(self, s):
        """a string_t (offset from gpGlobals->pStringBase)"""
        if not s: return 0
        a = self.strp; s = s.encode('latin1'); self.w(a, s + b'\0'); self.strp += len(s) + 1; return a - self.strs
    # --- objects
    def vtable(self, cls, n=160, real=None):
        """a vtable of n fake slots; the slots of `virtual` lines of cls and its bases log their calls.  real={slot: address}
        keeps an original function in a slot."""
        a = self.alloc(4 * n); base = self.nfake; self.nfake += n; assert self.nfake < 0x1000
        chain = []; c = cls
        while c: chain.append(c); c = CLASSES[c][0] if c in CLASSES else None
        self.wu(a, *[FAKE + 16 * (base + i) for i in range(n)])
        for c, slot, ret, nm, at in VIRTUALS:
            if c in chain and slot < n: self.mc.act[FAKE + 16 * (base + slot)] = self._mk('v:' + nm, ret, [('ecx', 'p')] + [('s', t) for t in at], 'r', None, self._vdef(nm, ret))
        for k, v in (real or {}).items(): self.wu(a + 4 * k, v)
        return a
    def ent(self, cls='CBaseEntity', size=0x1000, vt=None, classname='', **pev):
        """an entity: object + edict + entvars, linked both ways; pev fields by keyword.  Returns the object."""
        ed = self.alloc(0x324); o = self.alloc(size); v = ed + 0x80
        self.wu(o, vt or self.vtable(cls), v); self.wu(ed + 0x7C, o); self.wu(v + 0x208, ed)
        self.ents.append(o)
        if classname: self.set(v, 'entvars_t', classname=self.string(classname))
        self.set(v, 'entvars_t', **pev); return o
    def player(self, cls='CBasePlayer', size=0x3000, **pev):
        d = dict(health=100.0, takedamage=2.0, flags=8, max_health=100.0); d.update(pev)
        return self.ent(cls, size, classname='player', **d)
    def pev(self, o): return self.ru(o + 4)
    def edict(self, o): return self.pev(o) - 0x80
    def gamerules(self, cls='CHalfLifeMultiplay', size=0x1000):
        o = self.alloc(size); self.wu(o, self.vtable(cls, 80) if cls in CLASSES else self.alloc(4)); self.wu(G_GAMERULES, o); return o
    def randomize(self, a, n, lo=-1000.0, hi=1000.0):
        """n dwords of random plausible floats / small ints"""
        for i in range(n):
            if self.r.random() < 0.5: self.f(a + 4 * i, self.r.uniform(lo, hi))
            else: self.wu(a + 4 * i, self.r.randrange(-4, 100))
    # --- stubs
    def stub(self, name, ret=0, fn=None):
        """intercept a function of sigs_c2*.txt on both sides (original address and C symbol): log its arguments, return
        `ret` (a value, a list consumed in order, or a callable(args)).  fn(e, args) runs first (side effects)."""
        a, rt, conv, args = SIGS[name]
        self.mc.hook(a, self._mk(name, rt, args, conv, fn, ret))
        s = self.mc.sym.get(name)
        if s is None: s = self.mc.sym.get('c2o_' + name)     # library thunks exist only as c2o_NAME (tools/gen_c2.py)
        if s is None: raise KeyError(name + ' is not in the test image')
        if s != a: self.mc.hook(s, self._mk(name, rt, [('s', t) for l, t in args], 'c', fn, ret))
    def stub_addr(self, addr, name, ret, conv, args, val=0, fn=None):
        """intercept an original-only address, e.g. a CRT function; args like [('s','s'),('ecx','p')]"""
        self.mc.hook(addr, self._mk(name, ret, args, conv, fn, val))
        for n in [n for n, v in SIGS.items() if v[0] == addr]:              # decompiled since the test was written: the C one too
            c = self.mc.sym.get(n)
            if c is not None and c != addr: self.mc.hook(c, self._mk(name, ret, [('s', t) for l, t in args], 'c', fn, val))
    def engine(self, name, ret=None, fn=None):
        """override an engine function's result: value, list (consumed in order), or callable(args)"""
        i = [k for k, x in enumerate(ENGFUNCS) if x[0] == name][0]; n, rt, at = ENGFUNCS[i]
        self.mc.act[FAKE + 16 * i] = self._mk(n, rt, [('s', t) for t in at], 'c', fn, ret if ret is not None else self._engdef(n, rt))
    def virtual(self, obj, cls, name, ret=0, fn=None):
        """override one virtual of an object made by ent()/vtable()"""
        c, slot, rt, nm, at = VT_BY_NAME[(cls, name)]
        self.mc.act[self.ru(self.ru(obj) + 4 * slot)] = self._mk('v:' + nm, rt, [('ecx', 'p')] + [('s', t) for t in at], 'r', fn, ret)
    def fn(self, name='callback', ret='v', args=(), conv='c', val=0, cb=None):
        """a fake function pointer that logs its calls (args like 'pif', all on the stack; conv 't' = thiscall)"""
        a = FAKE + 16 * self.nfake; self.nfake += 1
        al = ([('ecx', 'p')] if conv == 't' else []) + [('s', t) for t in args]
        self.mc.act[a] = self._mk(name, ret, al, 'r' if conv == 't' else conv, cb, val); return a
    def ignore(self, a, n): self.ignored.append((a, n))
    def cvar(self, **kw):
        """results of CVAR_GET_FLOAT / CVAR_GET_STRING by name (default 0 / "0")"""
        self.cvars.update({k: v for k, v in kw.items()})
    def _vdef(self, nm, ret): return lambda a: (self.rs.uniform(-10, 10) if ret == 'f' else 0)
    def _engdef(self, n, ret):
        e = self
        if n == 'RandomLong': return lambda a: e.rs.randint(min(_s(a[0]), _s(a[1])), max(_s(a[0]), _s(a[1])))
        if n == 'RandomFloat': return lambda a: e.rs.uniform(i2f(a[0]), i2f(a[1]))
        if n == 'PvEntPrivateData': return lambda a: e.ru(a[0] + 0x7C) if a[0] else 0
        if n == 'GetVarsOfEnt': return lambda a: a[0] + 0x80 if a[0] else 0
        if n == 'FindEntityByVars': return lambda a: a[0] - 0x80 if a[0] else 0
        if n == 'PEntityOfEntIndex': return lambda a: e.edict(e.ents[_s(a[0]) - 1]) if 0 < _s(a[0]) <= len(e.ents) else 0
        if n == 'PEntityOfEntOffset': return lambda a: e.edict(e.ents[(_s(a[0]) >> 4) - 1]) if 0 < _s(a[0]) >> 4 <= len(e.ents) else 0
        if n in ('IndexOfEdict', 'EntOffsetOfPEntity'):
            def ix(a):
                l = [e.edict(o) for o in e.ents]; k = l.index(a[0]) + 1 if a[0] in l else 0
                return k if n == 'IndexOfEdict' else k << 4
            return ix
        if n == 'GetPlayerUserId': return lambda a: [e.edict(o) for o in e.ents].index(a[0]) + 101 if a[0] in [e.edict(o) for o in e.ents] else -1 & 0xFFFFFFFF
        if n == 'CVarGetFloat': return lambda a: float(e.cvars.get(e.cs(a[0]).decode('latin1'), 0.0))
        if n == 'CVarGetString':
            def gs(a):
                v = str(e.cvars.get(e.cs(a[0]).decode('latin1'), '0')); return e.late('cv:' + v, v)
            return gs
        if n == 'SzFromIndex': return lambda a: (e.strs + a[0]) & 0xFFFFFFFF
        if n == 'AllocString':
            return lambda a: e.string(e.cs(a[0]).decode('latin1'))
        if n in ('GetPlayerAuthId', 'GetPhysicsInfoString', 'GetPhysicsKeyValue', 'InfoKeyValue', 'Cmd_Args', 'Cmd_Argv', 'TraceTexture', 'NameForFunction'): return lambda a: e.late('es', '')
        if n in ('GetInfoKeyBuffer',): return lambda a: e.late('ib', 'infobuf')
        if n in ('VecToYaw', 'Time'): return lambda a: e.rs.uniform(0, 360)
        if n == 'PrecacheEvent' or n.startswith('Precache') or n in ('ModelIndex', 'RegUserMsg', 'DecalIndex'): return lambda a: sum(e.cs(a[1] if n == 'PrecacheEvent' else a[0])) & 0x3FF
        return lambda a: (e.rs.uniform(-1, 1) if ret == 'f' else 0)
    def late(self, key, s):
        if key not in self.on: self.on[key] = self.cstr(s)
        return self.on[key]
    def _mk(self, name, ret, args, conv, fn, val):
        e = self; val = [list(val)] if isinstance(val, (list, tuple)) else val
        nstk = sum(2 if t == 'd' else 1 for l, t in args if l == 's')
        def cb(u):
            sp = u.reg_read(UC_X86_REG_ESP); st = struct.unpack('<%dI' % (nstk + 1), u.mem_read(sp, 4 * nstk + 4)); k = 1; raw = []; rec = []
            for l, t in args:
                if l == 's':
                    v = st[k]; k += 1
                    if t == 'd': v = struct.unpack('<d', struct.pack('<II', v, st[k]))[0]; k += 1
                else: v = u.reg_read(R[l])
                raw.append(v)
                try: rec.append(e._rec(t, v))
                except UcError: rec.append(('bad', '%s %08X' % (t, v)))
            e.log.append((name, rec))
            if len(e.log) > getattr(e.mc, 'maxcalls', 20000): e.mc.err = 'more than %d calls' % getattr(e.mc, 'maxcalls', 20000); u.emu_stop(); return
            # variadic engine functions: log what the format string asks for
            if name in ('AlertMessage', 'ClientCommand', 'EngineFprintf', 'ServerCommand') and len(args) and args[-1][1] == 's' and raw[-1]:
                j = 0
                for m in re.finditer(rb'%[-+0 #]*\d*(?:\.\d+)?([a-zA-Z%])', e.cs(raw[-1])):
                    c = m.group(1)
                    if c == b'%': continue
                    a = sp + 4 * nstk + 4 + 4 * j
                    if c in b'fgeE': rec.append(('d', struct.unpack('<d', u.mem_read(a, 8))[0])); j += 2
                    else: x = e.ru(a); rec.append(('s', e.cs(x)) if c == b's' else ('i', x)); j += 1
            if fn: fn(e, raw)
            r = val
            if callable(r): r = r(raw)
            elif isinstance(r, list): r = r[0].pop(0) if len(r[0]) > 1 else r[0][0]
            if r is None: r = 0
            if ret not in 'fv': u.reg_write(UC_X86_REG_EAX, (int(r) & 0xFFFFFFFF) if ret not in 'bh' else (int(r) & (0xFF if ret == 'b' else 0xFFFF)) | 0xA5A50000)
            if ret == 'v': u.reg_write(UC_X86_REG_EAX, 0xDEAD0001)
            u.reg_write(UC_X86_REG_ECX, 0xDEAD0002); u.reg_write(UC_X86_REG_EDX, 0xDEAD0003)
            if ret == 'f':   # let the machine load st0: fld dword [FAKE+0xF000]; ret / ret n
                u.mem_write(FAKE + 0xF100, struct.pack('<f', float(r)))
                pop = 4 * nstk if conv == 'r' else 0
                code = FAKE + 0xF200 + 0x10 * (pop // 4); u.mem_write(code, b'\xd9\x05' + struct.pack('<I', FAKE + 0xF100) + b'\xc2' + struct.pack('<H', pop))
                u.reg_write(UC_X86_REG_EIP, code); e.mc.act.setdefault(code, lambda u: None); e.mc.act.setdefault(code + 6, lambda u: None)
            else:
                u.reg_write(UC_X86_REG_ESP, sp + 4 + (4 * nstk if conv == 'r' else 0)); u.reg_write(UC_X86_REG_EIP, st[0])
        return cb
    def _rec(self, t, v):
        if t == 'i' or t == 'p': return (t, v)
        if t == 'f': return ('f', i2f(v))
        if t == 'd': return ('f', v)
        if t == 'b': return ('i', v & 0xFF)
        if t == 'h': return ('i', v & 0xFFFF)
        if t == 'o': return ('o', 0)
        if t == 's': return ('s', self.cs(v)) if v else ('s', None)
        if t == 'v': return ('v', self.rv(v)) if v else ('v', None)
        raise ValueError(t)
def _s(x): return x - (1 << 32) if x & 0x80000000 else x
def _cstr(u, a, n=2048):
    b = b''
    while len(b) < n:
        k = 64 - (a & 63); c = bytes(u.mem_read(a, k)); i = c.find(b'\0')
        if i >= 0: return b + c[:i]
        b += c; a += k
    return b
def case(name, setup, n=200, mincov=70, tol=4e-6, atol=0.0, seed=1, setup_after=None, note=''):
    """one function to test.  tol/atol: relative/absolute float tolerance (keep the defaults unless cancellation explains
    it).  setup_after(e): runs on both sides after the call, before comparing (rarely needed)."""
    a = SIGS[name][0]
    c = dict(orig=a, new=name, setup=setup, n=n, mincov=mincov, tol=tol, atol=atol, seed=seed, after=setup_after, note=note)
    c['run'] = lambda m, cc, rng: run(cc)
    return c
def ptr_equiv(mc, x, y):
    """x (original side) and y (C side) name the same thing: a function and its decompiled twin, or equal strings"""
    if x == y: return True
    if mc.orig_of.get(y) == x and x: return True
    if STK0 <= x < STK1 and STK0 <= y < STK1: return True
    for b in (0, None):
        try:
            if b is None:
                base = struct.unpack('<I', mc.u.mem_read(G_STRBASE, 4))[0]; p, q = (x + base) & 0xFFFFFFFF, (y + base) & 0xFFFFFFFF
            else: p, q = x, y
            if _d.CODE <= q < _d.CODE + 0x1000000 and 0x240000 <= p < DATA1:
                s, t = _cstr(mc.u, p, 256), _cstr(mc.u, q, 256)
                if s == t: return True
        except UcError: pass
    return False
def same(mc, t, x, y, c):
    if x[0] != y[0]: return False
    a, b = x[1], y[1]
    if x[0] == 'f': return fclose(a, b, c['tol'], c['atol'])
    if x[0] == 'v': return a == b or (a is not None and b is not None and all(fclose(p, q, c['tol'], c['atol']) for p, q in zip(a, b)))
    if x[0] in 'ip': return a == b or ptr_equiv(mc, a, b)
    return a == b
def side(mc, c, which, seed, cover=None):
    mc.reset(); u = mc.u; e = Env(mc, which, seed); sig = SIGS[c['new']]
    e_args = c['setup'](e) or []; at = sig[3]; ret = sig[1]
    args = [struct.pack('<d', x) if (at[k][1] == 'd' if k < len(at) else isinstance(x, float)) else f2i(x) if isinstance(x, float) else x & 0xFFFFFFFF for k, x in enumerate(e_args)]
    e.log.clear()
    if c['new'] in gen_c2.VARIADIC: at = tuple(at) + tuple(('s', 'i') for _ in args[len(at):])      # the arguments of the format string
    if len(args) != len(at): raise ValueError('%s: setup gives %d arguments, the signature has %d' % (c['new'], len(args), len(at)))
    if which == 'orig': stk = [v for v, (l, t) in zip(args, at) if l == 's']; regs = {l: v for v, (l, t) in zip(args, at) if l != 's'}; addr = sig[0]
    else: stk = args; regs = {}; addr = mc.sym[c['new']]
    if addr in mc.act: raise ValueError('%s stubs itself' % c['new'])
    sp = _d.STACK_TOP - 0x1000
    u.mem_write(sp - 0x800, b'\xcc' * 0x7F0)
    for a in reversed(stk):
        a = a if isinstance(a, bytes) else struct.pack('<I', a); sp -= len(a); u.mem_write(sp, a)
    sp -= 4; u.mem_write(sp, struct.pack('<I', RET))
    for k, r in enumerate(('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')): u.reg_write(R[r], regs.get(r, 0xBAD00000 + k))
    u.reg_write(UC_X86_REG_ESP, sp); u.reg_write(UC_X86_REG_FPTAG, 0xFFFF); u.reg_write(UC_X86_REG_FPSW, 0); u.reg_write(UC_X86_REG_FPCW, 0x27F if c.get('p53') else 0x37F)
    fault = None
    ic = None
    if (c.get('insns') or os.environ.get('DIFFTEST_INSCOUNT') == 'all') and os.environ.get('DIFFTEST_INSCOUNT'):     # instructions of this call (tools/inscount.py)
        if not hasattr(mc, 'inscount'):
            sys.path.insert(0, ROOT + '/tools'); from inscount import InsCount; mc.inscount = InsCount(u)
        ic = mc.inscount; ic.start()
    try: u.emu_start(addr, RET, count=c.get('count', 3_000_000))
    except UcError as x: fault = '%s at %06X' % (x, u.reg_read(UC_X86_REG_EIP))
    finally:
        if ic: c.setdefault('_insns', {})[which] = ic.stop()
    if mc.err: fault = mc.err
    elif not fault and u.reg_read(UC_X86_REG_EIP) != RET: fault = 'did not return (loop?) at %06X' % u.reg_read(UC_X86_REG_EIP)
    rv = u.reg_read(UC_X86_REG_EAX)
    if not fault:
        d = u.reg_read(UC_X86_REG_ESP) - sp - 4; want = 4 * sum(2 if t == 'd' else 1 for l, t in at if l == 's') if (which == 'orig' and sig[2] == 'r') else 0
        if d != want: fault = 'stack off by %d: wrong argument count or convention in the signature' % (d - want)
    if ret == 'f':
        top = u.reg_read(UC_X86_REG_FPSW) >> 11 & 7
        m, ex = u.reg_read(UC_X86_REG_FP0 + top)
        rv = _f80(m, ex)
    elif ret == 'b': rv &= 0xFF
    elif ret == 'h': rv &= 0xFFFF
    elif ret == 'v': rv = 0
    elif ret == 's': rv = _cstr(u, rv) if rv else None
    if not fault and c['after']: c['after'](e)
    pages = {p: bytes(u.mem_read(p, PG)) for p in mc.dirty}
    return e, rv, fault, pages
def _f80(m, ex):
    s = -1.0 if ex & 0x8000 else 1.0; ex &= 0x7FFF
    if ex == 0x7FFF: return s * math.inf if m << 1 & (1 << 64) - 1 == 0 else math.nan
    try: return s * math.ldexp(m, ex - 16383 - 63)
    except OverflowError: return s * math.inf
def field_at(e, a):
    """describe a scratch address for messages"""
    for i, o in enumerate(e.ents):
        v = e.pev(o)
        if v <= a < v + 0x2A4:
            n = [k for k, (off, d) in CLASSES['entvars_t'][1].items() if off <= a - v]
            return 'ent%d pev+%03X (%s)' % (i, a - v, max(n, key=lambda k: CLASSES['entvars_t'][1][k][0]) if n else '?')
        if o <= a < o + 0x3000 and not any(o < p <= a for p in e.ents): return 'ent%d+%03X' % (i, a - o)
    return '%08X' % a
def run(c, n=None, verbose=0, maxshow=3):
    mc = machine(); u = mc.u; a = c['orig']; size = fsize(a) or 16; bad = inval = 0
    s = mc.sym.get(c['new'])
    if s is None or s == a or s == mc.sym.get('c2o_' + c['new']):      # the weak alias of the original: a merge has lost the C (or it was never written)
        print('  no C definition of %s in the image: the test would compare the original with itself' % c['new']); c['cov'] = 0; return 1
    cov = set(); h = u.hook_add(UC_HOOK_BLOCK, lambda u, ad, sz, ud: cov.add((ad, sz)), begin=a, end=a + size - 1); u.ctl_flush_tb()
    n = n or c['n']; rng = random.Random(c['seed'])
    try:
        for i in range(n):
            seed = rng.getrandbits(32)
            e1, r1, f1, p1 = side(mc, c, 'orig', seed)
            # (an original that does not return is a bad setup here, as any other fault of the original: the case is
            # skipped, never compared, so the limit cannot make two cut-off runs pass; more than n/4 fails the test)
            if f1:
                inval += 1
                if verbose and inval <= maxshow: print('  case %d: the original faults (bad setup): %s; last calls %s' % (i, f1, e1.log[-3:]))
                continue
            e2, r2, f2, p2 = side(mc, c, 'new', seed); msg = []
            if f2: msg.append('the C faults: ' + f2)
            rt = SIGS[c['new']][1]
            if not f2:
                if rt == 'f': ok = fclose(r1, r2, c['tol'], c['atol'])
                elif rt in 'ip': ok = ptr_equiv(mc, r1, r2)
                else: ok = r1 == r2
                if not ok: msg.append('returns %s / %s' % tuple(hex(x) if isinstance(x, int) else x for x in (r1, r2)))
            for k in range(max(len(e1.log), len(e2.log))):
                x = e1.log[k] if k < len(e1.log) else None; y = e2.log[k] if k < len(e2.log) else None
                if x is None or y is None or x[0] != y[0] or len(x[1]) != len(y[1]) or not all(same(mc, None, p, q, c) for p, q in zip(x[1], y[1])):
                    msg.append('call %d: %s / %s' % (k, _show(x), _show(y))); break
            if not f2:
                for p in sorted(set(p1) | set(p2)):
                    x, y = p1.get(p), p2.get(p)
                    if x is None: x = mc.page0(p)
                    if y is None: y = mc.page0(p)
                    if x == y: continue
                    for o in range(0, PG, 4):
                        if x[o:o + 4] == y[o:o + 4] or any(g <= p + o < g + k for g, k in e1.ignored): continue
                        v, w = struct.unpack_from('<I', x, o)[0], struct.unpack_from('<I', y, o)[0]; fv, fw = i2f(v), i2f(w)
                        if (1e-6 < abs(fv) < 1e9 or 1e-6 < abs(fw) < 1e9 or c['atol']) and fclose(fv, fw, c['tol'], c['atol']): continue
                        if ptr_equiv(mc, v, w): continue
                        msg.append('%s: %08X / %08X (%g / %g)' % (field_at(e1, p + o), v, w, fv, fw))
            if msg:
                bad += 1
                if bad <= maxshow: print('  case %d (original / C):\n    %s' % (i, '\n    '.join(str(s) for s in msg[:14 if verbose else 5])))
    finally: u.hook_del(h)
    ins = insns(a, size); hit = set()
    for ad, sz in cov: hit.update(x for x in ins if ad <= x < ad + sz)
    pc = 100.0 * len(hit) / max(1, len(ins)); c['cov'] = pc; c['invalid'] = inval
    if verbose > 1 or (verbose and pc < 100):
        miss = [x for x in ins if x not in hit]; rs = []
        for x in miss:
            if rs and ins.index(x) == ins.index(rs[-1][1]) + 1: rs[-1][1] = x
            else: rs.append([x, x])
        print('  not executed: ' + ' '.join('%06X-%06X' % tuple(q) for q in rs[:30]))
    if pc < c['mincov']: bad += 1; print('  coverage only %.0f %% of the original (mincov %d)' % (pc, c['mincov']))
    if inval > n // 4: bad += 1; print('  %d of %d cases fault in the original: fix the setup' % (inval, n))
    return bad
_ins = {}
def insns(a, size):
    """instruction addresses of a function that are reachable by plain disassembly (no padding or jump tables)"""
    if a in _ins: return _ins[a]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); seen = set(); todo = [a]; end = a + size
    code = IMG[a - IB:end - IB]
    while todo:
        p = todo.pop()
        while a <= p < end and p not in seen:
            g = next(md.disasm(code[p - a:p - a + 16], p, 1), None)
            if g is None: break
            seen.add(p); m = g.mnemonic
            if m[0] == 'j' and g.op_str.startswith('0x'):
                todo.append(int(g.op_str, 16))
                if m == 'jmp': break
            elif m == 'jmp':
                k = re.search(r'\*4 \+ 0x([0-9a-f]+)\]', g.op_str)
                if k:
                    t = int(k.group(1), 16)
                    while a <= struct.unpack_from('<I', IMG, t - IB)[0] < end: todo.append(struct.unpack_from('<I', IMG, t - IB)[0]); t += 4
                break
            elif m.startswith('ret') or m == 'int3': break
            p += g.size
    _ins[a] = sorted(seen); return _ins[a]
def _show(x):
    if x is None: return 'nothing'
    return '%s(%s)' % (x[0], ', '.join(hex(v) if t in 'ip' and isinstance(v, int) else str(v) for t, v in x[1]))
def map_once(u, base, size):
    """map emulator memory outside the usual areas; what another test file already mapped stays"""
    have = sorted((a, b) for a, b, _ in u.mem_regions()); p = base; end = base + size
    for a, b in have:
        if b < p or a >= end: continue
        if a > p: u.mem_map(p, a - p)
        p = max(p, b + 1)
    if p < end: u.mem_map(p, end - p)
