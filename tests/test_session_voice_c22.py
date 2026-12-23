"""voice chat of the network session (src/ui/session_voice_c2.c)"""
from net22lib import *
sizes({0x0EF750: 0x16B, 0x0EF980: 0xCD, 0x0E9FE0: 0x1DB})
def accounts(e): [e.wu(0x561938 + 40 * i, B(e, .7), 0, B(e, .3)) for i in range(4)]
def voice(e, *real):
    for n in ('EnableProcessingMode', 'SetVoiceMask', 'SetPlaybackPriority', 'UnregisterRemoteTalker'): e.stub('XHVEngine_' + n)
    e.stub('XHVEngine_RegisterRemoteTalker', lambda a: e.rs.choice([0, 1, 0x80004005]))
    def mix(e, a): m = a[-1]; e.log.append(('mix', [('i', e.ru(m)), ('i', e.ru(e.ru(m + 4))), ('i', e.ru(e.ru(m + 4) + 4))]))
    e.stub('XHVEngine_SetPlaybackStreamVolumes', 0, mix); e.stub('XHVEngine_SetPlaybackMixBins', 0, mix)
def mutes(e, s, full=True):
    n = e.r.choice([0, 1, 3, 3, 250 if full else 2]); st(e, s, muteCount=n, muteGet=B(e, .3) * 0x99)
    for i in range(min(n, 5)): x = e.r.choice(XU + [(9, 9)]); e.wu(s + O['mutes'] + 16 * i, x[0], x[1], 0, 0)
    ok = lambda a: e.rs.choice([0, 0, 1, 0x80004005])
    e.stub('XOnlineMutelistAdd', ok); e.stub('XOnlineMutelistRemove', ok); e.stub('XOnlineMutelistGet'); accounts(e); e.wi(0x3852F8, e.r.randrange(4))
def _apply(e): s = session(e); mutes(e, s, False); st(e, s, muteGet=B(e, .2)); e.stub('GameSession_SetPlayerMuted'); return [s]
def _setmuted(e): s = session(e); mutes(e, s); e.stub('GameSession_SetPlayerMuted'); x = e.alloc(12); e.wu(x, *e.r.choice(XU + [(9, 9)]), 0); return [s, x, B(e)]
def _plmuted(e): s = session(e, players=e.r.randint(1, 4)); mutes(e, s); e.stub('GameSession_SendVoiceState'); e.stub('GameSession_UpdateVoices'); return [s, e.ru(s + 0x3C), B(e), B(e)]
def presence(e): e.b(0x5BD9EC, B(e), B(e), B(e), B(e)); e.wu(0x5BD9F0, 0x61, 0x62); e.wu(0x3A402C, e.r.choice([0xFFFFFFFF, *range(0x1C)])); e.stub('XOnlineNotificationSetState'); e.wu(0x561858, 0x66)
def _online(e): session(e); accounts(e); presence(e); e.stub('GameSession_SendVoiceState'); return [B(e)]
def _register(e):
    s = session(e, players=1); voice(e); e.wi(0x3852F8, e.r.randrange(4)); e.stub('RecentPlayers_Add'); e.wu(0x552084, B(e, .2)); e.wu(0x552080, B(e, .2)); e.wi(0x5259E0, e.r.choice([5, 5, 4])); return [s, e.ru(s + 0x3C)]
def _flags(e): s = session(e, players=e.r.randint(1, 4)); x = e.alloc(12); e.wu(x, *e.r.choice(XU)); return [s, x]
def _update(e):
    s = session(e, players=e.r.choice([0, 1, 3, 4, 12])); voice(e); cvarf(e, 0x377720, e.r.choice([0, 1])); e.stub('LivePlayersList_Update'); e.stub('GameSession_SendDeadTeamOnly'); st(e, s, openAll=B(e), team=e.r.randrange(6), engine=0x77); e.stub('GameSession_SetVoicePriorities')
    return [s]
def _prio(e): voice(e); return [session(e)]
def _output(e): return _prio(e) + [B(e)]
def _mask(e): return _prio(e) + [e.r.choice([0, 1, 7])]
def _vol(e): return _prio(e) + [e.r.choice([0, 1, 50, 99, 100, 101, -100, -151, -200, 3000])]
def _remove(e):
    s = session(e, conns=0); voice(e); n = (e.ru(s + 0x40) - e.ru(s + 0x3C)) // 0x60; cs = vec(e, s + 0x6A8, 0x57C, n)
    for i, c in enumerate(cs): e.wu(c, 0x60 + i); e.wu(c + 8, 0x0A000001 + i)
    e.stub('closesocket_xb'); e.stub('Live_UpdateSlots'); return [s, 10 + e.r.randrange(4)]
CASES = [case('GameSession_ApplyMuteList', _apply), case('GameSession_SetMuted', _setmuted), case('GameSession_SetPlayerMuted', _plmuted), case('Live_SetOnlineStatus', _online, n=100), case('GameSession_RegisterTalker', _register, n=60),
    case('GameSession_GetVoiceFlags', _flags), case('GameSession_FindPlayer', _flags, n=60), case('GameSession_UpdateVoices', _update), case('GameSession_SetVoicePriorities', _prio, n=30), case('GameSession_SetVoiceOutput', _output, n=60),
    case('GameSession_SetVoiceMask', _mask, n=30), case('GameSession_SetVoiceVolume', _vol, n=80), case('GameSession_RemovePlayer', _remove)]
