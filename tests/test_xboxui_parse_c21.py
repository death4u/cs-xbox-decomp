"""the reader of the menu files (src/ui/xboxui_parse_c2.c)"""
from xui21lib import *
from test_xboxui_data_c21 import num, flt, imagetext, piece
def ws(e): return e.r.choice([' ', ' ', '\n', '\n\t', '  \r\n', ''])
def q(e, s): return ws(e) + ' "' + s + '"' + ws(e)
def word(e): return e.r.choice(['back', 'open Main', '#Title_Text', 'true', 'x', 'command with a long text', '!slot1; wait'])
def layout(e): return ' '.join([num(e) for _ in range(4)] + [flt(e) for _ in range(5)])
def boxes(e): return ' '.join([num(e) for _ in range(8)] + [flt(e) for _ in range(5)])
def up(e, s): return e.r.choice([s, s, s, s.lower(), s.upper()])
BUTTONS = [x + y for x in ('OnButtonDown', 'OnButtonUp') for y in ('A', 'B', 'X', 'Y', 'Black', 'White', 'LT', 'RT', 'DPad_N', 'DPad_S', 'DPad_W', 'DPad_E', 'Start', 'Back', 'LStick', 'RStick')]
SOUNDS = ['EnterSound', 'SelectSound', 'HighlightSound', 'ErrorSound', 'BuySuccessSound', 'BuyFailureSound', 'CommandSimulate1', 'CommandSimulate2', 'CommandSelect', 'CommandHighlight', 'OnEntry']
SELECT = ['SelectBox%d' % i for i in range(5)]
OTHER = SELECT + ['MenuType', 'PieceOffsetDegrees', 'BackgroundImage', 'CachedImage', 'VirtualKeyboard', 'StatusBox', 'modal', 'ControlPassThrough']
def value(e, k):
    if k in SELECT: return imagetext(e) + e.r.choice([' | ', '|\t', '|', ' ']) + ' '.join(flt(e) for _ in range(4))
    if k == 'MenuType': return e.r.choice(['buymenu', 'generic', 'BuyMenu', 'buymenus'])
    if k == 'PieceOffsetDegrees': return flt(e)
    if k in ('BackgroundImage', 'CachedImage'): return imagetext(e)
    if k in ('VirtualKeyboard', 'StatusBox'): return boxes(e)
    if k in ('modal', 'ControlPassThrough'): return e.r.choice(['0', '1', '2'])
    return word(e)
def attribute(e):
    k = e.r.choice(OTHER if B(e, .4) else SOUNDS + [b for b in BUTTONS if 'DPad' not in b and 'Stick' not in b]); return ws(e) + up(e, k) + q(e, value(e, k))
def double(e):
    k = e.r.choice(['BackgroundText', 'HighlightText']); return ' ' + up(e, k) + q(e, layout(e)) + q(e, word(e))
def cell_list(e, bad=True):
    s = '{' + ws(e)
    for i in range(e.r.randrange(4)): s += ' ' + e.r.choice(['ListOption', 'ListOption', 'ListDefault', 'listoption'] + (['ListBad'] if bad and B(e, .1) else [])) + q(e, word(e)) + q(e, word(e))
    return s + ws(e) + '}' if 'ListBad' not in s else '{ }'
def rowelement(e, deep=0):
    k = e.r.choice(['CellGlow', 'CellFixed', 'CellList', 'CommandSelect', 'highlightImage', 'Table'])
    if k == 'Table' and deep: k = 'CellFixed'
    if k == 'CellList': return ' CellList ' + cell_list(e)
    if k == 'Table': return ' Table ' + tableblock(e, 1)
    return ' ' + up(e, k) + q(e, {'CellGlow': e.r.choice(['0', '1']), 'highlightImage': imagetext(e)}.get(k, word(e)))
def rowblock(e, deep=0): return '{' + ''.join(rowelement(e, deep) for _ in range(e.r.randrange(4))) + ws(e) + '}'
COLORS = ['HighlightFG', 'DisableFG', 'SelectFG', 'NonSelectFG', 'SelectBG', 'NonSelectBG', 'HeaderFG', 'HeaderBG']
LAYOUT = COLORS + ['ColumnWidthPercentage', 'ColumnWidthTextMargin', 'ColumnJustify', 'TableLocation', 'TableSize', 'TableVerticalWrap', 'TableResetRow', 'TableRowSpacing', 'TableTextScale', 'HighlightImage', 'NonHighlightImage']
def image8(e): return 'image%d.bmp ' % e.r.randrange(9) + ' '.join(flt(e) for _ in range(8))
def layvalue(e, k):
    if k in ('TableVerticalWrap', 'TableResetRow'): return ' '
    return q(e, ' '.join(flt(e) for _ in range(4)) if k in COLORS else '%s %s' % (flt(e), flt(e)) if k in ('TableLocation', 'TableSize') else e.r.choice(['center', 'left', 'CENTER']) if k == 'ColumnJustify' else str(e.r.randrange(9)) if k == 'TableRowSpacing' else image8(e) if 'Image' in k else flt(e))
def layoutblock(e): return '{' + ''.join(' ' + up(e, k) + layvalue(e, k) for k in [e.r.choice(LAYOUT) for _ in range(e.r.randrange(4))]) + ws(e) + '}'
def tableblock(e, deep=0):
    s = '{'
    for _ in range(e.r.randrange(4)): k = e.r.choice(['Row', 'Row', 'Header', 'Layout']); s += ' ' + up(e, k) + ws(e) + (layoutblock(e) if k == 'Layout' else rowblock(e, deep))
    return s + ws(e) + '}'
PIECE = ['CommandSelect', 'Disable', 'CommandHighlight', 'ImageLocation', 'ImageSize', 'ImageNormal', 'ImageHighlight', 'BackgroundImage', 'EnterSound']
def pvalue(e, k): return '%s %s' % (flt(e), flt(e)) if k in ('ImageLocation', 'ImageSize') else imagetext(e) if 'Image' in k else word(e)
def pieceblock(e):
    s = '{'
    for _ in range(e.r.randrange(4)):
        w = e.r.random(); k = e.r.choice(PIECE); s += ' ' + ('Unknown_%d' % e.r.randrange(9) if w < .08 else e.r.choice(['HighlightText', 'BackgroundText']) + q(e, layout(e)) + q(e, word(e)) if w < .3 else k + q(e, pvalue(e, k)))
    return s + ws(e) + '}'
def screenblock(e, full=True):
    s = '{'
    for _ in range(e.r.randrange(6)):
        w = e.r.random()
        s += attribute(e) if w < .3 else double(e) if w < .5 else ' Piece_%d ' % e.r.randrange(9) + pieceblock(e) if w < .7 else ' ' + e.r.choice(['Table', 'PassiveTable']) + ws(e) + tableblock(e, 1) if w < .9 else ' ProfileList '
    return s + ws(e) + '}'
def start(e, s, spoil=0.1, sep=True):
    """the text to read; sometimes the first character is wrong"""
    if e.r.random() < spoil: s = '~' + s[1:]
    parse_text(e, (ws(e) if sep else '') + s + ' next { } }}'); e.wi(0x5523CC, 5)
def error(e, a):
    """at the end of the file the original would not return: give it a closing bracket"""
    logva(e, a)
    if b'EOF' in e.cs(a[0]): e.wu(0x5523C8, e.cstr('}  '))
def U(name, f, **kw):
    def s(e): ui(e); e.stub('UI_ParseError', fn=error); e.stub('UIDialog_ParseProfileList'); return f(e)
    return case(name, s, **kw)
def eof(e, s):
    """sometimes the file ends too early"""
    if B(e, .12): parse_text(e, '{' + ws(e))
    else: start(e, s, 0.05)
def dialog(e):
    d = e.alloc(0x398); e.wu(d, e.cstr('Main'))
    for o in (0xE4, 0x2F0): e.wi(d + o, e.r.choice([0, 1, 7, 8]))
    for o in (0x108, 0x1FC): e.wi(d + o, e.r.choice([0, 1, 58, 59, 60]) if o == 0x108 else e.r.choice([0, 1, 57]))
    for i in range(32): e.wu(d + 0x30 + 4 * i, e.r.choice([0, 0, e.cstr('old')]))
    for i in range(5): e.wu(d + 0x314 + 4 * i, e.r.choice([0, 0, 0, 0x99]))
    e.wu(d + 0x380, *[e.r.choice([0, 0, 0x99]) for _ in range(6)]); e.wu(d + 0xB8, e.r.choice([0, 1, 5])); return d
def P(e): p = piece(e); e.wu(p, e.cstr('Play')); e.wi(p + 0x54, e.r.choice([0, 1, 59, 60])); return p
def _phl(e): return [P(e), dialog(e), e.cstr(layout(e)), e.cstr(word(e))]
def _hl(e): return [dialog(e), e.cstr(layout(e)), e.cstr(word(e))]
def _ci(e): return [dialog(e), e.cstr(imagetext(e))]
def _bg(e): return [P(e), dialog(e), e.cstr(imagetext(e))]
def _dbl(e): k = e.r.choice(['HighlightText', 'BackgroundText', 'EditBox', 'editbox', 'None']); return [dialog(e), e.cstr(k), e.cstr(boxes(e) if k[0] in 'Ee' else layout(e)), e.cstr(word(e))]
ALL = BUTTONS + SOUNDS + OTHER
def _attr(e): e.k = getattr(e, 'k', 0); k = e.r.choice(ALL + ['Unknown']); return [dialog(e), e.cstr(up(e, k)), e.cstr(value(e, k))]
def cellof(e): return cell(e, e.alloc(0x78))
def _item(e): start(e, q(e, word(e)) + q(e, word(e))); return [e.cstr(e.r.choice(['ListOption', 'ListDefault', 'listdefault', 'ListBad'])), dialog(e), cellof(e)]
def _list(e): eof(e, cell_list(e)); return [cellof(e), dialog(e)]
def _rowel(e):
    k = e.r.choice(['CellGlow', 'CellFixed', 'CellList', 'CommandSelect', 'Table', 'highlightImage', 'Bad']); e.b(0x5523FA, B(e, .2))
    start(e, cell_list(e) if k == 'CellList' else tableblock(e, 1) if k == 'Table' else q(e, imagetext(e) if 'Im' in k else e.r.choice(['0', '1']) if k == 'CellGlow' else word(e)), 0.03); return [dialog(e), e.cstr(k), row(e, e.alloc(32))]
def T(e):
    t = table(e)
    for o in (0x6C, 0x7C, 0x8C): vector(e, t + o, 4, e.r.randrange(3), lambda e, p, i: e.wi(p, 9 + i))
    for o in (0x130, 0x144): e.wu(t + o, e.alloc(0x18))
    return t
def _layel(e): k = e.r.choice(LAYOUT + ['Bad']); start(e, layvalue(e, k), 0.03); return [T(e), e.cstr(up(e, k))]
def junk(e, n): a = e.alloc(n); e.w(a, bytes(e.r.randrange(256) for _ in range(n))); return a
def el(names, val, size):
    def f(e):
        k = e.r.choice(names); start(e, q(e, val(e)), 0.03); w = e.cstr(k if B(e, .8) else 'Other'); return w, e.cstr(k), junk(e, size)
    return f
def _just(e): w, k, o = el(['ColumnJustify'], lambda e: e.r.choice(['center', 'left', 'CENTER']), 4)(e); return [w, o]
def _pt(e): w, k, o = el(['Location', 'Size'], lambda e: '%s %s' % (flt(e), flt(e)), 8)(e); return [w, k, o]
def _col(e): w, k, o = el(['FG', 'BG'], lambda e: ' '.join(flt(e) for _ in range(4)), 16)(e); return [w, k, o]
def _int(e): w, k, o = el(['A', 'B'], num, 4)(e); return [w, o, k]
def _flt(e): w, k, o = el(['A', 'B'], flt, 4)(e); return [w, o, k]
def _img(e): w, k, o = el(['A', 'B'], image8, 0x14)(e); e.wu(o, e.alloc(0x18)); return [w, k, o]
def _row(e): eof(e, rowblock(e)); return [T(e), dialog(e), B(e)]
def _lay(e): eof(e, layoutblock(e)); return [T(e), dialog(e)]
def _tel(e): k = e.r.choice(['Row', 'Header', 'Layout', 'layout', 'Bad']); start(e, layoutblock(e) if k[0] in 'Ll' else rowblock(e), 0.02); return [T(e), dialog(e), e.cstr(k)]
def _tab(e): eof(e, tableblock(e)); return [dialog(e), T(e)]
def _ptab(e): start(e, tableblock(e), 0.02); return [dialog(e), B(e)]
def _rtab(e): start(e, tableblock(e), 0.02); return [dialog(e), row(e, e.alloc(32))]
def quoted(e, v):
    """also: line ends in the text, an empty text, a missing closing quote"""
    w = e.r.random(); start(e, q(e, v if w < .7 else '' if w < .8 else v + '\n' + 'x' if w < .9 else 'a\rb'), 0.05)
def _pattr(e): k = e.r.choice(ALL); quoted(e, value(e, k)); return [dialog(e), e.cstr(k)]
def _pdbl(e): start(e, q(e, layout(e)) + q(e, word(e)), 0.02); return [P(e), dialog(e), e.cstr(e.r.choice(['HighlightText', 'BackgroundText']))]
def _psat(e): k = e.r.choice(PIECE); return [P(e), dialog(e), e.cstr(k), e.cstr(pvalue(e, k))]
def _ppat(e): k = e.r.choice(PIECE); quoted(e, pvalue(e, k)); return [dialog(e), P(e), e.cstr(k)]
def _copy(e): return [junk(e, 24), junk(e, 24)]
def _pblk(e): eof(e, pieceblock(e)); return [dialog(e), P(e)]
def _piece(e): start(e, pieceblock(e), 0.02); return [dialog(e), e.cstr('Play')]
def small(e): d = dialog(e); e.wi(d + 0xB8, 1); return d
def _blk(e): eof(e, screenblock(e)); return [small(e)]
def _scr(e): e.wu(0x5523D0, e.r.choice([0, dialog(e)])); parse_text(e, 'Main_%d ' % e.r.randrange(9) + screenblock(e)); return []
def screens(e): return ws(e) + ''.join('Screen%d%s' % (i, ws(e)) + screenblock(e) + ws(e) for i in range(e.r.randrange(4)))
def _scrs(e): return [e.cstr(screens(e))]
def _load(e): e.stub('UI_LoadFile', 0 if B(e, .1) else e.cstr('// comment\n' + screens(e) + '/* end */')); return [e.cstr('FrontEndUI.txt')]
CASES = [U('UIPiece_AddHighlightText', _phl, n=100), U('UIDialog_AddHighlightText', _hl, n=100), U('UIDialog_AddCachedImage', _ci, n=100), U('UIPiece_SetBackgroundImage', _bg, n=60), U('UIDialog_SetDoubleAttribute', _dbl, n=100),
    U('UIDialog_SetAttribute', _attr, n=600), U('UICell_ParseListItem', _item, n=100), U('UICell_ParseList', _list, n=100), U('UIRow_ParseElement', _rowel), U('UITable_ParseLayoutElement', _layel, n=400), U('UI_ParseJustifyElement', _just, n=60),
    U('UI_ParsePointElement', _pt, n=60), U('UI_ParseColorElement', _col, n=60), U('UI_ParseIntElement', _int, n=60), U('UI_ParseFloatElement', _flt, n=60), U('UI_ParseImageElement', _img, n=60),
    U('UITable_ParseRow', _row, n=100), U('UITable_ParseLayout', _lay, n=100), U('UITable_ParseElement', _tel, n=100), U('UITable_ParseBlock', _tab, n=100), U('UIDialog_ParseTable', _ptab, n=100), U('UIDialog_ParseRowTable', _rtab, n=60),
    U('UIDialog_ParseAttribute', _pattr), U('UIPiece_ParseDoubleAttribute', _pdbl, n=60), U('UIPiece_SetAttribute', _psat), U('UIImage_Copy', _copy, n=5), U('UIPiece_ParseAttribute', _ppat), U('UIPiece_ParseBlock', _pblk, n=100),
    U('UIDialog_ParsePiece', _piece, n=60), U('UIDialog_ParseBlock', _blk, n=100), U('UI_ParseScreen', _scr, n=60), U('UI_ParseScreens', _scrs, n=60), U('UI_LoadScreens', _load, n=60)]
