from hud23lib import *
size(a1A8020=100, a1A8090=248, a1A8190=90, a1A81F0=69, a1A8240=115, a1A8C70=850)
S = 'CHudSpectator_'
def argv(e, *l): e.argv = [e.cstr(x) for x in l]; clset(e, 'Cmd_Argc', len(l)); clset(e, 'Cmd_Argv', lambda a: e.argv[a[0]] if a[0] < len(l) else e.late('es', ''))
def angv(e):
    def f(e, a):
        for x in a[1:]:
            if x: e.u.mem_write(x, struct.pack('<3f', *[e.rs.uniform(-1, 1) for _ in range(3)]))
    clset(e, 'AngleVectors', fn=f)
def spc(e, main=None):
    """gHUD.m_Spectator and what its functions use"""
    cl(e); c = e.r.choice; o = SPEC; e.wu(o, e.vtable('CHudBase', 6)); e.set(o, 'CHudSpectator', m_iDrawCycle=B(e), m_lastHudMessage=e.r.randrange(8), m_iObserverFlags=e.r.getrandbits(10), m_mapZoom=c([.4, .52, 1.0, 2.99, 3.5]), m_mapOrigin=vec(e), m_cameraOrigin=vec(e), m_cameraAngles=vec(e, 180),
        m_drawnames=cvarp(e, c([0.0, 1.0, 1.0])), m_drawcone=cvarp(e, c([0.0, 1.0, 1.0, 1.0])), m_drawstatus=cvarp(e, 1.0), m_autoDirector=cvarp(e, float(B(e))), m_pip=cvarp(e, c([0.0, 1.0, 2.0, 3.0, 4.0])), m_zoomDelta=c([0.0, .01, -.01, .3]), m_moveDelta=c([0.0, 12.0, -12.0]), m_flNextObserverInput=c([0.0, 5.0, 10.0]), m_lastPrimaryObject=c([0, 1, 2, 5]), m_lastSecondaryObject=c([0, 3]))
    e.f(o + 0x5BC, *vec(e), c([1.0, 1.5, .7])); e.f(o + 0x5D0, e.r.uniform(-500, 500)); e.wi(o + 0x6D4, B(e), *[e.r.randrange(0, 300) for _ in range(4)]); [e.wi(o + 0xFFC + 4 * i, 100 + i) for i in range(13)]; e.wu(o + 0x1030, 0)
    e.wi(G['g_iUser1'], main if main is not None else c([0, 1, 2, 3, 4, 5, 6])); e.wi(G['g_iUser2'], c([0, 0, 1, 2, 5])); e.wi(G['g_iUser3'], c([0, 3])); e.wi(G['g_iScreenWidth'], c([640, 640, -9])); e.wi(G['g_iScreenHeight'], c([480, 480, -9])); clset(e, 'IsSpectateOnly', B(e, .7)); e.f(G['v_angles'], *vec(e, 180)); e.f(G['v_origin'], *vec(e)); e.f(G['v_cl_angles'], *vec(e, 180))
    e.v = viewport(e); e.panel = obj(e, 'SpectatorPanel', 0x200, 140); e.set(e.v, 'CounterStrikeViewport', m_pSpectatorPanel=e.panel); infos(e); pinfos(e, .7); angv(e)
    for n in 'CounterStrikeViewport_GetAllPlayersInfo CounterStrikeViewport_UpdateSpectatorPanel CounterStrikeViewport_ShowVGUIMenu CounterStrikeViewport_ShowDuckMessage SpectatorPanel_ShowMenu SpectatorPanel_EnableInsetView CImageLabel_LoadImage CHud_MsgFunc_ResetHUD CHud_MsgFunc_InitHUD CHudMessage_MessageAdd V_GetInEyePos V_GetChasePos LoadScreen_WriteHighPoint'.split(): e.stub(n)
    e.stub('GetClientColor', 0x380D60); en = {}
    for i in range(18):
        a = e.alloc(0x730); e.wi(a, i); en[i] = a * B(e, .9 if i else 1); e.wi(a + 4, B(e, .8)); e.b(a + 0x204, c([0, 3, 3])); e.f(a + 0x6C0, *vec(e), *vec(e, 180))
    en[1] = en[1] or cent(e, 1); clset(e, 'GetEntityByIndex', lambda a: en.get(c2lib._s(a[0]), 0)); clset(e, 'GetLocalPlayer', en[1]); e.en = en; clset(e, 'GetClientTime', 5.0)
    e.wu(e.panel + 0xF8, 0x5000); d = e.alloc(16); [e.wu(d + 4 * i, e.fn(n, 'i', val=B(e))) for i, n in enumerate(['IsRecording', 'IsPlayingback'])]; e.wu(0x5430E8 + 0x154, d); hud(e, m_iIntermission=B(e, .15), m_flTime=7.0); clset(e, 'GetCvarFloat', lambda a: e.rs.choice([0.0, 90.0])); clset(e, 'GetLevelName', e.cstr('maps/a.bsp')); return o
def _mode(e): spc(e); argv(e, 'spec_mode', *[str(e.r.randrange(-1, 8)) for _ in range(e.r.randrange(4))]); return []
def _spray(e): spc(e); t = e.alloc(0x44); e.f(t + 16, e.r.choice([1.0, .5]), *vec(e)); e.wi(t + 0x30, 5); clset(e, 'PM_TraceLine', t); e.stub_addr(0x22C5B1, 'sprintf', 'i', 'c', [('s', 'o'), ('s', 's'), ('s', 'd'), ('s', 'd'), ('s', 'd'), ('s', 'i')], 5, lambda e, a: e.u.mem_write(a[0], b'spray\0')); return []
def _help(e):
    spc(e); e.stub('SetLocalisedText', fn=lambda e, a: e.w(a[1], e.rs.choice([b'', b'\r\nab\rc%'])))
    if B(e): e.wu(G['gViewPort'], 0)
    return []
def _menu(e): spc(e); argv(e, *['spec_menu', e.r.choice(['0', '1', '7'])][:e.r.choice([1, 2, 2])]); return []
def _togg(e):
    spc(e); p = obj(e, 'Panel', 0xBC, 140); e.virtual(p, 'Panel', 'isVisible', B(e)); e.set(e.v, 'CounterStrikeViewport', m_pScoreBoard=p * B(e, .8)); e.stub('ScorePanel_Open'); e.b(G['g_ClientVoiceMgr'] + 0x7CAC, 1); e.wu(G['g_ClientVoiceMgr'] + 0x7C40, obj(e, 'IVoiceStatusHelper', 16, 8)); clset(e, 'GetMaxClients', e.r.choice([1, 2, 9]))
    if B(e, .1): e.wu(G['gViewPort'], 0)
    return []
def _init(e):
    spc(e); heap(e); k = e.r.randrange(8); it = [0]
    def rv(a): it[0] += 1; return 0 if it[0] == k + 1 else e.alloc(20)
    clset(e, 'RegisterVariable', rv); l = [e.alloc(8) for _ in range(e.r.randrange(4))] + [0]
    for a, b in zip(l, l[1:]): e.wu(a + 4, b)
    e.wu(HUD, l[0]); return [SPEC]
def _tok(e, a):
    """COM_ParseFile: words, braces"""
    p = a[0]; b = e.cs(p) if p else b''; i = 0
    while i < len(b) and b[i] in b' \n': i += 1
    j = i
    if i < len(b) and b[i:i + 1] == b'"': j = b.index(b'"', i + 1); w = b[i + 1:j]; j += 1
    elif i < len(b) and b[i:i + 1] in (b'{', b'}'): w = b[i:i + 1]; j = i + 1
    else:
        while j < len(b) and b[j] not in b' \n': j += 1
        w = b[i:j]
    e.u.mem_write(a[1], w + b'\0'); return p + j if w or j > i else 0
def _find(e):
    cl(e); t = e.r.choice(['{ "classname" "worldspawn" } { "origin  " "1 2 3" "angle" "%s" "classname" "info" } { "classname" "other" "angles" "4 5 6" "origin" "7 8 9" }', '', '{ "a" "b" } x { "c" "d" }', '{ "a" "b" "c" } ', '{ "a" "b" "angle" "%s" ', '{ "a"', '{', '{ } { "classname" "infox" "classname" "inf" }']); t = t.replace('%s', e.r.choice(['90', '-1', '-2', '0', '-1.5']))
    m = e.alloc(0x200); e.wu(m + 0x180, e.cstr(t)); w = cent(e, 0); e.wu(w + 0x70C, m * B(e, .95)); clset(e, 'GetEntityByIndex', w * B(e, .95)); clset(e, 'COM_ParseFile', lambda a: _tok(e, a)); e.stub('UTIL_StringToVector', fn=lambda e, a: e.f(a[0], 1.0, 2.0, 3.0)); return [e.cstr(e.r.choice(['info', 'other', 'none'])), e.alloc(12), e.alloc(12)]
def _start(e): o = spc(e); e.stub('UTIL_FindEntityInMap', [int(e.r.random() < .3) for _ in range(5)] + [0], lambda e, a: e.f(a[1], 5.0, 6.0, 7.0)); return [o]
def _vid(e): o = spc(e); clset(e, 'SPR_Load', lambda a: e.rs.randrange(100)); return [o]
def _draw(e):
    o = spc(e, e.r.choice([0, 3, 4, 5, 5, 5, 6])); [e.f(o + 0xF30 + 12 * i, e.r.uniform(0, 640), e.r.uniform(0, 480), e.r.choice([-1.0, 1.0])) for i in range(17)]
    for i in range(1, 18): e.wu(PINFO + 0x14 * i, e.cstr('Name%d' % (i * i * i)))
    return [o, 5.0]
def _dir(e):
    o = spc(e); c = e.r.choice([1, 2, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0]); e.stub('BufferedLocaliseText', 0x5000); f = struct.pack('<6f', *[e.r.uniform(0, 9) for _ in range(6)]); r = e.r.randrange
    d = {2: struct.pack('<hhi', r(3), r(4), r(999)), 3: bytes([r(8)]), 4: struct.pack('<6h', *[r(-999, 999) for _ in range(6)]), 5: f, 6: bytes([r(4)]) + struct.pack('<I', e.r.getrandbits(32)) + f + b'hello world' * r(15) + b'\0', 7: b'snd.wav\0' + f, 8: struct.pack('<iih', 3, 7, 1), 9: b'banner\0', 12: b'say hi\0'}.get(c, b''); m = msgr(e, 0, bytes([c]) + d + b'\0' * 4); m[0] = len(d) + 5 if B(e, .97) else 0; return [o] + m
def _ent(e): spc(e); return [e.en[e.r.randrange(6)]]
def _next(e):
    o = spc(e)
    if B(e, .3): [e.wu(PINFO + 0x14 * i, 0) for i in range(18)]
    return [o, B(e)]
def _player(e): o = _next(e)[0]; return [o, e.cstr(e.r.choice(['player3', 'Player9', 'nobody']))]
def _btn(e): o = spc(e); b = 0; [exec('') for _ in ()]; b = sum(x for x in (1, 0x800, 0x20, 8, 16, 0x200, 0x400) if B(e, .4)); e.wu(G['gViewPort'], e.v * B(e, .95)); return [o, b]
def _modes(e): return [spc(e), e.r.randrange(-1, 8), e.r.choice([-1, 0, 1, 2, 3])]
def _layer(e): o = spc(e); m = e.alloc(0x200); e.wi(m + 0x48, e.r.choice([12, 48, 47, 5])); e.wu(o + 0x1030, m * B(e)); return [o]
def _ents(e):
    o = spc(e); w = lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *[e.rs.uniform(-1, 1) for _ in range(3)])); e.mc.act[e.ru(e.ru(0x543230) + 0x30)] = e._mk('WorldToScreen', 'i', [('s', 'v'), ('s', 'o')], 'c', w, lambda a: e.rs.random() < .3)
    for n in ('V_GetInEyePos', 'V_GetChasePos'): e.stub(n, fn=lambda e, a: [e.u.mem_write(x, struct.pack('<3f', *[e.rs.uniform(-99, 99) for _ in range(3)])) for x in a[-2:]])
    for i in range(128):
        k = e.r.randrange(1, 17); 
        if B(e, .06) and e.en[k]: e.wu(o + 0x6E8 + 16 * i, 100 + i, e.en[k])
    if e.ri(G['g_iUser1']) == 3 and e.rf(e.ru(o + 0xF10) + 12) in (3.0, 4.0): e.wi(G['g_iUser1'], 6)   # roaming with a map inset: the original draws the camera at uninitialised coordinates
    return [o]
def _old(e): o = spc(e); [e.w(o + 0x6E8 + 16 * i, struct.pack('<iid', i + 1, 0x5000, e.r.choice([4.0, 5.0, 6.0]))) for i in range(128)]; return [o]
def _over(e): o = spc(e); [e.stub(S + n) for n in ('DrawOverviewLayer', 'DrawOverviewEntities', 'CheckOverviewEntities')]; return [o]
def _add(e): o = spc(e); k = e.r.randrange(130); [e.wu(o + 0x6E8 + 16 * i, 1, 0x5000) for i in range(min(k, 128))]; return [o, e.r.choice([0, 0, 1, 1, 1, 2]), e.en[e.r.randrange(1, 9)], e.cstr(e.r.choice(['models/w_c4.mdl', 'models/w_backpack.mdl', 'models/hostage1.mdl', 'models/scientist2.mdl', 'models/x.mdl']))]
def _death(e): return [_add(e)[0], e.r.randrange(4)]
def _list(e): o = _add(e)[0]; return [o, 77, 0x5000, e.r.uniform(0, 100)]
def _chk(e):
    o = spc(e); e.f(e.ru(o + 0xF10) + 12, e.r.choice([0.0, 1.0, 1.5, 2.0, 3.0, 4.7])); e.wi(G['g_iTeamNumber'], e.r.randrange(4))
    if B(e, .1): e.wu(o + 0xF10, 0)
    if B(e, .1): clset(e, 'GetLocalPlayer', 0)
    if B(e, .1): e.wu(G['gViewPort'], 0)
    if B(e, .1): e.wu(0x5431B4, 0)
    if B(e, .1): e.set(e.v, 'CounterStrikeViewport', m_pSpectatorPanel=0)
    return [o]
def _reset(e): o = _start(e)[0]; e.w(o + 0x57C, e.r.choice([b'maps/a.bsp', b'maps/b.bsp', b''])); e.wu(o + 0x6E8, 5, 6); return [o]
def _data(e): return [spc(e)]
CASES = [case('SpectatorMode_f', _mode, n=60), case('SpectatorSpray_f', _spray, n=30), case('SpectatorHelp_f', _help, n=20), case('SpectatorMenu_f', _menu, n=20), case('ToggleScores_f', _togg, n=60), case(S + 'Init', _init, n=30), case('UTIL_FindEntityInMap', _find, n=200), case(S + 'SetSpectatorStartPosition', _start, n=30),
         case(S + 'VidInit', _vid, n=2), case(S + 'Draw', _draw, n=80), case(S + 'DirectorMessage', _dir, n=200), case(S + 'IsActivePlayer', _ent, n=60), case(S + 'FindNextPlayer', _next, n=80), case(S + 'FindPlayer', _player, n=80), case(S + 'HandleButtonsDown', _btn, n=200), case(S + 'SetModes', _modes, n=250),
         case(S + 'DrawOverviewLayer', _layer, n=300), case(S + 'DrawOverviewEntities', _ents, n=80, note='roaming with a map inset is left out: the original uses uninitialised coordinates there'), case(S + 'CheckOverviewEntities', _old, n=5), case(S + 'DrawOverview', _over, n=60), case(S + 'AddOverviewEntity', _add, n=200), case(S + 'DeathMessage', _death, n=30),
         case(S + 'AddOverviewEntityToList', _list, n=30), case(S + 'CheckSettings', _chk, n=200), case(S + 'Reset', _reset, n=30), case(S + 'InitHUDData', _data, n=30)]
