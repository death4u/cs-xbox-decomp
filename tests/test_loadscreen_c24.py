"""loading a map: the picture with the bar, the textures of the map, the pie menus, exported textures (src/engine/loadscreen*_c2.c,
map_resources_c2.c, texture_export_c2.c)"""
import re
import d3dc22
from d3dc22 import d3d, DEV
from eng24lib import *

def fsys(e, content=b'', fail=.2):
    f = e.alloc(4); e.wu(0x438C28, f); vt = e.alloc(4 * 60); e.wu(f, vt); ok = e.r.random() >= fail
    e.wu(vt + 0x2C, e.fn('Open', 'p', 'sss', 't', val=7 if ok else 0)); e.wu(vt + 0x3C, e.fn('Size', 'i', 'p', 't', val=len(content))); e.wu(vt + 0x30, e.fn('Close', 'v', 'p', 't'))
    e.wu(vt + 0x54, e.fn('Read', 'i', 'oip', 't', cb=lambda e, a: e.w(a[1], content)))
    def write(e, a): e.log.append(('data', [('s', e.rd(a[1], a[2]).hex())]))
    e.wu(vt + 0x58, e.fn('Write', 'i', 'oip', 't', cb=write))
def snp(e):
    def fmt(e, a, first):
        sp = e.u.reg_read(UC_X86_REG_ESP) + 4; f = e.cs(e.ru(sp + 4 * first)); f = f if isinstance(f, str) else f.decode('latin1'); i = sp + 4 * first + 4; o = ''
        for part in re.split(r'(%[sd])', f):
            if part == '%s': s = e.cs(e.ru(i)); o += s if isinstance(s, str) else s.decode('latin1'); i += 4
            elif part == '%d': o += str(e.ri(i)); i += 4
            else: o += part
        return o
    e.stub_addr(0x22CB64, 'Q_snprintf', 'i', 'c', [('s', 'o'), ('s', 'i'), ('s', 's')], 0, fn=lambda e, a: e.w(a[0], fmt(e, a, 2).encode('latin1') + b'\0'))
def level(e, names=('de_dust', 'cs_office', 'Career')): n = e.r.choice(names); e.wu(0x55209C, e.cstr(n) if n else 0); return n
# --- exported textures
def path(e, s): a = e.alloc(300); e.w(a, s.encode() + b'\0'); return a
def _skin(e): ui(e); return [path(e, e.r.choice(['models/x.mdl_skin.bmp', '.mdl', 'a.mdl_b.mdl_c.bmp', 'models/player/arctic.mdl_face_1.bmp']))]
def _suffix(e): ui(e); return [path(e, e.r.choice(['sprites/a.spr_12', 'sprites/a_b.spr_3', 'no_dot', 'nounder.spr', 'x_1.spr', '', 'a.b_c.d']))]
def _export(names):
    def f(e):
        ui(e); fsys(e, fail=0); snp(e); e.stub('COM_CreatePath'); level(e); e.w(0x526BE8, e.r.choice(names).encode() + b'\0'); e.f(0x37A5D4, B(e, .8)); w, h = e.r.randrange(1, 6), e.r.randrange(0, 5)
        p = e.alloc(4 * w * h + 4); e.w(p, bytes(e.r.randrange(256) for _ in range(4 * w * h))); return [p, w, h]
    return f
def _bmp(e): return [e.cstr('a\\b.bmp')] + _export(['x'])(e)
# --- the loading screen
D3DS = [('s', 'f')] * 4
def draw(e):
    e.stub('GL_LoadPicture', e.r.choice([-1, 5])); e.wi(0x37A5BC, e.r.choice([-1, -1, 3])); e.wi(0x37A5C0, e.r.choice([-1, 4])); e.f(0x377768, B(e)); e.b(0x55230D, B(e, .3)); e.wi(0x5520B4, B(e, .3)); e.wi(0x5520AC, 100, 3); e.wi(0x4527FC, 0)
    for n in 'D3DState_Push D3DState_Pop GL_Bind Draw_TexturedQuad D3DDevice_Swap xglColor4f'.split(): e.stub(n)
def _draw(e): draw(e); e.stub('LoadScreen_DrawBar'); return []
def _bar(e):
    d3d(e); draw(e); e.stub('glDisable'); e.stub('D3DDevice_SetTransform'); e.stub('D3D_LazySetState'); e.stub('D3DDevice_End')
    e.wu(0x6A86C0, e.fn('qglOrtho', 'v', 'i' * 12, 'r')); e.wu(0x6A8DE0, e.fn('qglColor4f', 'v', 'ffff', 'r')); e.wi(0x377630, B(e, .4)); e.wi(0x377790, 0x835E, 0x835F); e.wi(0x551E78, *range(1, 14))
    e.stub('ExportPrecacheList_Find', e.r.choice([0, 0x77])); e.b(0x378877, B(e)); e.wi(0x49EDFC, e.r.choice([0, 0x144])); e.wi(0x45280C, 2, 3, 4, 5); e.wi(0x37A5B0, 6, 8); e.wi(0x316FF0, 1); e.wi(0x317190, 1); return [e.r.randrange(0, 312), 5]
def _progress(e):
    ui(e); draw(e); e.stub('LoadScreen_Draw'); e.stub('LoadScreen_DrawBar'); e.stub('GameSession_Frame'); e.stub('ExportPrecacheList_Find', B(e)); snp(e); e.stub('GetTickCount', e.r.choice([1000, 1034, 1035, 5000, 0x80000010]))
    e.wi(0x5520B4, B(e, .1)); m = e.r.choice([0, 20, 100, 900]); e.wi(0x526AE0, m); e.wi(0x37A5B8, e.r.choice([-1, 0, 1, m // 3, m // 2, m, m + 5])); e.f(0x37A5C4, e.r.choice([-1., 0., .1, .29, .5])); e.wi(0x5520A4, B(e, .9)); e.f(0x5520C0, 1000.)
    e.f(0x5520B8, e.r.choice([0., 74., 150., 300.])); e.wi(0x5520BC, B(e)); level(e, ('de_dust', 'cs_office', 'Career', None)); e.wi(0x551854, B(e)); e.wi(0x5522E8, B(e, .05)); escape(e, 0x108470, 'DirtyDisc_ShowScreen', sym='DirtyDisc_ShowScreen')
    t = e.cstr(e.r.choice(['HighPoint 250\n', '// x\nother 3 HighPoint 77', 'HighPoint 5'])); v = e.r.choice([0, t, t]); e.stub_addr(0x3F540, 'COM_LoadFile', 'p', 'c', [('s', 's'), ('s', 'i'), ('s', 'o')], v); e.stub_addr(0x3F6D0, 'COM_FreeFile', 'v', 'c', [('s', 'p')]); return [0, 3, 9]
def _high(e): fsys(e); snp(e); e.stub('COM_CreatePath'); level(e, ('de_dust', 'a/b')); e.f(0x37A5D4, B(e, .8)); e.wi(0x5520A8, e.r.randrange(2000)); e.wi(0x5520A4, 1); ui(e); return []
# --- the files of a map
TXT = 'de_x a.mdl b.mdl\ncs_office t1.mdl c1.mdl h1.mdl\nde_dust t2.mdl c2.mdl\n'
def _find(e): return [e.cstr(TXT), e.cstr(e.r.choice(['de_dust', 'cs_office', 'a.mdl', 'none', 'c2.mdl', 'de_dus']))]
def models(e): e.wu(0x5430D8, *[e.alloc(16) if B(e) else 0 for _ in range(3)])
def _models(e): ui(e); syserr(e); fsys(e, TXT.encode()); level(e, ('de_dust', 'cs_office', 'de_none', 'cs_none')); models(e); e.wu(0x5520C4, 0); e.stub('COM_FileBase'); return []
def _decals(e):
    n = [0]; e.stub('Draw_DecalIndexFromName', lambda a: 7); e.stub('Draw_DecalIndex', lambda a: e.rs.randrange(500)); e.stub('UTIL_FindEntityInMap', lambda a: e.rs.choice([0, 0, 1])); e.wu(0x551930, 0x99)
    def pre(e, a): e.log.append(('list', [('i', x) for x in struct.unpack('<18i', e.rd(a[2], 72))]))
    e.stub('Draw_CacheWadPreload', fn=pre); return []
def lang(e, name=None):
    s = e.alloc(0x1C); cstring(e, s, name or e.r.choice(['English', 'A rather long language name'])); e.stub('GetLanguage_xb', 3); e.stub('LanguageMap_Get', s)
def cpath(e): e.stub('ExportPrecacheList_Load', lambda a: e.rs.choice([0, 0x4321])); e.stub('ExportPrecacheList_Unload')
def _pic(e): ui(e); lang(e); cpath(e); return [e.cstr('dust'), e.r.choice([1, 2])]
def _hide(e): draw(e); cpath(e); e.stub('D3DDevice_Clear'); e.w(0x5520D0, e.r.choice([b'\0', b'a.xpr\0'])); e.w(0x5521D0, e.r.choice([b'\0', b'b.xpr\0'])); return []
def _map(e):
    ui(e); draw(e); cpath(e)
    for n in 'DetailTexture_CreateDefault DetailTexture_LoadMap Water_Init CL_ExecLightConfig PlayerModels_Load LoadScreen_LoadPicture LoadScreen_Draw XPR_UnloadByName XPR_UnloadCharacters'.split(): e.stub(n)
    e.w(0x552F78, e.r.choice(['PlumRugOfDoom', 'Player', '']).encode('utf-16le') + b'\0\0'); level(e, ('de_dust', 'cs_office', None)); e.wu(0x5520A0, e.cstr('de_dust_detail.xpr') if B(e) else 0); models(e); e.wi(0x37A5B8, e.r.choice([-1, 5]))
    m = e.r.choice(['de_dust', 'cs_italy', 'de_aztec', 'de_piranesi', 'de_dust2', None]); return [e.cstr(m) if m else 0]
def _byname(e): ui(e); cpath(e); return [e.cstr(e.r.choice(['de_dust', 'loading', 'x']))]
def _screen(e):
    ui(e); syserr(e); lang(e); cpath(e); e.b(0x552060, B(e, .3)); e.stub('GetFileAttributes_xb', e.r.choice([-1, 0x20])); e.wi(0x551854, B(e, .25)); names = ['BuyPistol', 'BuyEquipmentForCounterTerrorists', 'BuyRifle']; e.r.shuffle(names)
    k = e.r.randrange(3)
    for i in range(2): cstring(e, 0x385378 + 0x1C * i, names[i] if i < k else '')
    e.wu(0x5522D0, *[0x1000 * (i + 1) if i < k else 0 for i in range(2)]); e.wi(0x5522D8, k); fr = 2 - k; e.wi(0x37A5F0, fr); e.wu(0x553ED0, *[0x7000 + i if i < fr else 0 for i in range(2)]); return [e.cstr(e.r.choice(names))]
CASES = [case('Texture_NameInModelFolder', _skin, n=30), case('Texture_NameWithoutSuffix', _suffix, n=40), case('Texture_ExportSprite', _export(['sprites/a.spr_1', 'x', 'a/b_2.c'])),
    case('Texture_ExportSkin', _export(['models/x.mdl_skin.bmp', 'a.mdl'])), case('Texture_ExportLightmap', _export(['light1', 'a/b'])), case('Texture_WriteBitmap', _bmp),
    case('LoadScreen_Draw', _draw), case('LoadScreen_DrawBar', _bar), case('LoadScreen_Progress', _progress, n=1500), case('LoadScreen_WriteHighPoint', _high),
    case('PlayerModels_FindMap', _find, n=40), case('PlayerModels_Load', _models), case('R_CacheDecals', _decals), case('LoadScreen_LoadPicture', _pic), case('LoadScreen_Hide', _hide), case('XPR_LoadMapTextures', _map, n=400),
    case('XPR_LoadByName', _byname, n=10), case('XPR_UnloadByName', _byname, n=10), case('XPR_UnloadCharacters', _byname, n=10), case('UI_LoadScreenResources', _screen, n=500), case('UI_FreeScreenResources', _screen, n=500)]
