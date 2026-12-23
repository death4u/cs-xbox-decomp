from hud23lib import *
MSG = {n: s[0] for n, s in c2lib.SIGS.items() if n.startswith('MsgFunc_') and s[0] < 0x1A7000}
size(a1A5D70=17, a1A5D80=71, a1A5DD0=13, a1A5DE0=32, a1A5E00=19, a1A5E20=28, a1A5E40=84, a1A5EA0=19, a1A5EC0=19, a1A5EE0=19, a1A5F00=21, a1A5F20=22, a1A5F40=18, a1A5F60=71, a1A5FB0=15, a1A5FC0=265, a1A60D0=93, a1A6130=76, a1A6180=42, a1A6260=135, a1A62F0=22, a1A6310=55,
     a1A6350=18, a1A6370=30, a1A6390=27, a1A63B0=26, a1A63D0=26, a1A63F0=26, a1A6410=30, a1A6430=26, a1A6450=88, a1A64B0=76, a1A6500=29, a1A6520=27, a1A6540=27, a1A6560=28, a1A6580=26)
def _exec(e): cl(e); e.stub('Cbuf_AddText'); e.stub('Cbuf_Execute'); return [e.cstr(e.r.choice(['maps/de_dust', 'x' * 200, 'x' * 240, '']))]
def tlist(e, a):
    n = e.r.randrange(5); l = [e.alloc(12) for _ in range(n)]
    for i, x in enumerate(l): e.f(x, 10.0 + i); e.wu(x + 8, l[i + 1] if i + 1 < n else 0)
    e.wu(a, n, 0); e.f(a + 8, 2.0); e.wu(a + 12, l[0] if l else 0, l[0] if l else 0, l[-1] if l else 0)
def _old(e): heap(e); a = e.alloc(24); tlist(e, a); return [a, e.r.choice([5.0, 12.0, 12.5, 13.0, 50.0])]
def _dtor(e): heap(e); return [e.alloc(64), e.r.choice([0, 1, 2, 3])]
def _self(e): return [e.alloc(64)]
def _col(e): infos(e); return [0, e.r.choice([-1, 0, 5, 16, 17, 18, 30]), e.alloc(12)]
def _col2(e): r = _col(e); [xinfo(e, i, teamnumber=e.r.choice([-1, 0, 4, 5])) for i in range(18)]; return r
def _ack(e): hud(e, m_iWeaponBits=e.r.choice([5, 1 << 31, 0]), m_iFontHeight=e.r.randrange(40)); return [0]
def _lab(e):
    v = viewport(e, .8)
    if v and B(e, .8): p = obj(e, 'Panel', 0xBC, 140); e.set(v, 'CounterStrikeViewport', m_pScoreBoard=p); e.virtual(p, 'Panel', 'isVisible', B(e))
    return [0]
def _none(e): cl(e); hud(e, m_bGunSmoke=B(e)); return []
STATS = 'CPlayerStats'
def stats(e): o = obj(e, STATS, 0x530, 24); e.wu(G['g_pPlayerStats'], o); return o
def _msg(e):
    cl(e); viewport(e, .85); stats(e); e.b(G['g_bWasOnlineRanked'], B(e))
    for n in c2lib.SIGS:
        if n.endswith('_') and n.startswith('MsgFunc_') or n.startswith('CHud_MsgFunc') or n.startswith('CounterStrikeViewport_MsgFunc') or n in ('Xbox_StartRoundEndFade', 'Xbox_StatsReport', 'Xbox_StatsStart'): e.stub(n, 7)
    for i in range(3): rbytes(e, XINFO + 16 * i, 16)
    return msg(e, e.r.choice([8, 8, 2, 1]), None if B(e, .7) else bytes(e.r.choice([0, 1, 200]) for _ in range(8)))
def _menu(e):
    v = viewport(e, .85); t = e.r.uniform(5, 50); e.stub('CounterStrikeViewport_ShowCommandMenu'); e.stub('CounterStrikeViewport_HideCommandMenu')
    if v: e.set(v, 'CounterStrikeViewport', m_StandardMenu=e.r.randrange(9), m_pCurrentCommandMenu=B(e, .7) * 0x5000, m_flMenuOpenTime=t + e.r.choice([0.0, -.2, -.4, -3.0]))
    hud(e, m_flTime=t); return []
ELEMS = 'm_Ammo m_Health m_SayText m_Spectator m_Geiger m_Train m_Battery m_Flash m_Message m_StatusBar m_DeathNotice m_AmmoSecondary m_TextMessage m_StatusIcons m_AccountBalance m_RoundTimer m_ProgressBar m_UseIcon m_Menu'.split()
def chud(e):
    h = e.alloc(0x1C00); e.randomize(h, 0x1C00 // 4)
    for n in ELEMS: e.wu(h + e.off('CHud', n)[0], e.vtable('CHudBase', 6))
    e.wu(G['g_ClientVoiceMgr'], e.vtable('CVoiceStatus', 20)); return h
def hlist(e, h):
    l = [e.alloc(8) for _ in range(e.r.randrange(4))] + [0]
    for a, b in zip(l, l[1:]): e.wu(a + 4, b)
    e.wu(h, l[0])
def _hinit(e):
    cl(e); heap(e); h = chud(e); hlist(e, h); clset(e, 'RegisterVariable', lambda a: e.alloc(20)); clset(e, 'GetCvarPointer', lambda a: e.alloc(20)); clset(e, 'GetCvarFloat', lambda a: e.rs.choice([0.0, 1.7, 4096.0]))
    if B(e): stats(e)
    for n in ('Xbox_StartRoundEndFade', 'CreatePlayerStats', 'ServersInit', 'CHud_MsgFunc_ResetHUD'): e.stub(n, 0x5000)
    e.b(G['g_ProfileOptions'] + 3, B(e)); return [h]
def _hcon(e): h = e.alloc(0x1C00); e.randomize(h, 0x1C00 // 4); return [h]
def _hdes(e):
    heap(e); h = chud(e); hlist(e, h); tlist(e, G['g_Shells']); e.wu(h + 0xF4, *[e.alloc(16) * B(e) for _ in range(3)]); e.wu(G['g_serversThinkActive'], B(e) * e.alloc(16)); e.stub('CHudServers_Destruct'); return [h]
NAMES = ['number_%d' % i for i in range(3)] + ['a_very_long_sprite_name_x', 'a_very_long_sprite_name_y', 'bucket1', 'selection']
def _idx(e):
    h = e.alloc(0x100); n = e.r.randrange(len(NAMES) + 1); a = e.alloc(24 * 8); [e.w(a + 24 * i, NAMES[i].encode()[:24]) for i in range(n)]; e.wi(h + 0x10, n); e.wu(h + 0xFC, a); return [h, e.cstr(e.r.choice(NAMES + ['nothing']))]
def _vid(e):
    cl(e); heap(e); h = chud(e); n = 9; l = e.alloc(0x98 * n)
    for i in range(n): p = l + 0x98 * i; e.w(p, (NAMES[i % 5] if i < 8 else 'number_0').encode()[:63]); e.w(p + 64, b'640hud%d' % i); e.wi(p + 0x84, 640 if i == 8 else e.r.choice([320, 640, 640])); e.wi(p + 0x88, *[e.r.randrange(256) for _ in range(4)])
    clset(e, 'SPR_Load', lambda a: e.rs.randrange(1, 90)); clset(e, 'SPR_GetList', l, lambda e, a: e.w(a[1], struct.pack('<i', n)) if (DATA(a[1])) else e.u.mem_write(a[1], struct.pack('<i', n))); e.wi(G['g_iScreenWidth'], 640)
    if B(e): e.wu(h + 0xC, 0)
    else: c = n; e.wu(h + 0xC, l); e.wi(h + 0x10, 9, n); e.wu(h + 0xF4, e.alloc(64)); r = e.alloc(16 * 9); rbytes(e, r, 144); e.wu(h + 0xF8, r); s = e.alloc(24 * 9); e.w(s + 48, b'number_0'); e.wu(h + 0xFC, s)
    return [h]
def DATA(a): return c2lib.DATA0 <= a < c2lib.DATA1 or c2lib.SCR <= a < c2lib.SCR_END
def _base(e): return [e.cstr(e.r.choice(['cstrike', 'a/b/cstrike.dir', 'c:\\games\\tfc', 'tfc.', '.x', 'x', 'a.b/c', '/a', 'ab/'])), e.alloc(64)]
def _isg(e): cl(e); clset(e, 'GetGameDirectory', e.r.choice([0, e.cstr(''), e.cstr('d:/games/tfc'), e.cstr('cstrike')])); return [e.cstr(e.r.choice(['tfc', 'CSTRIKE']))]
def _fov(e):
    cl(e); d = e.alloc(16); [e.wu(d + 4 * i, e.fn(n, 'i', val=B(e))) for i, n in enumerate(['IsRecording', 'IsPlayingback'])]; e.wu(0x5430E8 + 0x154, d); e.stub('ClientDemo_WriteBuffer', fn=lambda e, a: e.log[-1][1].append(('bytes', bytes(e.u.mem_read(a[2], a[1]))))); e.f(G['g_lastFOV'], 40.0); e.f(G['g_demozoom'], 90.0); return []
def _setfov(e):
    cl(e); clset(e, 'GetGameDirectory', e.r.choice([e.cstr('tfc'), e.cstr('cstrike')])); h = e.alloc(0x200); e.wu(h + 0x100, cvarp(e, 90.0)); clset(e, 'GetCvarFloat', 1.2); setcvar(e, 'sensitivity', 3.0)
    if B(e, .8): setcvar(e, 'cl_lw', 0.0, 1.0)
    return [h] + msgr(e, 1, bytes([e.r.choice([0, 90, 40, 10, 255])]))
def _hltv(e): cl(e); clset(e, 'IsSpectateOnly', B(e, .9)); h = e.alloc(0x200); e.wu(h + 0x100, cvarp(e, e.r.choice([90.0, 80.0, 105.0, 95.0]))); return [h] + msgr(e, 2, bytes([e.r.choice([0, 1, 5, 16]), e.r.choice([0, 90, 128, 228, 40])]))
def _drawn(e): e.wu(HUD + 0xA8, cvarp(e, e.r.choice([0.0, 1.0])) * B(e, .8)); return []
CASES = [case('CL_ExecLightConfig', _exec, n=12), case('TimedList_RemoveOld', _old), case('IVoiceStatusHelper_ScalarDeletingDtor', _dtor, n=12), case('CHLVoiceStatusHelper_ScalarDeletingDtor', _dtor, n=12), case('CHLVoiceStatusHelper_Construct', _self, n=2), case('IVoiceStatusHelper_Destruct', _self, n=2),
         case('CHLVoiceStatusHelper_GetPlayerTextColor', _col2, n=100), case('CHLVoiceStatusHelper_GetAckIconHeight', _ack, n=30), case('CHLVoiceStatusHelper_CanShowSpeakerLabels', _lab, n=40), case('GunSmoke_f', _none, n=6)] + \
        [case(n, _msg, n=40) for n in sorted(MSG)] + [case(n, _menu, n=40) for n in ('OpenCommandMenu_f', 'CloseCommandMenu_f', 'ForceCloseCommandMenu_f')] + \
        [case('CHud_Init', _hinit, n=12), case('CHud_Construct', _hcon, n=2), case('CHud_Destruct', _hdes, n=40), case('CHud_GetSpriteIndex', _idx, n=60), case('CHud_VidInit', _vid, n=30), case('HUD_FileBase', _base, n=60), case('HUD_IsGame', _isg, n=30), case('HUD_GetFOV', _fov, n=12),
         case('CHud_MsgFunc_SetFOV', _setfov, n=80), case('CHud_MsgFunc_HLTV', _hltv, n=80), case('HUD_IsDrawn', _drawn, n=12)]
