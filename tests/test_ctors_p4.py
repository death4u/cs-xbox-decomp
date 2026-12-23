"""p4: the static constructors (src/engine/static_ctors_c2.c)"""
from botlib_c24 import *
def _qpf(e): e.stub('QueryPerformanceFrequency', 1, lambda e, a: e.u.mem_write(a[0], struct.pack('<q', e.r.choice([733333333, 1000000, 3579545]))))
def _plain(e): _qpf(e); e.stub('atexit'); return []
def _mal(e): e.stub('atexit'); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0x5550000); return []
def _ctor(name, ret=0x1234):
    def f(e): e.stub('atexit'); e.stub(name, ret); return []
    return f
def _xmem(e): e.stub('XMemAlloc', lambda a: e.rs.choice([0, 0x700000, 0x800000])); return []
def _dar(e): e.stub('Dar_ensureCapacity'); e.stub('App_init'); return []
def _str(e): e.stub('atexit'); e.stub('StdString_Assign'); return []
def _glass(e): e.randomize(0x57F0A8, 40 * 40 * 40); return []
CASES = [
    case('FrameTimer_StaticInit', _plain, n=6),
    case('ProfileState_StaticInit', _plain, n=6),
    case('XGL_ModelviewStack_StaticInit', _mal, n=6),
    case('XGL_ProjectionStack_StaticInit', _mal, n=6),
    case('StaticFontInfoDar_StaticInit', _dar, n=6),
    case('VGuiApp_StaticInit', _dar, n=6),
    case('LangKeysSuffix_StaticInit', _str, n=6),
    case('LangTextsPrefix_StaticInit', _str, n=6),
    case('LangTextsSuffix_StaticInit', _str, n=6),
    case('LangFileSuffix_StaticInit', _str, n=6),
    case('HudFont_StaticInit', _ctor('CXBFont_Construct'), n=6),
    case('Font553930_StaticInit', _ctor('CXBFont_Construct'), n=6),
    case('PieFreeBuffers_StaticInit', _xmem, n=6),
    case('String385394_StaticInit', _plain, n=6),
    case('ExportPrecacheList_StaticInit', _ctor('ExportPrecacheList_Construct'), n=6),
    case('CacheCopy_StaticInit', _plain, n=6),
    case('Stopwatch552D90_StaticInit', _plain, n=6),
    case('DelayedMenuTime_StaticInit', _plain, n=6),
    case('BuyMenuButtonTime_StaticInit', _plain, n=6),
    case('GameSession_StaticInit', _ctor('GameSession_Construct'), n=6),
    case('XOnline_StaticInit', _ctor('XOnline_Construct'), n=6),
    case('LiveMatch_StaticInit', _ctor('LiveBrowser_Construct'), n=6),
    case('Leaderboard_StaticInit', _ctor('Leaderboard_Construct'), n=6),
    case('LivePlayersList_StaticInit', _ctor('LivePlayersList_Construct'), n=6),
    case('FontPlatDar_StaticInit', _dar, n=6),
    case('CacheSymbols_StaticInit', _ctor('CUtlSymbolTable_Construct'), n=6),
    case('FileCache_StaticInit', _ctor('CFileCache_Construct'), n=6),
    case('GlassPanes_StaticInit', _glass, n=3),
]
