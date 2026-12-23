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
