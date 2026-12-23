"""session messages, server list, cable watch (src/ui/session_screens_c2.c)"""
from net22lib import *
sizes({0x0E9120: 0x47, 0x0E8B60: 0x147, 0x0E9110: 5, 0x0E90F0: 0x10, 0x0E8DF0: 0xB, 0x0E9090: 0xB})
def frame(e, open_, last='IN_Commands', k=2, nstk=0):
    for n in ('Live_Frame', 'Scr_F4CD0', 'Session_F79F0', 'SCR_UpdateScreen', 'Controller_Update', 'NetCable_Check', 'GameSession_ReceiveStreams', 'Cbuf_AddText', 'Cbuf_Execute'): e.stub(n)
    e.stub('UI_IsDialogOpen', open_); e.wu(0x551854, B(e)); clock(e); e.b(0x5619E4, 1); escape(e, last, k, nstk=nstk)
def _screen(e): frame(e, B(e, .3)); return []
def _change(e): frame(e, B(e, .3), nstk=0); return [B(e)]
def _busy(e):
    e.b(0x5D3558, B(e)); e.wu(0x5D3538, 0x3089705F); e.wu(0x5D3540, 0, 0, e.r.choice([0, 30000, 40000, 35000]), 0, B(e)); clock(e); e.stub('LoadScreen_Progress'); e.wu(0x5520B4, B(e, .3)); e.wi(0x37A5B8, e.r.choice([-3, 0, 5])); e.wi(0x5520A8, e.r.choice([0, 5, 6]))
    e.stub_addr(0x200E3D, 'QueryPerformanceFrequency', 'i', 'r', [('s', 'o')], 1, lambda e, a: e.wu(a[0], 1000000, 0)); return []
def browser(e): s = session(e); libc(e); clock(e, step=e.r.choice([0, 10, 260])); cells(e); e.stub('GameSession_SendFindGame'); unstub(e, 'UITable_Clear'); table(e); return s
def _reset(e): browser(e); return []
def _start(e): return [browser(e)]
def _refresh(e): browser(e); e.wu(0x5BD9D4, e.r.choice([0, 100000, 99000])); return []
def _stop(e): session(e); clock(e); return []
def _cmds(e): e.stub('GameSession_StartBrowse'); e.stub('GameSession_ConnectSelected'); e.stub('GameSession_F1770'); e.stub('HostRestartMap'); return []
def _wait(e):
    s = session(e); clock(e, step=1000); st(e, s, haveAddr=B(e, .2)); n = [e.r.randint(1, 9)]
    def poll(e, a):
        n[0] -= 1
        if n[0] == 0: st(e, s, haveAddr=1)
    e.stub('GameSession_PollAddress', 0, poll); e.stub('SessionScreen_NetworkNotFound'); return []
def _cable(e):
    s = session(e); st(e, s, cable=B(e), cableNeeded=B(e, .9)); e.b(0x552309, B(e, .9)); e.stub('UI_IsDialogOpen', B(e, .7)); e.stub('Cbuf_AddText'); e.wu(0x551854, B(e, .3)); e.wu(0x552084, B(e, .1)); e.wu(0x552080, B(e, .1)); e.wi(0x5259E0, e.r.choice([2, 3, 2, 3, 4])); e.wu(0x74A27C, B(e, .3)); e.wu(0x551CBC, 5)
    d = e.alloc(0x398); e.wu(d + 0xBC, e.r.choice([0, 1000])); e.wu(0x5523D4, d * B(e, .8)); return []
def _check(e):
    s = session(e); st(e, s, cable=B(e), cableNeeded=0); e.stub('UI_IsDialogOpen', B(e)); clock(e); e.wu(0x5BD9D0, e.r.choice([0, 5])); e.stub('XNetGetEthernetLinkStatus', e.r.randrange(4)); e.stub('NetCable_UpdateDialog'); return [e.r.choice([0, 500, 501, 100000, 99999, 99498, 99000])]
def _late(e): clock(e, step=e.r.choice([0, 1000, 2001])); e.wu(0x5BD9C8, e.r.choice([0, 99000, 98000]), e.r.choice([0, 1000])); e.stub('SessionScreen_HighLatency'); return [e.r.choice([0.1, 0.35, 0.36, 2.0])]
def _append(e):
    libc(e); s = 'x' * e.r.choice([0, 3, 7, 8, 12]); a = wstr(e, s, big=len(s) > 7 or B(e, .3))
    if B(e, .3): p = e.ru(a + 4) if e.ru(a + 24) > 7 else a + 4; k = e.r.randrange(len(s) + 1); return [a, p + 2 * k, len(s) - k]
    t = e.alloc(64); n = e.r.choice([0, 1, 4, 9]); e.h(t, *[97 + i for i in range(20)]); return [a, t, n]
CASES = [case('BusyLoop_Tick', _busy), case('ServerBrowser_Reset', _reset, n=30), case('GameSession_StartBrowse', _start, n=30), case('Cmd_SystemLinkRefreshServerList', _refresh, n=30), case('Cmd_SystemLinkStopBrowseRequest', _stop, n=3)] + \
    [case(n, _cmds, n=2) for n in ('Cmd_SystemLinkSendBrowseRequest', 'Cmd_SystemLinkConnect', 'Cmd_SystemLinkSetup', 'Cmd_HostRestart')] + [case('GameSession_WaitForAddress', _wait, n=40), case('NetCable_UpdateDialog', _cable), case('NetCable_Check', _check)] + \
    [case(n, _screen, n=20) for n in ('SessionScreen_HostQuitting', 'CL_OnDisconnect', 'SessionScreen_HostFull', 'SessionScreen_NetworkNotFound', 'SessionScreen_LiveConnectionLost', 'SessionScreen_LiveConnectionLostSurvivable', 'SessionScreen_HostKicked', 'SessionScreen_HighLatency')] + \
    [case('SessionScreen_HostChangeMap', _change, n=20), case('CL_CheckLatencyTimeout', _late, n=100), case('WString_AppendText', _append)]
