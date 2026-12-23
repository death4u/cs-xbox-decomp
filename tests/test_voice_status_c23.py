from hud23lib import *
from vgui21lib import new, vt, world
size(a1B7C60=31, a1B7C80=69, a1B7CD0=172, a1B7D80=80)
V = 'CVoiceStatus_'; g = lambda o: o
O = lambda f: c2lib.CLASSES['CVoiceStatus'][1][f][0]
def helper(e): h = obj(e, 'IVoiceStatusHelper', 16, 8); e.virtual(h, 'IVoiceStatusHelper', 'CanShowSpeakerLabels', B(e)); e.virtual(h, 'IVoiceStatusHelper', 'GetAckIconHeight', 300); e.virtual(h, 'IVoiceStatusHelper', 'GetPlayerTextColor', 0, lambda e, a: e.u.mem_write(a[2], struct.pack('<3i', 1, 2, 3))); return h
def vs(e, dbg=.3):
    cl(e); heap(e); s = e.alloc(0x95A0); c = e.r.choice; h = lambda k, p=.9: new(e, k) if B(e, p) else 0
    e.wu(s, 0x361E44); e.wi(s + 0xC, 0, 0); e.wu(s + 0x14, 0x361E18); e.f(s + 0x18, c([3.0, 4.0, 4.5])); e.wi(s + 0x1C, B(e)); pp = e.alloc(4); e.wu(pp, h('Panel', .95)); e.wu(s + 0x20, pp * B(e, .95)); e.wu(s + 0x24, *[e.r.getrandbits(17) for _ in range(4)])
    e.wu(s + O('m_pHelper'), helper(e)); e.w(s + O('m_BlinkTimer'), struct.pack('<d', c([.1, .3, .35, .6, 5.0]))); e.wu(s + 0x7C50, *[new(e, 'Image') * B(e, .8) for _ in range(6)]); e.wu(s + 0x7C68, *[h('Label', .7) for _ in range(17)]); e.wi(s + 0x7CB0, B(e, .8) * 7)
    e.wu(s + 0x7CB8, h('Image'), h('Image'), h('Image'), new(e, 'ImagePanel'), B(e) | B(e) << 8); e.b(s + 0x94CC, B(e))
    for i in range(7): e.wu(s + 0x94D0 + 16 * i, h('Label'), new(e, 'Label'), h('ImagePanel', .8), c([-1, -1, i, 9 - i, 2]))
    e.wu(s + 0x9540, B(e, .8) * e.cstr('cstrike')); e.f(s + 0x9544, *[c([0.0, 4.4, 4.6, 4.9]) for _ in range(17)]); e.wu(s + 0x9588, cvarp(e, .4)); e.wu(s + 0x958C, e.r.getrandbits(17)); infos(e); hud(e, m_flTime=5.5)
    d = float(B(e, dbg)); m = float(B(e)); clset(e, 'GetCvarFloat', lambda a: m if e.cs(a[0]) == b'voice_modenable' else d); clset(e, 'GetClientTime', 5.0); clset(e, 'GetLevelName', e.cstr(c(['maps/a.bsp', 'maps/a.bsp', '']))); clset(e, 'GetGameDirectory', e.cstr('cstrike'))
    for n in ('Init', 'Term', 'SaveState'): e.stub('CVoiceBanMgr_' + n)
    ban = {i: B(e, .3) for i in range(34)}; e.stub('CVoiceBanMgr_GetPlayerBan', lambda a: ban[e.u.mem_read(a[1], 1)[0]] * 0x5000)
    pid = {i: B(e, .8) for i in range(34)}; f = e.fn('GetPlayerUniqueID', 'i', 'io', val=lambda a: pid[a[0]], cb=lambda e, a: e.u.mem_write(a[1], bytes([a[0]]) * 16)); e.wu(0x543260, f); e.wu(0x54326C, e.fn('ServerCmdUnreliable', 'i', 's'))
    clset(e, 'GetPlayerInfo', fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<I', e.late('nm', 'Player %d')))); e.wu(G['g_pInternalVoiceStatus'], s * B(e, .9)); return s
def _self(e): return [vs(e)]
def _msg(e): vs(e, .5); [e.stub(V + n) for n in ('UpdateServerState', 'HandleVoiceMaskMsg')]; return msg(e, 9)
def _ban(e): vs(e); a = e.alloc(16); e.w(a, bytes(e.r.randrange(256) for _ in range(16))); return [a]
def _show(e): vs(e); e.stub('CVoiceBanMgr_ForEachBannedPlayer'); return []
def _dtor(e): return [vs(e), B(e)]
def _ctor(e): s = vs(e); e.stub('CVoiceBanMgr_Construct'); return [s]
def _init(e):
    import test_hud_c23 as H
    s = vs(e); world(e); H.hlist(e, HUD); clset(e, 'RegisterVariable', lambda a: e.alloc(20)); return [s, helper(e), 0x5000]
def _frame(e): s = vs(e); e.stub(V + 'UpdateServerState'); e.stub(V + 'UpdateBanButton'); return [s, .016]
def _ents(e):
    s = vs(e); en = {}
    for i in range(1, 18):
        a = e.alloc(0x730); e.wi(a, i, 1); en[i] = a * B(e, .9); e.wi(a + 0x21A, e.r.choice([5, 5, 5, 4])); e.h(a + 0x212, e.r.choice([0, 0, 128, 8])); e.f(a + 0x6C0, *vec(e))
    en[1] = en[1] or e.alloc(0x730); clset(e, 'GetEntityByIndex', lambda a: en.get(a[0], 0)); clset(e, 'GetLocalPlayer', en[1]); clset(e, 'GetSpritePointer', 0x5000); e.wi(0x552C5C if 0 else G['cam_thirdperson'], B(e)); return [s]
def _spk(e): s = vs(e); e.stub(V + 'RepositionLabels'); return [s, e.r.choice([-3, -2, -1, 0, 1, 2, 3, 4, 7, 10, 17, 18]), B(e)]
def _upd(e):
    s = vs(e, .5)
    if B(e, .4): e.wu(s + 0x30, 0); e.stub('CVoiceBanMgr_GetPlayerBan', 0)
    return [s, B(e, .3)]
def _btn(e): return [vs(e), e.r.randrange(17)]
def _mask(e): return [vs(e, .5)] + msgr(e, 9)
def _find(e): return [vs(e), e.r.randrange(-1, 10)]
def _uid(e): vs(e); e.b(0x552CA4, B(e)); [e.b(0x548D40 + i, B(e)) for i in range(18)]; rbytes(e, 0x548918, 16 * 18); return [e.r.randrange(1, 18), e.alloc(16)]
CASES = [case('MsgFunc_VoiceMask', _msg, n=8), case('MsgFunc_ReqState', _msg, n=12), case('ShowBannedCallback', _ban, n=5), case('ShowBanned_f', _show, n=10), case(V + 'Construct', _ctor, n=3), case(V + 'Destruct', _self, n=20), case(V + 'ScalarDeletingDtor', _dtor, n=8), case(V + 'Init', _init, n=12), case(V + 'VidInit', _self, n=20),
         case(V + 'Frame', _frame, n=20), case(V + 'CreateEntities', _ents, n=60), case(V + 'UpdateSpeakerStatus', _spk, n=250), case(V + 'UpdateServerState', _upd, n=60), case(V + 'UpdateBanButton', _btn, n=200), case(V + 'HandleVoiceMaskMsg', _mask, n=40), case(V + 'FindVoiceLabel', _find, n=30), case(V + 'GetFreeVoiceLabel', _self, n=20),
         case(V + 'RepositionLabels', _self, n=100), case(V + 'FreeBitmaps', _self, n=10), case('HACK_GetPlayerUniqueID', _uid, n=40)]
