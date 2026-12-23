"""reading the menu files and the list of the player profiles (src/ui/xboxui_reader_c2.c, xboxui_profiles_c2.c)"""
from eng24lib import *
from test_xboxui_client_c21 import screen
from test_xboxui_drawscreen_c24 import gl, txt, img, box, v2
def quiet_exit(e):
    """atexit: the destructors of static texts are left out in the C"""
    def cb(u): sp = u.reg_read(UC_X86_REG_ESP); u.reg_write(UC_X86_REG_EIP, e.ru(sp)); u.reg_write(UC_X86_REG_ESP, sp + 4)
    e.mc.hook(0x22C31D, cb)
def sw(e):
    def f(e, a):
        p = e.ru(e.u.reg_read(UC_X86_REG_ESP) + 12); i = 0
        while (c := e.rd(p + 2 * i, 2)) != b'\0\0': e.u.mem_write(a[0] + 2 * i, c); i += 1
        e.u.mem_write(a[0] + 2 * i, b'\0\0')
    e.stub('swprintf_xb', 5, fn=f)
def base(e): ui(e); quiet_exit(e); sw(e)
# --- files
def _loadfile(e):
    base(e); syserr(e); w = e.r.choice([5, 5, 5, 0, 1, 2, 3, 4, 6]); n = e.r.choice([0, 5, 300]); data = bytes(65 + i % 26 for i in range(n)); ln = e.alloc(4) if B(e) else 0; nw = e.cstr('other.txt') if B(e, .3) else 0
    def hook(e, a):
        e.u.mem_write(a[1], struct.pack('<I', w)); e.u.mem_write(a[2], struct.pack('<I', ln))
        if nw: e.u.mem_write(a[0], struct.pack('<I', nw))
    e.wu(0x3785FC, e.fn('hook', args='ooo', cb=hook)); f = e.alloc(4); e.wu(0x438C28, f); vt = e.alloc(4 * 60); e.wu(f, vt)
    e.wu(vt + 0x2C, e.fn('Open', 'p', 'sss', 't', val=e.r.choice([0, 7, 7, 7]))); e.wu(vt + 0x3C, e.fn('Size', 'i', 'p', 't', val=n)); e.wu(vt + 0x30, e.fn('Close', 'v', 'p', 't')); e.wu(vt + 0x54, e.fn('Read', 'i', 'pip', 't', cb=lambda e, a: e.w(a[1], data)))
    e.stub('COM_FileBase'); fail = B(e, .1); al = lambda a: 0 if fail else e.alloc(a[-1] + 4); e.stub('Hunk_Alloc', al); e.stub('Hunk_TempAlloc', al); e.stub('Z_Malloc', al); e.stub('Cache_Alloc', al); e.wu(0x747DA0, 0x55); e.wu(0x748520, e.alloc(400)); e.wi(0x74852C, e.r.choice([5, 6, 300, 301, 400]))
    if fail: e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
    return [e.cstr('FrontEndUI.txt')]
def _strip(e): return [e.cstr(e.r.choice(['', 'a // b\nc', 'x /* y */ z', '/* a\r\nb */c', '/*', 'a/b', '/', '//', '// x', 'a /* open\n text', '/**/', '/*x*/ // y\r\nz', 'a /*b*', '/* * / */q', '"http://x"\nq', '/*/ */k']))]
SRC = ['  word next', '\n\n  Name_1{', 'x', '_a b', '\t\r\n 5 ']
def _space(e): base(e); e.wu(0x5523C8, e.cstr(e.r.choice(SRC + ['', '  ', '\n \n']))); e.wi(0x5523CC, 3); return []
def _name(e): _space(e); e.wu(0x5523C8, e.cstr(e.r.choice(SRC + ['{ x', '  "a"']))); return [e.alloc(64)]
def _quoted(e): _space(e); e.wu(0x5523C8, e.cstr(e.r.choice(['"abc" x', '  "a b c"', '\n""', 'x "abc"', '"ab\nc"', '"ab\rc" ']))); return [e.alloc(64)]
def _image(e): base(e); d = e.alloc(0x398); e.wu(d, e.cstr('Pie')); e.wi(d + 0xE4, e.r.choice([0, 3, 7, 8, 9])); e.stub('UIImageBox_Construct', lambda a: a[0]); return [d, e.cstr('img')]
def _bgtext(e): base(e); d = e.alloc(0x398); e.wu(d, e.cstr('Pie')); e.wi(d + 0x108, e.r.choice([0, 3, 59, 60])); e.stub('UIText_Construct', lambda a: a[0]); return [d, e.cstr('1 2'), e.cstr('text')]
def _con(e, n): a = e.alloc(n); e.w(a, b'\x5a' * n); return [a]
def _status(e): base(e); d = e.alloc(0x398); e.wu(d + 0x394, 5 if B(e, .1) else 0); return [d, e.cstr(e.r.choice(['255 128 0 64 1 2 3 4 10.5 20 300 100 1.5', '255 128 0 64 1 2 3 4 10 20', '', '9 9 9 x']))]
def sbox(e): b = e.alloc(0x50); e.f(b, *[e.r.uniform(0, 400) for _ in range(12)]); e.f(b + 0x30, 1.5); wstring(e, b + 0x34, rtext(e)); return b
def _dstatus(e): base(e); gl(e); e.stub('UI_DrawText', fn=txt); e.stub('UI_DrawFrame'); d = e.alloc(0x398); e.wu(d + 0x394, sbox(e) if B(e, .9) else 0); return [d]
# --- profiles
def plist(e, n=None):
    l = e.alloc(0x7FC); n = e.r.choice([0, 1, 2, 5, 12, 50]) if n is None else n; e.wi(l, e.r.choice([0, 2])); e.f(l + 4, 40., 100., 540., e.r.choice([280., 150.])); e.f(l + 0x14, *[e.r.random() for _ in range(8)]); e.wi(l + 0x34, e.r.choice([0, 3])); e.f(l + 0x38, e.r.choice([1., .8])); box(e, l + 0x3C)
    e.wi(l + 0x50, n); e.names = [e.r.choice(['Player%d', 'A rather long %d', 'x%d', 'Fifteen_chars%02d']) % i for i in range(n)]
    for i, x in enumerate(e.names): e.w(l + 0x54 + 32 * i, x[:15].encode('utf-16le') + b'\0\0')
    e.wi(l + 0x694, e.r.randrange(max(n, 1)), e.r.randrange(n + 1), e.r.randrange(max(n, 1))); e.w(l + 0x6A0, bytes(e.r.randrange(256) for _ in range(0x152))); e.wi(l + 0x7F4, 7); return l
def dialog(e, l): d = screen(e, 'Profiles', tab=0); e.wu(d + 0x390, l, sbox(e) if B(e, .9) else 0); e.wi(d + 0xE4, 3); [e.wu(d + 0xE8 + 4 * k, box(e)) for k in range(3)]; e.wu(0x5523D4, d); return d
def _move(e): l = plist(e); e.stub('UIProfileList_ShowSelected'); e.wu(0x5523D4, 0x55); return [l]
def _loadsel(e): l = plist(e); e.b(0x552375, B(e, .3)); e.wi(0x552398, B(e, .8) * 0x410041); return [l, e.alloc(0x154)]
def corrupt(e, p=.5): e.stub('UIProfileList_ShowSelected', fn=lambda e, a: e.b(0x552375, e.rs.random() < p))
def _usable(e): l = plist(e); e.wu(0x5523D4, 0x55); corrupt(e, e.r.choice([.5, 1.])); e.b(0x552375, B(e)); e.wi(l + 0x694, e.ru(l + 0x50) if B(e, .2) else e.ru(l + 0x694)); return [l]
def _del(e):
    l = plist(e); e.wu(0x5523D4, 0x55); e.stub('Profile_Delete', B(e, .2)); e.stub('UIProfileList_FindUsable', fn=lambda e, a: e.b(0x552375, e.rs.random() < .3)); e.stub('UIProfileList_LoadSelected', 1); e.wi(l + 0x698, e.r.choice([e.ru(l + 0x694), e.ru(l + 0x694) + 1, 0]))
    e.stub('UIProfileList_ReadNames'); return [l]
def names(e): e.stub('Profile_ListNames', e.r.choice([0, 1, 3, 12]))
def _read(e): base(e); l = plist(e); d = dialog(e, l); e.wu(d + 0x394, sbox(e)); names(e); e.stub('UIProfileList_ShowSelected'); return [l, d]
def _wide(e): base(e); return [e.alloc(28), wide(e, rtext(e))]
def _wtext(e): base(e); return [e.alloc(28), wstring(e, e.alloc(28), rtext(e))]
def _slcon(e): base(e); return [_con(e, 0x2C)[0], wstring(e, e.alloc(28), rtext(e))]
def strlist(e, title=None): a = e.alloc(0x2C); wstring(e, a, title if title is not None else rtext(e)); n = e.r.randrange(4); vector(e, a + 0x1C, 28, n, lambda e, p, k: wstring(e, p, rtext(e))); return a
def _format(e): base(e); return [strlist(e, e.r.choice(['', '%0 and %1', '100%%', 'end %', '%2%1%0', '%7x', '%x %0', 'a%', '%12 %01', 'Text: %0\r\nmore %1\r\n', '%', '%%0'])), e.alloc(28)]
def _choice(n):
    def f(e):
        base(e); g = {'UI_GetOnOffText': 0x5D1170, 'UI_GetAutoText': 0x5D1134, 'UI_GetLevelText': 0x5D10DC, 'UI_GetDigitText': 0x5D1048, 'UI_GetVolumeText': 0x5D1494, 'UI_GetOrderText': 0x5D0F28, 'UI_GetAppearText': 0x5D0ECC, 'UI_GetHandsText': 0x5D0E90}[n]; e.b(g, e.r.choice([0, 0, 1, 2, 3, 7]))
        return [e.r.choice([0, 1, 2, 3, 4, 5, 9, 10, 55, 99, 100, 127, 128, 255])]
    return f
def tracks(e): vector(e, 0x553F5C, 0x4C, 5, lambda e, p, k: e.w(p, ('Track %d of the long ones' % k if k else 'T0').encode('utf-16le') + b'\0\0'), 0)
def _track(e): base(e); tracks(e); e.b(0x5D0EEC, B(e)); return [e.alloc(28), e.r.choice([255, 0, 1, 4])]
def _sldes(e): base(e); return [strlist(e)]
def lcpy(e):
    def f(e, a):
        i = 0
        while i < a[2] - 1 and (c := e.rd(a[1] + 2 * i, 2)) != b'\0\0': e.w(a[0] + 2 * i, c); i += 1
        e.w(a[0] + 2 * i, b'\0\0')
    e.stub('lstrcpynW', fn=f)
def _show(e):
    base(e); tracks(e); lcpy(e); l = plist(e, e.r.choice([1, 3, 5])); d = dialog(e, l); p = l + 0x6A0; e.stub('Profile_LoadData', B(e, .15), fn=lambda e, a: e.b(p + 0x20, *[e.rs.choice([0, 1, 2, 3, 255]) for _ in range(2)], *[e.rs.choice([0, 1, 2, 3, 50, 99, 255]) for _ in range(15)])); return [l, d]
def _pick(e): l = plist(e); e.stub('UIProfileList_ShowSelected'); return [l, 0x55, wide(e, e.r.choice([x[:15] for x in e.names] + ['none']))]
WORDS = ['Justify center\n', 'Location "10 20"\n', 'Size "300 200"\n', 'SelectFG "1 0 0 1"\n', 'NonSelectFG "0 1 0 1"\n', 'RowSpacing "4"\n', 'TextScale "1.5"\n', 'HighlightImage "x.tga"\n', 'Wrong "1"\n']
def _parse(e):
    base(e); d = e.alloc(0x398); e.wu(d, e.cstr('Pie')); e.wu(d + 0x390, 5 if B(e, .05) else 0); text = e.r.choice(['{\n', ' {', '[\n']) + ' '.join(e.r.choice(WORDS) for _ in range(e.r.randrange(6))) + e.r.choice(['}', '  }\n']); e.wu(0x5523C8, e.cstr(text)); e.wi(0x5523CC, 1)
    def skip(ks):
        def f(a): return 1
        return f
    for n in ('UI_ParseJustifyElement', 'UI_ParsePointElement', 'UI_ParseColorElement', 'UI_ParseIntElement', 'UI_ParseFloatElement', 'UI_ParseImageElement'):
        def ok(a, n=n):
            w = e.cs(a[0]); k = [w == e.cs(x) for x in a[1:] if 0x320000 < x < 0x360000 or 0x10000000 <= x < 0x11000000]
            hit = w == b'Justify' if n == 'UI_ParseJustifyElement' else any(k)
            if hit: p = e.ru(0x5523C8); s = e.cs(p); e.wu(0x5523C8, p + s.index(b'\n'))
            return hit
        e.stub(n, ok)
    def perr(e, a): p = e.ru(0x5523C8); s = e.cs(p); e.wu(0x5523C8, p + s.index(b'\n')) if b'directive' in e.cs(a[0]) else 0; logva(e, a)
    e.stub('UI_ParseError', fn=perr); return [d]
def _reset(e): base(e); l = plist(e); d = dialog(e, l if B(e, .95) else 0); e.stub('UIProfileList_ReadNames', fn=lambda e, a: e.wi(l + 0x50, e.rs.randrange(3))); e.stub('UIProfileList_Select', fn=lambda e, a: e.wi(l + 0x694, 4)); e.wi(0x552374, -1); e.wi(0x552378, 0x41); return [d]
def _draw(e):
    base(e); gl(e); e.stub('UI_DrawText', fn=txt); l = plist(e); d = dialog(e, l if B(e, .97) else 0); font = e.alloc(0x20); e.wu(0x5523E8, font); e.f(font + 0x10, 1., 1.); e.stub('UI_DrawImage', fn=lambda e, a: e.log[-1][1].append(('v', e.rv(a[1], 4) + e.rv(a[2], 2) + e.rv(a[3], 2))))
    lim = e.r.choice([1, 40, 100])
    def ext(e, a):
        i = 0
        while e.rd(a[1] + 2 * i, 2) != b'\0\0': i += 1
        e.log[-1][1].append(('v', e.rv(font + 0x10, 2))); e.u.mem_write(a[2], struct.pack('<f', i * lim)); e.u.mem_write(a[3], struct.pack('<f', 9.))
    e.stub_addr(0xB96A0, 'Font_GetTextExtent', 'i', 'r', [('s', 'p'), ('eax', 'p'), ('s', 'o'), ('s', 'o'), ('s', 'i')], 0) if 0 else e.stub('Font_GetTextExtent', 0, fn=ext)
    e.stub('UIProfileList_ReadNames'); e.stub('UIProfileList_Select', fn=lambda e, a: e.wi(l + 0x694, 0)); e.b(0x552374, B(e, .3)); e.w(0x552378, b'A\0\0\0' if B(e, .3) else bytes(4)); return [d]
CASES = [case('UI_LoadFile', _loadfile, n=400), case('UI_StripComments', _strip), case('UI_SkipSpace', _space), case('UI_ParseName', _name), case('UI_ParseQuotedString', _quoted), case('UIDialog_AddBackgroundImage', _image), case('UIDialog_AddBackgroundText', _bgtext), case('UIStatusBox_Construct', lambda e: _con(e, 0x50)),
    case('UIDialog_AddStatusBox', _status), case('UIDialog_DrawStatusBox', _dstatus), case('UIProfileList_Construct', lambda e: base(e) or _con(e, 0x7FC)), case('UIProfileList_MoveUp', _move), case('UIProfileList_MoveDown', _move), case('UIProfileList_LoadSelected', _loadsel), case('UIProfileList_FindUsable', _usable),
    case('UIProfileList_DeleteSelected', _del), case('UIProfileList_ReadNames', _read), case('WString_FromWide', _wide), case('WString_FromText', _wtext), case('WStringList_Construct', _slcon), case('WStringList_Format', _format, n=300)]
CASES += [case(n, _choice(n)) for n in ('UI_GetOnOffText', 'UI_GetAutoText', 'UI_GetLevelText', 'UI_GetDigitText', 'UI_GetVolumeText', 'UI_GetOrderText', 'UI_GetAppearText', 'UI_GetHandsText')]
CASES += [case('UI_GetSoundtrackText', _track), case('WStringList_Destruct', _sldes), case('UIProfileList_ShowSelected', _show, n=100), case('UIProfileList_Select', _pick), case('UIDialog_ParseProfileList', _parse, n=300), case('UIDialog_ResetProfileList', _reset), case('UIDialog_DrawProfileList', _draw, n=200)]
