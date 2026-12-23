"""vgui streams, TGA, Label, TreeFolder, TextEntry, SurfaceBase, App (src/ui/vgui_stream_c2.c, _label_, _textentry_, _surface_, _app_)"""
from vgui21lib import *
from test_vgui_image_c21 import TXT, ti, _s32
sizes({0x108BA0: 0x8, 0x10DC10: 0x28, 0x10DB40: 0xB, 0x109B40: 0x58, 0x109E10: 0x1F, 0x109E30: 0x1F, 0x109E50: 0x44, 0x10D600: 0x6C})
CRT = lambda e: (e.stub_addr(0x22F0F5, 'fseek', 'i', 'c', [('s', 'p'), ('s', 'i'), ('s', 'i')], e.r.randrange(2)), e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')], e.r.randrange(2)), e.stub_addr(0x22E0FF, 'fread', 'i', 'c', [('s', 'o'), ('s', 'i'), ('s', 'i'), ('s', 'p')], e.r.randrange(2), lambda e, a: e.u.mem_write(a[0], b'\x41')))
def fis(e): CRT(e); o = new(e, 'FileInputStream', 8, fill=False); e.wu(o + 4, B(e, .8) * 0x77); return o
def instream(e, data=b'', fail=0.0):
    """an InputStream with these bytes"""
    o = e.alloc(8); v = vt(e, 'InputStream'); e.wu(o, v); st = [0]
    def ok(): return 1 if st[0] <= len(data) and e.rs.random() >= fail else 0
    def r1(e, a): st[0] += 1; e.u.mem_write(a[1], bytes([ok()]))
    def rn(e, a): n = a[2]; b = (data[st[0]:st[0] + n] + b'\0' * n)[:n]; st[0] += n; e.u.mem_write(a[1], b); e.u.mem_write(a[3], bytes([ok()]))
    def b1(k):
        def f(e, a): e.u.mem_write(a[k], bytes([ok()]))
        return f
    S = lambda i, nm, ret, at, fn, val=0: e.mc.act.__setitem__(e.ru(v + 4 * i), e._mk('v:' + nm, ret, [('ecx', 'p')] + [('s', t) for t in at], 'r', fn, val))
    S(0, 'seekStart', 'v', 'o', b1(1)); S(1, 'seekRelative', 'v', 'io', b1(2)); S(2, 'seekEnd', 'v', 'o', b1(1)); S(3, 'getAvailable', 'i', 'o', b1(1), 44); S(4, 'readUChars', 'v', 'oio', rn); S(5, 'readUChar', 'b', 'o', r1, lambda a: data[st[0] - 1] if st[0] <= len(data) else 0); S(6, 'close', 'v', 'o', b1(1))
    return o
def dis(e):
    o = e.alloc(0x14); e.wu(o, 0x3446D0, 0x3446A4, B(e, .85) and instream(e, struct.pack('<d', e.r.uniform(-9, 9)) if B(e) else struct.pack('<f', 1.5) + b'\0' * 9), 0, 0x3446B0); return o
def disb(e): return dis(e) + 0x10
def _line(e): o = dis(e); e.wu(o + 8, B(e, .95) and instream(e, e.r.choice([b'hello\nx', b'a longer line of text\nfoo', b'no end', b'\n', b'12345678\n', b'1234567\n']))); return [o, e.alloc(16), e.r.choice([8, 4, 0]), e.alloc(4)]
def _tga(e):
    libc(e); w, h = e.r.choice([0, 1, 3, 20, 200]), e.r.choice([0, 1, 2, 5]); typ = e.r.choice([2, 2, 10, 10, 10, 10, 9]); bpp = e.r.choice([24, 24, 32, 32, 32, 8] if B(e, .3) else [24, 32]); idl = e.r.choice([0, 0, 4]); px = lambda: bytes(e.r.randrange(256) for _ in range(bpp // 8)); n = w * h; b = b''
    if typ == 2: b = b''.join(px() for _ in range(n))
    elif typ == 10:
        k = 0
        while k < n: c = min(e.r.randrange(1, 129), n - k); b += bytes([0x7F + c]) + px() if B(e) else bytes([c - 1]) + b''.join(px() for _ in range(c)); k += c
    if B(e, .15): b = b[:e.r.randrange(len(b) + 1)]
    d = struct.pack('<BBBHHBHHHHBB', idl, e.r.random() < .05, typ, 0, 0, 0, 0, 0, w, h, bpp, 0) + b
    if e.r.random() < .15: d = d[:e.r.randrange(18)]
    o = e.alloc(0x30); f = B(e, .95); e.wu(o, vt(e, 'BitmapTGA', {5: 0x10C1E0})); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: f and e.alloc(max(a[0], 4))); return [o, B(e, .97) and instream(e, d), B(e)]
D = 'DataInputStream_'
# labels
def lab(e): p = panel(e, 'Label'); e.b(p + 0xBE, B(e)); e.wu(p + 0xC0, e.r.randrange(10), e.r.randrange(9), new(e, 'TextImage', 0x60), B(e, .6) and new(e, 'Image')); return p
def _linit(e): libc(e); world(e); p = panel(e, 'Label'); e.on['ret:getFont'] = lambda a: e.on['font']; return [p, 8, e.cstr('text'), B(e)]
def _lset(e): return [lab(e), e.cstr('some text')]
def _comp(e): return [lab(e)] + [e.alloc(4) for _ in range(12)]
def _lpan(e): libc(e); world(e); p = panel(e, 'Label'); e.on['ret:getFont'] = lambda a: e.on['font']; return [p]
def _ltp(e): libc(e); world(e); p = e.alloc(0xC8); return [p, 0x99]
def _ltpa(e):
    p = e.alloc(0xC8); t = new(e, 'TextEntry'); e.wu(p + 0xC0, new(e, 'Label'), t); e.mc.act[e.ru(vt(e, 'TextEntry') + 4 * 128)] = e._mk('v:getText', 'v', [('ecx', 'p'), ('s', 'i'), ('s', 'o'), ('s', 'i')], 'r', lambda e, a: e.u.mem_write(a[2], b'typed\0'), 0); return [p + 0xBC, 7]
def _flow(e): l = e.alloc(8); e.wi(l, 1, 2); return [l, _kids(e)]
def _kids(e, cls='Panel'):
    p = panel(e, cls); n = e.r.randrange(0, 6); k = [new(e, 'Panel') for _ in range(n)] + [0]; fo = {x for x in k if B(e) and x}
    if B(e): fo.add(p)
    e.mc.act[e.ru(vt(e, cls) + 4 * 43)] = e._mk('v:getChildCount', 'i', [('ecx', 'p')], 'r', None, n); e.on['ret:getChild'] = lambda a: k[a[1]] if a[1] < len(k) else 0
    tf = {x: new(e, 'TreeFolder') for x in sorted(fo)}; e.stub('RTDynamicCast', lambda a: tf.get(a[0], 0)); return p
def _tinit(e): libc(e); p = panel(e, 'TreeFolder'); world(e); e.on['ret:getFont'] = lambda a: e.on['font']; return [p, e.cstr('Folder')]
def _tlay(e): l = e.alloc(12); e.wi(l, 0, 30, 3); return [l, _kids(e)]
def _tmouse(e): l = e.alloc(8); e.wu(l, 0, new(e, 'TreeFolder')); return [l, 0, 0]
def _topen(e): p = _kids(e, 'TreeFolder'); e.b(p + 0xBC, B(e)); up = [new(e, 'Panel') for _ in range(e.r.randrange(4))] + [0]; tf = {x: new(e, 'TreeFolder') for x in up[:-1] + [p] if B(e)}; e.stub('RTDynamicCast', lambda a: tf.get(a[0], 0)); e.on['ret:getParent'] = lambda a: up.pop(0); return [p, B(e)]
# text entry
def te(e, full=False):
    libc(e); p = panel(e, 'TextEntry'); s = e.r.choice([b'', b'a', b'hello', b'some text here', b'\xe9\xffx']); cap = e.r.choice([len(s), len(s) + 1, 32]); b = e.alloc(max(cap, 1)); e.w(b, s); e.wu(p + 0xBC, 1, len(s), cap, b, e.r.randrange(0, len(s) + 1)); e.b(p + 0xD0, B(e), B(e, .3)); e.wi(p + 0xD4, 25, 400)
    a = e.r.choice([-1, e.r.randrange(len(s) + 1)]); e.wi(p + 0xDC, a, e.r.randrange(len(s) + 1)); dar(e, p + 0xE4, many(e, 'ActionSignal')); e.wu(p + 0xF0, B(e) and e.on['font']); return p
def _tcons(e): libc(e); world(e); e.on['ret:getFont'] = lambda a: e.on['font']; w = B(e, .9); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: 0 if a[0] == 8 and not w else e.alloc(a[0])); return [e.alloc(0xF4), e.cstr(e.r.choice(['', 'abc'])), 1, 2, 3, 4]
def _key(e):
    p = te(e); k = {82: B(e, .3), 83: e.r.random() < .1, 78: B(e, .3), 79: B(e, .1)}; e.mc.act[e.ru(vt(e, 'TextEntry') + 4 * 25)] = e._mk('v:isKeyDown', 'b', [('ecx', 'p'), ('s', 'i')], 'r', None, lambda a: k.get(a[1], 0)); return [p + 0xBC, e.r.choice([12, 31, 5, 63, 64, 65, 66, 71, 72, 73, 74, 78, 79, 88, 89, 90, 91]), 0]
def _paste(e): p = te(e); n = e.r.choice([0, 1, 5]); e.mc.act[e.ru(vt(e, 'App') + 4 * 28)] = e._mk('v:getClipboardText', 'i', [('ecx', 'p'), ('s', 'i'), ('s', 'o'), ('s', 'i')], 'r', lambda e, a: e.u.mem_write(a[2], b'wxyz\0'), n); return [p]
def _range(e): p = te(e); return [p, e.alloc(4), e.alloc(4)]
def _long(e):
    p = te(e)
    if B(e): b = e.alloc(400); e.w(b, bytes(65 + i % 26 for i in range(400))); e.wu(p + 0xC0, 390, 400, b)
    e.mc.act[e.ru(vt(e, 'TextEntry') + 4 * 147)] = e._mk('v:getSelectedRange', 'b', [('ecx', 'p'), ('s', 'o'), ('s', 'o')], 'r', lambda e, a: (e.u.mem_write(a[1], struct.pack('<i', e.rs.choice([0, 3, 50]))), e.u.mem_write(a[2], struct.pack('<i', e.rs.choice([2, 5, 248, 249, 250, 380])))), B(e, .9)); return [p]
T = 'TextEntry_'
# surface
def surf(e):
    libc(e); world(e); s = new(e, 'SurfaceBase'); q = new(e, 'Panel'); e.on['ret:getPanel'] = lambda a: q; e.b(s + 4, 0); e.wu(s + 0xC, q); l = [e.cstr('640x480x32'), e.cstr('800x600x16')][:e.r.randrange(3)]; d = e.alloc(16); e.wu(d, *(l + [0])); e.wu(s + 0x10, len(l), e.r.choice([len(l) or 1, 4]), d); e.wu(s + 0x1C, new(e, 'ImagePanel'), B(e, .8) and new(e, 'Cursor')); return s
def _scons(e): libc(e); world(e); return [e.alloc(0x24), new(e, 'Panel')]
# app
def app(e):
    libc(e); world(e); a = e.on['app']; pn = lambda: B(e, .7) and (lambda p: (e.wu(p + 0x3C, new(e, 'SurfaceBase')), p)[1])(new(e, 'Panel')); f = pn(); g = [new(e, 'Panel') for _ in range(3)]
    e.b(a + 4, 1, B(e)); dar(e, a + 8, many(e, 'SurfaceBase')); e.wu(a + 0x14, f, pn(), pn(), pn(), e.r.choice([f, pn()])); e.w(a + 0x28, bytes(e.r.randrange(2) for _ in range(0x1D0 - 0x28))); dar(e, a + 0x1D0, many(e, 'TickSignal')); e.wu(a + 0x1DC, e.on['scheme']); e.b(a + 0x1E0, B(e, .3), B(e, .3)); e.wu(a + 0x1E4, pn()); e.wu(a + 0x220, pn()); e.wi(a + 0x224, e.r.choice([20, 0, 30]), 50)
    e.on['ret:getPanel'] = lambda x: g[0]; e.on['ret:getSurfaceBase'] = (lambda w: lambda x: w and e.on['surface'])(B(e, .8)); e.on['ret:isWithinTraverse'] = (lambda w: lambda x: w and g[1])(B(e, .8)); return a
def _ainit(e): libc(e); world(e); a = e.on['app']; e.stub('Scheme_Construct', lambda x: x[0]); w = B(e, .8); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda x: w and e.alloc(x[0])); return [a]
def _names(e): m = e.alloc(103 * 24); [e.w(m + 24 * i, e.rd(e.ru(0x527490 + 4 * i), 21)[:2 + len(e.cs(e.ru(0x527490 + 4 * i) + 2))]) for i in range(103)]
def _areset(e): _ainit(e); a = app(e); e.wi(0x5620A8, 5, e.r.choice([8, 0, -1]), 0); return [a]
def _run(e): a = app(e); n = [e.r.randrange(1, 4)]; e.mc.act[e.ru(vt(e, 'App') + 4 * 54)] = e._mk('v:internalTick', 'v', [('ecx', 'p')], 'r', lambda e, x: (n.__setitem__(0, n[0] - 1), n[0] or e.u.mem_write(a + 4, b'\0')), 0); return [a]
def _same(e, a): return e.r.choice([0, e.ru(a + 0x14), new(e, 'Panel')])
KC = lambda e: e.r.randrange(103)
def _wk(nm): return case('App_' + nm, lambda e: (lambda a: [a, KC(e), _same(e, a)])(app(e)), n=60)
def _knames(e): app(e); b = e.alloc(24); e.w(b, b'xXKEY_X\0'); [e.wu(0x527490 + 4 * i, b) for i in range(103)]; return e.on['app']
def _pad(e): e.wi(0x3852F8, e.r.randrange(4)); [e.f(0x384F8C + 0xE0 * i, e.r.uniform(-1, 1), e.r.uniform(-1, 1)) for i in range(4)]; return [0, e.alloc(4), e.alloc(4)]
def _mf(e): a = app(e); return [a, e.r.choice([0, e.ru(a + 0x1C), new(e, 'Panel')])]
def _cap(e): a = app(e); return [a, B(e) and (lambda p: (e.wu(p + 0x3C, e.on['surface']), p)[1])(new(e, 'Panel'))]
def _adar(o, name):
    def f(e): a = app(e); l = [e.alloc(4) for _ in range(e.r.randrange(5))]; d = e.alloc(32); e.wu(d, *(l + [0])); e.wu(a + o, len(l), 8 if B(e) else len(l) or 1, d); return [a, e.r.choice(l) if l and B(e) else e.alloc(4)]
    return case('App_' + name, f, n=60)
def _gray(e): return [app(e), 0, 0]
CASES = auto('seekStart seekRelative seekEnd getAvailable readUChar readUChars close_Checked closeQuietly', fis, 'FileInputStream_') + \
    auto(' '.join(x + y for x in ('seekStart seekRelative seekEnd getAvailable readUChars close readUChar'.split()) for y in ('', '_adjustor')), disb, D, count=4) + auto('closeQuietly readBool readChar readShort readInt readFloat readDouble', dis, D) + [case(D + 'readLine', _line), case('BitmapTGA_loadTGA', _tga, n=300)] + \
    [case('Label_init', _linit, n=10), case('Label_setText', _lset, n=10), case('Label_computeAlignment', _comp, n=600), case('Label_createPropertyPanel', _lpan, n=4), case('Panel_createPropertyPanel', _lpan, n=4), case('LabelTextPanel_Construct', _ltp, n=4), case('LabelTextPanel_actionPerformed', _ltpa, n=4), case('FlowLayout_performLayout', _flow, n=60)] + \
    auto('setImage setText_Len setFont_Scheme setFont_Font getTextSize getContentSize setTextAlignment setContentAlignment setFgColor_RGBA setFgColor_Scheme setContentFitted recomputeMinimumSize paint', lab, 'Label_') + \
    [case('TreeFolder_init', _tinit, n=6), case('TreeFolderLayout_performLayout', _tlay), case('TreeFolderMouseSignal_mousePressed', _tmouse, n=20), case('TreeFolder_setOpened', _topen), case('TreeFolder_isOpened', lambda e: _topen(e)[:1], n=10), case('TreeFolder_setOpenedTraverse', lambda e: [_kids(e, 'TreeFolder'), B(e)], n=60), case('TreeFolder_paintBackground', lambda e: [_kids(e, 'TreeFolder')], n=100)] + \
    [case(T + 'Construct', _tcons, n=20), case(T + 'keyTyped', _key, n=600), case(T + 'mousePressed', lambda e: [te(e) + 0xBC, 0, 0], n=10), case(T + 'keyFocusTicked', lambda e: [te(e) + 0xBC, 0], n=60), case(T + 'doPaste', _paste, n=20), case(T + 'doCopySelected', _long), case(T + 'getSelectedRange', _range), case(T + 'getSelectedPixelRange', _range, n=60), case(T + 'setText', lambda e: (lambda t: [te(e), e.cstr(t) if t or B(e) else 0, len(t)])(e.r.choice(['', 'abc', 'longer text'])), n=60), case(T + 'setCharAt', lambda e: [te(e), 65, e.r.randrange(-1, 20)], n=100), case(T + 'getText', lambda e: [te(e), e.r.randrange(0, 6), B(e, .9) and e.alloc(32) + 8, e.r.choice([1, 4, 20])]), case(T + 'cursorToPixelSpace', lambda e: [te(e), e.r.randrange(0, 12)], n=100), case('TextEntryFocusSignal_focusChanged', lambda e: [(lambda o: (e.wu(o, 0, te(e)), o)[1])(e.alloc(8)), 1, 0], n=5)] + \
    auto('resetCursorBlink setTextHidden setFont selectCheck doGotoFirstOfLine doGotoEndOfLine doSelectNone doPasteSelected addActionSignal fireActionSignal', te, T) + auto('doGotoLeft doGotoRight doInsertChar doBackspace doDelete paintBackground', te, T, n=150) + \
    [case('SurfaceBase_Construct', _scons, n=6), case('SurfaceBase_Destruct', lambda e: [surf(e)], n=3)] + auto('requestSwap getModeInfo addModeInfo setEmulatedCursorVisible setEmulatedCursorPos', surf, 'SurfaceBase_', mode=lambda e: e.r.randrange(-1, 3)) + \
    [case('App_init', _ainit, n=5, setup_after=_names), case('App_reset', _areset, n=20), case('App_run', _run, n=10), case('App_getCursorPos', _pad), case('App_setMouseFocus', _mf, n=80), case('App_setMouseCapture', _cap, n=60), _adar(8, 'surfaceBaseCreated'), _adar(8, 'surfaceBaseDeleted'), _adar(0x1D0, 'addTickSignal'), case('App_internalTick', lambda e: [app(e)], n=300)] + [_wk(x) for x in 'wasKeyPressed isKeyDown wasKeyTyped wasKeyReleased'.split()] + \
    auto('start stop externalTick updateMouseFocus internalCursorMoved internalMouseWheeled getFocus requestFocus repaintAll getScheme enableBuildMode setMouseArena setMouseArena_Rect setCursorOveride getCursorOveride setMinimumTickMillisInterval getClipboardText setRegistryString', app, 'App_', surfaceBase=lambda e: new(e, 'SurfaceBase')) + auto('setScheme', app, 'App_', scheme=lambda e: B(e) * 0x99) + auto('wasMousePressed wasMouseDoublePressed isMouseDown wasMouseReleased internalMousePressed internalMouseDoublePressed internalMouseReleased', app, 'App_', code=lambda e: e.r.randrange(3)) + auto('internalKeyPressed internalKeyTyped internalKeyReleased', app, 'App_', n=100, code=lambda e: e.r.randrange(-3, 108)) + \
    [case('App_getTimeMillis', lambda e: (e.stub('GetTickCount', 77), [app(e)])[1], n=3)] + auto('getKeyCodeChar', _knames, 'App_', code=KC) + [case('App_getKeyCodeText', lambda e: [_knames(e), 4, B(e) and e.alloc(16), e.r.choice([0, 3, 12])], n=30)]
