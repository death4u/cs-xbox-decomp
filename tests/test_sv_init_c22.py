"""start and end of the server, custom decals, the anti-cheat module, texture files (sv_init_c2.c, sv_custom_c2.c, sv_secure_c2.c, tex_wad_c2.c)"""
from eng22lib import *
from sv21lib import *
from sv21lib import C, NC, B
sizes(F0A1F30=0x120, F0A1E40=0x51)
SRC, NETMSG, RC, BAD, UPL = 0x748648, 0x6BA580, 0x748404, 0x748524, 0x3798BC
MOD = dict(S=0x636D60, C=0x636D78, NS=0x636D90, NC=0x636DA8); NEXT, SEC, STATE = 0x636DC0, 0x636DC8, 0x551F84
# --- custom decals
def rset(e, r, name=None, **kw): S(e, r, name or 'tempdecal.wad', 64); e.wu(r + 0x40, kw.get('t', e.r.choice([0, 3, 3, 3]))); e.wi(r + 0x44, -3, kw.get('n', e.r.choice([0, 5000, 5000]))); e.b(r + 0x4C, kw.get('f', e.r.choice([0, 1, 2, 4, 6, 6, 7]))); e.w(r + 0x4D, bytes([e.r.randrange(1, 4)]) * 16)
def rlist(e, head, n):
    """n resources in a circular list"""
    l = [e.alloc(0x88 + 8) for _ in range(n)]; [rset(e, r) for r in l]; ring = [head] + l
    for a, b in zip(ring, ring[1:] + ring[:1]): e.wu(a + 0x80, b); e.wu(b + 0x84, a)
    return l
def lists(e, n=None, m=None): clients(e, n); [setattr(e, k, {c: rlist(e, c + C[f], e.r.choice([0, 1, 2, 4]) if m is None else m) for c in e.cl}) for k, f in (('hand', 'resourcesonhand'), ('need', 'resourcesneeded'))]; heap(e); prints(e); return e.ru(HOSTCL)
def _check(e): e.stub('COM_HexConvert', 0, lambda e, a: e.w(a[2], b'\x12' * 16) if a[2] < 0x10000000 and a[2] > 0xC000000 else e.u.mem_write(a[2], b'\x12' * 16)); e.stub('HPAK_GetDataPointer', B(e)); cvarf(e, UPL, float(B(e, .7))); return [newbuf(e, 300), e.cstr(e.r.choice(['!MD5' + '0a' * 16, '!md5' + '0a' * 16, '!MD5' + '0a' * 15, 'x' * 36, '']))]
def _host(e): return [lists(e)]
def _cls(e): lists(e, 1); syserror(e); return [e.cl[0]]
def _hand(e):
    h = lists(e); l = [r for v in e.need.values() for r in v]; return [e.r.choice(l + [0])]
def _clear(e): h = lists(e); return [h + C['resourcesneeded']]
def _nolist(e): lists(e); r = e.alloc(0x88); return [r]
def _cust(e):
    h = lists(e); cvarf(e, UPL, float(B(e))); p = e.alloc(0xA4); e.wu(h + C['customdata'] + 0xA0, 0x1234); pl = 0x5EF1A0 + 29 * 4; e.wu(pl, e.fn('PlayerCustomization', 'v', 'pp')); edicts(e, 8)
    def mk(e, a): c = e.alloc(0xA4) if a[1] else 0; e.w(c + 4, e.rd(a[1], 0x88)); e.wu(c + 0xA0, e.ru(a[0] + 0xA0)); e.wu(a[0] + 0xA0, c); e.u.mem_write(a[4], struct.pack('<I', c)); e.u.mem_write(a[5], struct.pack('<I', 7))
    ok = e.r.choice([0, 1, 1]); e.stub('COM_CreateCustomization', ok, mk if ok else None); return [h]
def _send(e): h = lists(e); syserror(e); r = e.alloc(0x90); rset(e, r, e.r.choice(['a', 'tempdecal.wad', 'x' * 63])); return [e.r.choice(e.cl) if B(e, .95) else e.alloc(16), r, B(e)]
def _regr(e): lists(e); e.stub('SV_CreateCustomizationList'); e.stub('SV_Customization'); return []
def _est(e): lists(e); e.stub('HPAK_ResourceForHash', lambda a: e.rs.randrange(2)); return []
def _reqm(e):
    lists(e); e.stub('SV_RegisterResources'); e.stub('SV_PropagateCustomizations')
    for c in e.cl: e.wu(c + 0x10, B(e, .8)); e.wu(c + 0x4E50, B(e, .3)); B(e, .7) and e.wu(c + C['resourcesneeded'] + 0x80, c + C['resourcesneeded'], c + C['resourcesneeded'])
    return []
def _batch(e): h = lists(e); e.stub('SV_CheckFile', lambda a: e.rs.randrange(2)); return [h]
def _parse(e):
    h = lists(e); e.stub('SV_BatchUploadRequest'); cvarf(e, UPL, float(B(e))); e.stub('COM_SizeofResourceList', B(e, .7)); e.stub('SV_EstimateNeededResources'); n = e.r.choice([0, 1, 2, 4]); d = struct.pack('<h', n)
    for i in range(n): f = e.r.choice([0, 1, 2, 4, 7]); d += e.r.choice([b'', b'decal.wad', b'n' * 80]) + b'\0' + struct.pack('<BhiB', e.r.randrange(6), e.r.randrange(-9, 900), e.r.randrange(-5, 1 << 30), f) + (bytes(e.r.randrange(256) for _ in range(16)) if f & 4 else b'')
    pos = e.r.choice([0, 3]); b = e.alloc(pos + len(d) + 600); e.w(b + pos, d); sizebuf(e, NETMSG, 0x1000, b, pos + len(d) - e.r.choice([0, 0, 0, 0, 1, 4, 12, 17, 20, len(d)]) * (n > 0)); e.wu(RC, pos); e.wu(BAD, 0); return [h]
# --- the anti-cheat module
def mods(e):
    heap(e); prints(e, 'Host_Error')
    for a in MOD.values(): p = B(e, .7); e.wu(a, e.alloc(16) * p, e.r.choice([0, 900])); e.w(a + 8, bytes(15) + bytes([e.r.choice([1, 1, 2])]))
    e.w(0x7481E0, b'd:\\games\\cstrike\0'); e.wu(SEC, B(e, .95)); e.wu(STATE, e.r.choice([0, 1, 2, 3, 4, 5, 77])); D(e, REALTIME, 100.0); D(e, NEXT, e.r.choice([99.0, 100.0, 101.0])); [e.stub('Secure_' + n) for n in ('PickMaster', 'SendRequest', 'BeginDownload', 'FinishDownload')]; e.stub('Secure_IsDownloading', B(e, .3))
    e.stub('Secure_DownloadModule', 0, lambda e, a: e.wu(a[1], *e.rs.choice([(0, 0), (e.alloc(8), 9), (e.alloc(8), 9), (e.alloc(8), 0)])))
def _mod(e): mods(e); return []
def _initm(e): mods(e); argv(e, *e.r.choice([['x'], ['x'], ['x', '-insecure']])); e.wu(0x5EF670, B(e, .9)); e.wu(0x5EF4B4, B(e, .9)); return []
def _inst(e): mods(e); e.wu(STATE, e.r.choice([4, 4, 4, 4, 1])); e.stub('SV_ReconnectClients'); e.wu(0x43EBAC, B(e)); return []
def _freem(e): mods(e); a = e.alloc(32) + e.r.randrange(2); e.wu(a, e.alloc(8) * B(e), 1, 2, 3, 4, 5); return [a]
# --- start and end
def _load(e): m = e.alloc(0x190); e.wu(0x5EF8F0, m); e.wu(m + 0x180, e.cstr('{ }')); e.stub('ED_LoadFromFile'); return []
def _clr(e): clients(e, 1); edicts(e, e.r.choice([0, 1, 5])); heap(e); e.wu(0x5EF4C0, e.fn('OnFree', 'v', 'p') * B(e)); [e.wu(x, B(e, .3)) or e.wu(x + 0x7C, e.alloc(8) * B(e, .7)) for x in e.ed]; return []
def _msg(e):
    e.stub('Mem_ZeroMalloc', lambda a: e.alloc(a[0])); names = ['SayText', 'Death', 'Deathmatch1', '', 'Damage']; p = 0
    for i, n in enumerate(e.r.sample(names, e.r.randrange(5))): m = e.alloc(32); e.wu(m, 64 + i, 5); S(e, m + 8, n, 16); e.wu(m + 24, p); p = m
    e.wu(0x551F2C, p); e.wu(0x551F28, 0x99 * B(e)); e.wu(0x3791F4, e.r.choice([70, 255, 256])); return [e.r.choice([0] + [e.cstr(x) for x in names * 2 + ['ScreenFade12', 'Deat']]), e.r.choice([-1, 0, 192, 193, 5])]
def _inact(e): clients(e); prints(e); [e.wu(c + a, e.r.choice([1, 2, 3])) for c in e.cl for a in (0x80, 0x25C4)]; e.stub('COM_ClearCustomizationList'); [e.w(c + C['physinfo'], b'\7' * 256) for c in e.cl]; return []
def _drop(e): clients(e); prints(e); e.wu(SRC, B(e)); e.stub('Cmd_ForwardToServerInternal', 1); e.stub('SV_FlushRedirect'); e.wu(0x6391A4, 2); return []
def _rdelta(e): heap(e); prints(e); variadic(e, 'Sys_Error'); e.stub('UI_CopyString', lambda a: a[0]); e.wu(0x551F04, 0x55); e.stub('DELTA_Load', B(e, .8), lambda e, a: e.u.mem_write(a[1], struct.pack('<I', 0x777))); return [e.cstr('event_t'), e.cstr('delta.lst')]
def _deltas(e): e.stub('SV_RegisterDelta'); variadic(e, 'Sys_Error'); e.stub('SV_LookupDelta', lambda a: 0x40 * (e.rs.random() < .8)); return []
def dl(e):
    p = 0
    for i in range(e.r.randrange(5)): d = e.alloc(0x30); e.wu(d, B(e), 3); S(e, d + 8, e.r.choice(['', 'Player_Encode', 'X']), 32); e.wu(d + 0x2C, 0x100 + i); q = e.alloc(16); e.wu(q, p, 0x200 + i, 0x300 + i, d); p = q
    e.wu(0x551F04, p)
def _enc(e): dl(e); e.stub('DELTA_LookupEncoder', 0x4444); return []
def _down(e):
    dl(e); q = e.ru(0x551F04); q and B(e, .2) and e.wu(q + 12, 0); mods(e); e.stub('CCareerTaskManager_dCCareerTaskManager'); e.wu(0x552A78, 0x888 * B(e)); return []
def _init(e):
    clients(e, 2, 3); crtfloat(e); e.stub('Cmd_AddCommand'); e.stub('InstallCareerTaskManager'); e.stub('Cvar_RegisterVariable'); e.stub('Cvar_SetValue'); e.stub('SV_ClearFrames'); e.stub('PM_Init'); e.stub('SV_AllocClientFrames'); e.stub('SV_InitDeltas'); argv(e, *e.r.choice([['x'], ['x', '-dev']])); e.wu(0x551EFC, B(e)); e.wu(0x551854, B(e)); mods(e); return []
# --- textures
def _clean(e): p = e.alloc(24); S(e, p, e.r.choice(['', '{grass1', '~light3a', 'abcdefghijklmnop', 'abcdefghijklmnopqr', 'AaZz09'])); q = p if B(e, .4) else e.alloc(20); return [p, q]
def _sort(e): a = e.alloc(0x24); b = e.alloc(0x24); [S(e, x + 16, e.r.choice(['', 'A', 'AB', 'ABC', 'ABD', '\xe0Z', 'AA']), 16) for x in (a, b)]; return [a, b]
def wad(e, ident=b'WAD3'):
    n = e.r.randrange(5); d = b'junk' * e.r.randrange(4); o = 12 + len(d); return struct.pack('<4sii', ident, n, o) + d + b''.join(struct.pack('<iiibbbb16s', 9 * i, 5, 6, 67, 0, 0, 0, e.r.choice([b'grass', b'Wall3', b'{x', b'~lamp', b'AAA'])) for i in range(n))
def _wads(e):
    heap(e); variadic(e, 'Sys_Error'); files = {'halflife.wad': wad(e), 'cstrike.wad': wad(e, b'WAD2'), 'cs_dust.wad': wad(e), 'bad.wad': wad(e, b'PACK'), 'short.wad': b'WAD3\1\0\0\0\x0c\0\0\0abc'}; fs(e, files)
    st = {'s': 0}
    def tok(a):
        if a[0]: st['s'] = a[0]
        p = st['s']; d = e.cs(a[1])
        while p and e.rd(p, 1) != b'\0' and e.rd(p, 1) in d: p += 1
        if not p or e.rd(p, 1) == b'\0': st['s'] = 0; return 0
        q = p
        while e.rd(q, 1) != b'\0' and e.rd(q, 1) not in d: q += 1
        if e.rd(q, 1) == b'\0': st['s'] = 0
        else: e.u.mem_write(q, b'\0'); st['s'] = q + 1
        return p
    e.stub_addr(0x22DB9D, 'strtok', 'p', 'c', [('s', 'o'), ('s', 's')], tok); n0 = [0]
    def re_(a): p = e.alloc(a[1] + 4); (a[0] and e.w(p, e.rd(a[0], min(a[1], 36 * 30)))); return p
    e.stub_addr(0x22E1E7, 'realloc', 'p', 'c', [('s', 'p'), ('s', 'i')], re_); e.wu(0x551FEC, e.r.choice([0, 3]), 0, 0)
    l = [e.r.choice(['\\quiver\\valve\\', 'c:/x/', '', 'a\\b/']) + e.r.choice(['halflife.wad', 'cstrike', 'cs_dust.wad', 'halflife.wad', 'cs_dust.wad', 'pldecal.wad'] + ['bad.wad', 'short.wad', 'none.wad'] * B(e, .4)) for _ in range(e.r.randrange(5))]; return [e.cstr(';'.join(l) + ';' * B(e))]
CASES = [case('SV_CheckFile', _check, n=100), case('SV_ClearResourceList', _clear, n=30), case('SV_ClearResourceLists', _cls, n=30), case('SV_MoveToOnHandList', _hand, n=60), case('SV_CreateCustomizationList', _cust, n=100), case('SV_Customization', _send, n=200), case('SV_RegisterResources', _regr, n=30), case('SV_EstimateNeededResources', _est, n=60), case('SV_RequestMissingResourcesFromClients', _reqm, n=100), case('SV_BatchUploadRequest', _batch, n=200), case('SV_ParseResourceList', _parse, n=300),
         case('SV_GetServerModuleName', _mod, n=2), case('SV_GetClientModuleName', _mod, n=2), case('SV_PrintSecurityDownloaded', _mod, n=2), case('SV_PrintSecurityError', _mod, n=2), case('SV_PrintSecurityUpdated', _mod, n=2), case('SV_FreeSecureModule', _freem, n=20), case('SV_CheckSecurityUpdate', _mod, n=200), case('SV_InitSecurityModules', _initm, n=100), case('SV_InstallSecurityModules', _inst, n=200),
         case('SV_LoadEntities', _load, n=2), case('SV_ClearEntities', _clr, n=60), case('RegUserMsg', _msg, n=300), case('SV_InactivateClients', _inact, n=60), case('SV_Drop_f', _drop, n=10), case('SV_RegisterDelta', _rdelta, n=20), case('SV_InitDeltas', _deltas, n=40), case('SV_InitEncoders', _enc, n=30), case('SV_Init', _init, n=20), case('SV_Shutdown', _down, n=60),
         case('CleanupName', _clean, n=60), case('lump_sorter', _sort, n=100), case('TEX_InitFromWad', _wads, n=300)]
