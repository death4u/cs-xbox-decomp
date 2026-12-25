"""test_xact_io_p2.py (p2, round 7): XACTIO_ReadFile (1065B0) and XACTIO_GetOverlappedResult (106630), the sound
engine's file I/O callbacks, original vs C (src/engine/xact_io_p2.c).
ReadFile / GetOverlappedResult, GetLastError, GetCurrentThreadId and DirtyDisc_ShowScreen (108470) are replaced by
stubs that log their arguments and return chosen values (stdcall, as the originals); Sleep (200B04) logs its argument
and stops the call (the original sleeps for ever). Cases: the read succeeds; it fails with ERROR_IO_PENDING /
ERROR_IO_INCOMPLETE; it fails otherwise, on the thread that initialised the sound (552728) and on another one.
Compared: the return value (when the call returns), the calls in order with their arguments, and the text the
failing call leaves at 5522E8 (its pointer is a string of the image or of the C)."""
import struct, random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EAX
from w3lib import flush
LOG, LOGP = 0x0C00A000, 0x0C00FF00
STUB = 0x0C00D000
STUBS = {}                                                   # address -> (tag, stack arguments, stub address)
def stub_code(tag, nargs, retaddr_const):
    c = b'\xA1' + struct.pack('<I', LOGP)                    # mov eax, [LOGP]
    c += b'\xC7\x00' + struct.pack('<I', tag)
    for i in range(nargs): c += bytes([0x8B, 0x4C, 0x24, 4 + 4 * i, 0x89, 0x48, 4 + 4 * i])
    c += b'\x83\xC0' + bytes([4 + 4 * nargs]) + b'\xA3' + struct.pack('<I', LOGP)
    c += b'\xA1' + struct.pack('<I', retaddr_const)          # mov eax, [the return value's cell]
    c += (b'\xC2' + struct.pack('<H', 4 * nargs)) if nargs else b'\xC3'
    return c
RV = 0x0C00FE00                                              # return-value cells, one per stub
def install(u, vals):
    k = 0
    for addr, tag, nargs, key in ((0x1FED71, 0x52454144, 5, 'read'), (0x2019E9, 0x4F564552, 4, 'read'), (0x20197C, 0x4C415354, 0, 'err'),
                                  (0x200DED, 0x54484944, 0, 'tid'), (0x108470, 0x44495254, 0, None)):
        cell = RV + 4 * k; u.mem_write(cell, struct.pack('<I', vals.get(key, 0) & 0xFFFFFFFF))
        sa = STUB + 0x100 * k; u.mem_write(sa, stub_code(tag, nargs, cell))
        u.mem_write(addr, b'\xE9' + struct.pack('<i', sa - (addr + 5))); flush(u, addr, 5); flush(u, sa, 0x100); k += 1
    u.mem_write(LOG, b'\0' * 0x400); u.mem_write(LOGP, struct.pack('<I', LOG))
    u.mem_write(0x552728, struct.pack('<I', vals['init_tid'])); u.mem_write(0x5522E8, b'\0' * 4)
def read_log(u):
    end = struct.unpack('<I', u.mem_read(LOGP, 4))[0]; p = LOG; out = []
    n = {0x52454144: 5, 0x4F564552: 4, 0x4C415354: 0, 0x54484944: 0, 0x44495254: 0}
    while p < end:
        tag = struct.unpack('<I', u.mem_read(p, 4))[0]; k = n.get(tag, 0)
        out.append((tag,) + struct.unpack('<%dI' % k, u.mem_read(p + 4, 4 * k))); p += 4 + 4 * k
    return out
def run(m, c, rng):
    u = m.u; bad = 0; total = 0
    state = {'slept': None}
    def on_sleep(uc, addr, size, ud):
        state['slept'] = struct.unpack('<I', uc.mem_read(uc.reg_read(UC_X86_REG_ESP) + 4, 4))[0]
        uc._p4_stopped = True; uc.emu_stop()
    h = u.hook_add(UC_HOOK_CODE, on_sleep, begin=0x200B04, end=0x200B04)
    for orig, new, nargs in ((0x1065B0, 'XACTIO_ReadFile', 5), (0x106630, 'XACTIO_GetOverlappedResult', 4)):
        for i in range(c.get('per', 120)):
            r = random.Random(rng.random())
            vals = {'read': r.choice([1, 1, 0, 0, 0, 0x55]), 'err': r.choice([997, 996, 0x17, 0x570, 0]), 'tid': r.choice([7, 9]), 'init_tid': r.choice([7, 0])}
            args = [r.randrange(1 << 32) for _ in range(nargs)]
            res = []
            for which in ('orig', 'new'):
                m.reset(); install(u, vals); state['slept'] = None
                eax = m.call(orig if which == 'orig' else m.sym[new], args)
                p = struct.unpack('<I', u.mem_read(0x5522E8, 4))[0]
                text = bytes(u.mem_read(p, 32)).split(b'\0')[0] if p else None
                res.append((None if state['slept'] is not None else eax, read_log(u), state['slept'], text))
            total += 1
            if res[0] != res[1]:
                bad += 1
                if bad <= 4: print('  %s %s %s:\n    orig %s\n    C    %s' % (new, vals, args, res[0], res[1]))
    u.hook_del(h)
    print('  %d calls compared, %d differ' % (total, bad))
    return bad
CASES = [dict(orig=0x1065B0, new='XACTIO_ReadFile', args=None, n=1, run=run, per=120, label='XACTIO_ReadFile and XACTIO_GetOverlappedResult')]
