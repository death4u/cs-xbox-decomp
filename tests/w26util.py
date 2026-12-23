"""w26util: helpers for w26's tests.  printf_stub(st, u, addr): stub a cdecl printf-like original (fmt first) that
appends the formatted text to PBUF (compare PBUF_OUT): logs exactly the arguments the format uses."""
import struct, re
from difftest import SCRATCH
from w3lib import cstr, wr
PBUF = SCRATCH + 0x7E000
PBUF_OUT = (PBUF, 0x1000, 'bytes')
def _fmt(uc, fmt, argp):
    out = []; i = 0
    for m in re.finditer(rb'%([-+ #0]*)(\d*|\*)(?:\.(\d+))?(l|ll|h)?([diuxXcsfgp%])', fmt):
        out.append(fmt[i:m.start()]); i = m.end()
        fl, w, pr, ln, cv = m.groups()
        if cv == b'%': out.append(b'%'); continue
        if w == b'*': w = str(struct.unpack('<i', uc.mem_read(argp, 4))[0]).encode(); argp += 4
        spec = '%' + (fl + w + (b'.' + pr if pr else b'')).decode()
        if cv == b'f' or cv == b'g':
            v = struct.unpack('<d', uc.mem_read(argp, 8))[0]; argp += 8; out.append(((spec + cv.decode()) % v).encode())
        elif cv == b's':
            p = struct.unpack('<I', uc.mem_read(argp, 4))[0]; argp += 4
            s = cstr(uc, p) if p else b'(null)'; out.append(((spec + 's') % s.decode('latin-1')).encode('latin-1'))
        else:
            v = struct.unpack('<i' if cv in b'di' else '<I', uc.mem_read(argp, 4))[0]; argp += 4
            out.append(((spec + (cv.decode() if cv != b'u' else 'd')) % (v if cv != b'c' else v & 0xFF)).encode('latin-1') if cv != b'p' else b'%08X' % v)
    out.append(fmt[i:])
    return b''.join(out)
def printf_stub(st, u, addr, fmtarg=0, also=()):
    """the format string is stack argument fmtarg (cdecl, varargs follow); also: more addresses (e.g. w26's own C
    version, sym(name)) stubbed the same way under the same log record id"""
    u.mem_write(PBUF, b'\0' * 0x1000)
    def fn(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4 + 4 * fmtarg, 4))[0]
        s = _fmt(uc, cstr(uc, p), esp + 8 + 4 * fmtarg)
        cur = bytes(uc.mem_read(PBUF, 0x1000)); n = cur.index(b'\0') if b'\0' in cur else 0xFFF
        uc.mem_write(PBUF + n, (s + b'\0')[:0xFFF - n] + b'\0')
    k = st.n
    for a in (addr,) + tuple(also): st.add(a, ['s%d$' % fmtarg], fn=fn, rid=k)
    return st
def run_str(m, c, rng):
    """like difftest.run_case, but compares the C string eax points to (functions returning string literals)"""
    import random
    from difftest import REG
    bad = 0
    for i in range(c.get('n', 200)):
        seed = rng.random(); res = []
        for which in ('orig', 'new'):
            m.reset(); r = random.Random(seed)
            args = c['args'](r, m.u)
            addr = c['orig'] if which == 'orig' else m.sym[c['new']]
            regs = None
            if which == 'orig' and 'orig_regs' in c:
                regs = {REG[k]: args[j] for k, j in c['orig_regs'].items()}
                args = [a for j, a in enumerate(args) if j not in c['orig_regs'].values()]
            eax = m.call(addr, args, regs)
            res.append((cstr(m.u, eax) if eax else None, [bytes(m.u.mem_read(a, n)) for a, n, k in c.get('out', [])]))
        if res[0] != res[1]:
            bad += 1
            if bad <= 3: print('  mismatch case %d: %r / %r' % (i, res[0][0], res[1][0]))
    return bad
def snprintf_stub(st, u, addr=0x22CB64):
    """the CRT's _snprintf (buf, n, fmt, ...) formatted in Python: the original CRT's %f path traps in the emulator"""
    def fn(uc, rg, esp):
        buf, n, fp = struct.unpack('<IiI', uc.mem_read(esp + 4, 12))
        s = _fmt(uc, cstr(uc, fp), esp + 16)
        uc.mem_write(buf, (s + b'\0')[:n] if len(s) < n else s[:n])
        return len(s) if len(s) < n else -1
    st.add(addr, [], fn=fn)
    return st
