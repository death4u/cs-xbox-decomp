"""the menus over the game (src/ui/ingame_c2.c)"""
from xui21lib import *
from test_xboxui_client_c21 import screen, link, args
from test_launcher_c21 import cr, texts, launch, MAPS
sizes({0xE5000: 0x2EC, 0xE5370: 0x3FA, 0xE5770: 0x265, 0xE59E0: 0x3FA, 0xE5DE0: 0x265, 0xE6160: 8, 0xE6280: 0x39, 0xE6430: 0xD, 0xE6440: 0x31, 0xE6480: 0xB5A, 0xE6FE0: 0x54, 0xE7220: 0x97A, 0xE7BA0: 0x54, 0xE7C00: 0x8A, 0xE7C90: 0x97A})
def U(name, f, **kw):
    def s(e): ui(e); cr(e); return f(e) or []
    return case(name, s, **kw)
def teams(n):
    def f(e):
        d = screen(e, n, 'x', table(e, 4, cells=3, choices=2)); link(e, d); k = e.r.randrange(7); p = e.alloc(0x60 * 8); e.wu(0x554244, p, p + 0x60 * k); e.b(0x554344, B(e)); e.f(0x37772C, e.r.choice([0.0, 1.0, -1.0])); e.w(0x5548E8, b'Host\0')
        for i in range(k): e.w(p + 0x60 * i, e.r.choice([b'Host\0', b'Hosts\0', b'\0', b'Guest\0'])); e.b(p + 0x60 * i + 0x48, e.r.randrange(4) | e.r.choice([0, 1, 2, 3, 3, 4]) << 2 | e.r.randrange(8) << 5)
    return f
def printf_(e):
    """float output needs the start-up code of the C library"""
    def f(e, a):
        sp = e.u.reg_read(UC_X86_REG_ESP) + 12; fm = e.cs(a[1]).decode(); v = struct.unpack('<d', e.rd(sp, 8))[0] if 'f' in fm else e.ri(sp); e.log[-1][1].append(('f' if 'f' in fm else 'i', v)); e.u.mem_write(a[0], (fm % v).encode() + b'\0')
    e.stub_addr(0x22C5B1, 'sprintf', 'i', 'c', [('s', 'o'), ('s', 's')], fn=f)
def _stats(e):
    printf_(e); d = screen(e, 'InGame_StatsDisplay', 'x', 0); e.wu(d + 0x384, table(e, 11, cells=3, choices=2)); link(e, d)
    v = [e.r.choice([0, 5, 12345678, -1, 77]) for _ in range(26)]; v[20:24] = [e.r.choice([0, 1, 30, 777, 0xFFFFFFFF]), e.r.choice([0, 3, 9]), e.r.randrange(30), e.r.choice([0, 3, 0x80000001])]
    e.stub('UTIL_GetPlayerStats', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<26I', *[x & 0xFFFFFFFF for x in v])))
def _score(e):
    d = screen(e, 'Scoreboard', 'x', 0); texts(e, d, 5); link(e, d); e.wu(0x552B7C, e.alloc(0xB00)); e.stub('ScorePanel_Simulate'); e.stub('UI_PopScreen'); e.stub('GetRoundTimeLeft', e.r.choice([0.0, 59.9, 125.2])); e.stub('CStopwatch_GetSeconds', e.r.choice([3.0, 10.0, 10.5]))
    e.wi(0x74A27C, B(e)); e.f(0x37772C, e.r.choice([0.0, 1.0, 1.0])); e.b(0x3A4026, B(e)); e.b(0x5BD9B8, B(e), B(e)); e.b(0x5D3508, B(e)); e.h(0x5548D0, *[ord(c) for c in 'Corruption'], 0)
    e.stub('QueryPerformanceCounter', 1, fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 123456))); e.stub_addr(0x200E3D, 'QueryPerformanceFrequency', 'i', 'r', [('s', 'o')], 1, fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 733333333)))
    def fmt(e, a): sp = e.u.reg_read(UC_X86_REG_ESP); m, s = e.ri(sp + 12), e.ri(sp + 16); e.log[-1][1].append(('i', m * 100 + s)); e.u.mem_write(a[0], ('%d:%02d' % (m, s)).encode('utf-16le') + b'\0\0')
    e.stub_addr(0x22D313, 'swprintf', 'i', 'c', [('s', 'o'), ('s', 's')], fn=fmt)
def _down(e): e.stub('QueryPerformanceCounter', 1, fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 123456)) if a[0] >= STK0 else e.w(a[0], struct.pack('<q', 123456)))
def _up(e):
    e.stub('CStopwatch_Start'); e.stub('CStopwatch_GetSeconds', e.r.choice([0.01, 0.05, 0.051, 0.2, 0.2, 0.2, 0.5, 0.6])); e.wi(0x3852F8, 1); e.f(0x384F8C + 0xE0, e.r.choice([0.0, 0.0, 0.39, 0.5, -0.5]), e.r.choice([0.0, 0.0, -0.4, 0.5, -0.5]))
    link(e, *((screen(e, 'Buy', e.r.choice(['buymenu', 'other']), 0),) if B(e, .8) else ()))
def _leave(e): launch(e); e.wi(0x552084, B(e, .2)); e.wi(0x552080, B(e, .2)); e.wi(0x5259E0, e.r.randrange(1, 6)); e.wi(0x5259E4, 7); e.stub('GameSession_SendLeaving'); e.stub('GameSession_SendHostQuit')
def _set(e): args(e, *('SetNext', 'de_dust', 'x')[:e.r.randrange(1, 4)])
def maps(n):
    def f(e): a, b = B(e), B(e); e.wi(0x5523B8, a, b); link(e, screen(e, n, 'x', table(e, 21 if B(e, .3) else 19 + a + b, cells=1))); e.h(0x5548D0, *[ord(c) for c in e.r.choice(MAPS)], 0)
    return f
def _team(e): e.stub_addr(0x3B970, 'Cbuf_AddText', 'v', 'c', [('edi', 's')]); e.w(0x526DC0, e.r.choice([b'Auto', b'CT', b'T', b'Spectator', b'X']) + b'\0')
CASES = [U('XUI_TeamSelectRootSimulate', teams('TeamSelect_Root'), n=100), U('XUI_TeamSelectStartSimulate', teams('TeamSelect_StartMenu'), n=100), U('XUI_TeamSelectRootSinglePlayerSimulate', teams('TeamSelect_RootSinglePlayer'), n=100),
    U('XUI_TeamSelectStartSinglePlayerSimulate', teams('TeamSelect_StartMenuSinglePlayer'), n=100), U('XUI_InGameStatsDisplayInit', _stats, n=100), U('XUI_ScoreboardSimulate', _score), U('XUI_BuyButtonDown', _down, n=3), U('BuyMenu_ButtonUp', _up),
    U('XUI_AllowInputPolling', _set, n=3), U('XUI_SystemLinkHostEndSession', _leave, n=3), U('XUI_SystemLinkClientEndSession', _leave, n=100), U('XUI_SetNextMap', _set, n=10), U('XUI_SetNextTeam', _set, n=10), U('XUI_ChangeTeamsConfirmed', _team, n=20),
    U('XUI_ChangeMapsOnEntry', maps('ChangeMaps'), n=400), U('XUI_VoteMapOnEntry', maps('PlayerMapVoting'), n=400)]
