"""sounds, a list, restarting the program"""
from eng23lib import *
import mesh23lib
def _amb(e): mesh23lib.libc(e); e.stub('S_Play2D'); return [e.cstr(e.r.choice(['de_dust', 'cs_office']))]
def _chan(e): c = e.alloc(64); e.randomize(c, 16); e.wi(c + 0x30, e.r.choice([255, 0, -3, 1 << 30])); e.stub('S_Play3D'); return [c, e.cstr('a.wav')]
def _disp(e): e.stub('GetDispatch', e.r.choice([0, 0x1234])); return [e.cstr('func_door')]
def _poly(e): n = [0]; bad = e.r.choice([0, 0, 1, 2]); p = [e.alloc(20), e.alloc(20 * 28)]; e.stub('Hunk_Alloc', lambda a: (n.__setitem__(0, n[0] + 1), 0 if n[0] == bad else p[n[0] - 1])[1]); return [e.r.randrange(1, 20)]
def _buy(e): mesh23lib.libc(e); return []
def _con(e): mesh23lib.libc(e); return [e.alloc(12)]
def _des(e): mesh23lib.libc(e); e.stub('StdList_Clear'); s = e.alloc(12); e.wi(s + 4, e.alloc(16) if flip(e) else 0); return [s]
def _relaunch(e):
    mesh23lib.libc(e); d = e.alloc(0xC00); e.randomize(d, 0x300); e.wi(d, e.r.choice([1, 1, 2, 3, 5])); e.wi(0x3852F8, e.r.randrange(4)); e.wi(0x552080, flip(e, .3), flip(e, .3)); e.wi(0x525CC9, 11, 12); e.wi(0x5548F8, 21, 22); e.b(0x554E79, flip(e)); e.b(0x5265E0, *(b'de_dust\0' if flip(e, .7) else b'\0'))
    s = e.alloc(0x1C); t = e.r.choice([b'english', b'traditional_chinese']); p = e.cstr(t.decode()); e.w(s + 4, t.ljust(16, b'\0')) if len(t) < 16 else e.wi(s + 4, p); e.wi(s + 0x14, len(t), 15 if len(t) < 16 else 31)
    e.stub('LanguageMap_Get', s, lambda e, a: e.log.append(('language', [('i', e.ri(a[1]))]))); e.stub('GetLanguage_xb', e.r.randrange(1, 9)); e.wi(0x561A98, flip(e)); e.wi(0x552060, flip(e)); e.stub('GetFileAttributes_xb', lambda a: e.rs.choice([-1, 0x80]))
    for n in 'VoiceManager_Update VoiceManager_Shutdown LoadScreen_FreeBundles LoadScreen_LoadBundle LoadScreen_Draw D3D_ResetGammaRamp D3DDevice_PersistDisplay ExportPrecacheList_Load XOnlineGetLogonState Live_Shutdown XLaunchNewImageA'.split(): e.stub(n)
    return [d]
CASES = [case('Xbox_PlayMapAmbience', _amb, n=5), case('S_StartChannel', _chan, n=100), case('GetEntityDispatch', _disp, n=5), case('GLPoly_Alloc', _poly, n=30), case('SurfaceList_BuyHead', _buy, n=2), case('SurfaceList_Construct', _con, n=5), case('SurfaceList_Destruct', _des, n=20),
    case('CreateEngineSurface', lambda e: [], n=2), case('Sys_RelaunchGame', _relaunch, n=200)]
