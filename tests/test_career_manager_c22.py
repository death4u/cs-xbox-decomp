"""career mode: career_tasks_c2.c and its vector / sort templates (career_stl_c2.c)"""
from c22lib import *
sizes(F1273B0=529, F1280B0=663)
TASKS, REP = 0x552A78, 0
NAMES = ['Gunner', 'Ace', 'Bill', 'Ace', 'Hank', 'Zed', 'Bo', 'Al', 'gunner']
MAPS = ['de_dust', 'de_aztec', 'cs_office', 'de_nuke', 'cs_italy', 'de_train', 'de_inferno', 'cs_assault', 'de_prodigy']
TIERS = ['one', 'one', 'two', 'thre']
def pad(s, n): return s.encode().ljust(n, b'\0')
def character(e, name=None):
    r = e.r; return pad(name or r.choice(NAMES), 32) + pad(r.choice(['ak47', 'm4a1']), 16) + struct.pack('<4i', r.choice([1, 2, 2, 3, 5]), r.randrange(100), r.randrange(100), r.randrange(100))
def cmap(e, name=None, tier=None, beaten=None):
    r = e.r; return pad(name or r.choice(MAPS), 12) + pad(tier or r.choice(TIERS), 5) + bytes([r.randrange(2) if beaten is None else beaten, r.randrange(256), r.randrange(256)]) + struct.pack('<2i', r.randrange(4), r.randrange(4))
def vector(e, items, size, spare=None, at=None, empty=True):
    """std::vector at `at`: elements, and room for some more"""
    at = at or e.alloc(16); spare = e.r.choice([0, 0, 1, 2, 5]) if spare is None else spare
    if not items and not spare and empty: e.wi(at, 0x77, 0, 0, 0); return at
    b = e.alloc((len(items) + spare) * size + 16); e.w(b, b''.join(items) + bytes(e.r.randrange(256) for _ in range(spare * size))); e.wu(at, 0x77, b, b + len(items) * size, b + (len(items) + spare) * size); return at
def characters(e, n=None, spare=None, at=None): return vector(e, [character(e) for _ in range(e.r.randrange(6) if n is None else n)], 64, spare, at)
def maps(e, n=None, spare=None, at=None): return vector(e, [cmap(e) for _ in range(e.r.randrange(5) if n is None else n)], 28, spare, at)
def mapsets(e, n=None, spare=None, at=None, of=None):
    n = e.r.randrange(4) if n is None else n; l = [e.rd(maps(e, of), 16) for _ in range(n)]; spare = e.r.choice([0, 0, 1, 2, 5]) if spare is None else spare
    at = at or e.alloc(16); b = e.alloc((n + spare) * 16 + 16); e.w(b, b''.join(l) + b'\x11' * (16 * spare))
    if not n and not spare: b = 0
    e.wu(at, 0x77, b, b + 16 * n, b + 16 * (n + spare)); return at
def manager(e, team=None, pool=None, progress=None, tasks=None):
    """TheCareerTasks: tasks, team, available characters, three maps for each set"""
    r = e.r; m = e.alloc(0x44); libc(e); e.wu(TASKS, m); e.wi(m, r.choice([0, 5, 12, 100])); l = []
    g = e.alloc(16); order = MAPS[:]; k = 0
    n = r.choice([0, 1, 3, 3]); done = r.randrange(3 * n + 1) if progress is None else progress; b = []
    for i in range(n):
        s = e.alloc(16); vector(e, [cmap(e, order[3 * i + j], TIERS[i], int(3 * i + j < done)) for j in range(3)], 28, 0, s); b.append(e.rd(s, 16))
    vector(e, b, 16, None, m + 0x34); e.maps = order[:3 * n] or ['x']
    for i in range(r.randrange(5) if tasks is None else tasks):
        t = e.alloc(0x20); e.wu(t, e.vtable('CCareerTask'), r.choice([0, 1, 1]), e.cstr(r.choice(['kill', 'win', 'killall']))); e.w(t + 12, pad(r.choice(order[:3 * n] + TIERS[:n] + ['any']), 12)); l.append(struct.pack('<I', t))
    vector(e, l, 4, None, m + 4); e.tasks = l
    characters(e, team, None, m + 0x14); characters(e, pool, None, m + 0x24)
    e.stub('Con_Printf'); return m
def args(e, *a):
    """the arguments of the console command"""
    e.wi(0x4253E8, len(a)); e.wu(0x4251A8, *[e.cstr(str(x)) for x in a]); e.wu(0x4251A8 + 4 * len(a), 0)
    e.wu(0x378558, e.fn('Cmd_Argc')); e.wu(0x37855C, e.fn('Cmd_Argv', 'v', 'o'))
def argn(e, n, *a):
    """now and then a wrong number of arguments"""
    a = list(a)
    if chance(e, 0.12): a = a[:e.r.randrange(len(a))] if chance(e) else a + ['more']
    args(e, 'cmd', *a)
# --- sort
def scored(e, n): 
    b = e.alloc(8 * n + 32)
    for i in range(n): e.f(b + 8 * i, e.r.choice([1.0, 2.0, 3.5, e.r.uniform(-9, 9)])); e.wi(b + 8 * i + 4, i)
    return b
def chars(e, n):
    b = e.alloc(64 * n + 128); w = e.r.randrange(4); l = [character(e, None if w else 'c%03d' % e.r.randrange(900)) for _ in range(n)]
    if w == 1: l = l[:1] * n
    elif w == 2: l.sort(key=lambda x: (-struct.unpack_from('<i', x, 48)[0], x[:32]), reverse=chance(e))
    e.w(b, b''.join(l)); return b
def srt(make, size, lo=0, hi=30, more=()):
    def f(e): n = e.r.randrange(lo, hi); b = make(e, n); return [b, b + n * size] + [x(n) for x in more]
    return f
def med(make, size, last=0):
    def f(e): n = e.r.choice([3, 5, 41, 42, 60, 100]); b = make(e, n); return [b, b + (n // 2) * size, b + (n - 1) * size]
    return f
def rot(make, size):
    def f(e): n = e.r.randrange(2, 14); b = make(e, n); return [b, b + e.r.randrange(0, n + 1) * size, b + n * size]
    return f
def heap(make, words, push):
    def f(e):
        n = e.r.randrange(2, 20); b = make(e, n); v = make(e, 1); hole = e.r.randrange(n) if push else e.r.randrange(max(1, n // 2))
        return [b, hole, e.r.randrange(hole + 1) if push and chance(e, 0.3) else 0 if push else n] + [e.ri(v + 4 * i) for i in range(words)]
    return f
def _part(e): n = e.r.randrange(33, 90); b = chars(e, n); return [e.alloc(16), b, b + n * 64]
def _sort(e): n = e.r.choice([0, 1, 2, 20, 32, 33, 60, 120]); b = chars(e, n); return [b, b + n * 64, e.r.choice([n, n, n, 0, 1, 3])]
def _less(e):
    b = chars(e, 2)
    if chance(e, 0.3): e.w(b + 64, e.rd(b, 64))
    if chance(e): e.w(b + 64, e.rd(b, e.r.choice([1, 2, 3, 4])))
    return [b, b + 64]
def family(name, make, size, intro):
    w = size // 4; l = [case(name + 'Sort_SortHeap', srt(make, size)), case(name + 'Sort_MakeHeap', srt(make, size)), case(name + 'Sort_InsertionSort', srt(make, size)), case(name + 'Sort_Median', med(make, size), n=80), case(name + 'Sort_Median3', med(make, size)), case(name + 'Sort_Rotate', rot(make, size)),
                        case(name + 'Sort_AdjustHeap', heap(make, w, 0)), case(name + 'Sort_PushHeap', heap(make, w, 1))]
    return l + ([case(name + 'Sort_Partition', _part), case(name + 'Sort_Sort', _sort, n=150)] if intro else [])
# --- vectors
def rng(make, size, back=0):
    """first, last, destination (NULL only for an empty range or as the original allows)"""
    def f(e): n = e.r.randrange(6); b = make(e, n + 1); d = e.alloc(size * n + 64); return [b, b + n * size, d + n * size if back else d]
    return f
def filln(make, size, null=1):
    def f(e): n = e.r.randrange(6); return [e.alloc(size * n + 64), n, make(e, 1)]
    return f
def fill(make, size):
    def f(e): n = e.r.randrange(6); b = make(e, n + 1); return [b, b + n * size, make(e, 1)]
    return f
def mp(e, n): b = e.alloc(28 * n + 64); e.w(b, b''.join(cmap(e) for _ in range(n))); return b
def insert(vec_, make, size, one=0):
    def f(e):
        libc(e); v = vec_(e); b, en = e.ru(v + 4), e.ru(v + 8); n = (en - b) // size; pos = b + size * e.r.randrange(n + 1)
        value = make(e, 1) if not n or chance(e, 0.8) else b + size * e.r.randrange(n)
        return [v, e.alloc(16), pos, value] if one else [v, pos, e.r.choice([0, 1, 1, 2, 3, 7]), value]
    return f
def pushb(vec_, make): 
    def f(e): libc(e); return [vec_(e), make(e, 1)]
    return f
def _erase(e): v = characters(e, e.r.randrange(1, 6)); b, en = e.ru(v + 4), e.ru(v + 8); return [v, e.alloc(16), b + 64 * e.r.randrange((en - b) // 64)]
def _cc(e): libc(e); return [maps(e), e.alloc(16)]
def _assign(e): libc(e); v = maps(e); return [v, v if chance(e, 0.1) else maps(e)]
def oneset(e, n=1): return e.ru(mapsets(e, n, 0) + 4) if n else e.alloc(16)
def _setfill(e): libc(e); n = e.r.randrange(4); b = oneset(e, n); return [b, b + 16 * n, maps(e)]
def _setback(e): libc(e); n = e.r.randrange(4); b = oneset(e, n); return [b, b + 16 * n, (oneset(e, n) if chance(e) else b) + 16 * n]
def _setfilln(e): libc(e); n = e.r.randrange(4); return [e.alloc(16 * n + 16), n, maps(e)]
def _setcopy(e): libc(e); n = e.r.randrange(4); b = oneset(e, n); return [b, b + 16 * n, e.alloc(16 * n + 16)]
def _setrange(e): libc(e); n = e.r.randrange(4); b = oneset(e, n); return [b, b + 16 * n]
def _setdestroy(e): libc(e); return [mapsets(e)]
def _setins(e): libc(e); v = mapsets(e); b, en = e.ru(v + 4), e.ru(v + 8); return [v, b + 16 * e.r.randrange((en - b) // 16 + 1), e.r.choice([0, 1, 1, 2, 3, 7]), maps(e)]
# --- the manager
def _m(e): return [manager(e)]
def _bufp(e): n = e.r.choice([0, -1, 5, 40, 400]); r = e.alloc(4); e.wi(r, n); return [e.alloc(600), r, e.cstr(e.r.choice(['x%d %d %d\n', '%d', 'abc'] if n != 5 else ['abc', 'a%.1d'])), e.r.randrange(9), 22, 3]
def _ctor(e): libc(e); return [e.alloc(0x44)]
def _dtor(e):
    m = manager(e)
    if e.ru(m + 8) != e.ru(m + 12) and chance(e): e.wi(e.ru(m + 8), 0)
    return [m]
def _add(e): m = manager(e); e.stub('CareerTaskVector_InsertN'); return [m, 0x1234]
def _setdone(e): m = manager(e); e.stub('CCareerTask_IsForMap', lambda a: e.rs.random() < 0.7); return [m, e.cstr('de_dust'), e.cstr(e.r.choice(['kill', 'win', 'killall', 'k'])), e.r.randrange(2)]
def _event(e): m = manager(e); e.wi(e.globals + 0xC, e.string('de_dust')); return [m, e.r.randrange(9)]
def _savemaps(e): m = manager(e); r = e.alloc(4); e.wi(r, 900); return [m, e.alloc(1000), r]
def _find(e): m = manager(e); return [m, e.cstr(e.r.choice(e.maps * 3 + ['DE_DUST', 'zz'])), e.r.choice([0, 1, 1])]
def files(e, ok=0.8):
    e.stub('Cvar_DirectSet'); e.stub('Str_ToWide', 0x5150)
    def write(e, a): e.log.append(('save file', [('s', e.rd(a[1], a[2]))]))
    e.stub('SaveGame_WriteFile', chance(e, ok), fn=write)
def _save(e): m = manager(e); files(e); return [m, e.cstr('mygame')]
def cmd(setup, *stubs):
    def f(e): m = manager(e); setup(e); return []
    return f
def none(e): args(e, 'cmd')
def who(vec_):
    def f(e):
        m = e.ru(TASKS); b, en = e.ru(m + vec_), e.ru(m + vec_ + 4); n = (en - b) // 64; x = e.cs(b + 64 * e.r.randrange(n)).decode() if n and chance(e, 0.85) else 'Nobody'
        argn(e, 2, x.upper() if chance(e, 0.3) else x)
    return f
def _start(e):
    files(e, 1); e.wu(0x37BDA0, e.cstr('mygame')); k = e.r.random(); e.stub_addr(0x238F72, 'remove', 'i', 'c', [('s', 's')])
    l = [0x7001, 0x7002] if k < 0.75 else [0x7001, 0] if k < 0.88 else [0]
    e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], l); e.stub_addr(0x22DF0D, 'EngineFprintf', 'i', 'c', [('s', 'p'), ('s', 's')]); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')])
    e.stub_addr(0xBF0E0, 'Sys_RelaunchGame', 'v', 'c', [('s', 'o')], 0, lambda e, a: e.log.append(('launch data', [('s', e.rd(a[0], 0xC00))])))
    argn(e, 2, e.r.choice(e.maps * 5 + ['zz']))
def _addchar(e): argn(e, 7, e.r.choice(['Rufus', 'A' * 40]), 3, e.r.randrange(99), '0x20', -4, e.r.choice(['ak47', 'b' * 20]))
def _setrep(e): argn(e, 2, e.r.choice([5, 0, -7, '0x1F', 'abc', "'a"]))
def _addset(e): argn(e, 11, e.r.choice(['tier1', 'a', 'longer tier']), *sum([[e.r.choice(MAPS + ['a_very_long_name']), e.r.randrange(4), e.r.randrange(9)] for _ in range(3)], []))
def _defeat(e): argn(e, 2, e.r.choice(e.maps * 5 + ['zz']))
def _savec(e): files(e, 0.5); argn(e, 2, 'mygame')
def _load(e):
    e.stub('Cbuf_AddText'); e.stub_addr(0x3BB50, 'Cbuf_Execute', 'v', 'c', []); b = e.cstr('hire x'); e.stub('SaveGame_ReadFile', e.r.choice([0, b, b]))
    args(e, *['loadcareer', 'mygame', 'x'][:e.r.choice([1, 2, 2, 2, 3])])
def _install(e):
    libc(e); e.wi(0x551854, chance(e, 0.8)); e.stub('Cbuf_AddText'); e.stub_addr(0x3BB50, 'Cbuf_Execute', 'v', 'c', [])
    def add(e, a):
        s = ['empty'] if a[1] == 0x1141E0 or not any(ad == a[1] or e.mc.sym.get(k) == a[1] for k, (ad, *_) in SIGS.items()) else [k for k, (ad, *_) in SIGS.items() if ad == a[1] or e.mc.sym.get(k) == a[1]]; e.log.append(('command', [('s', e.cs(a[0])), ('s', s[:1])]))
    e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'o')], 0, add); return []
# --- bots
def _botdtor(e):
    libc(e); m = e.alloc(0x40); h = e.alloc(12); l = [h] + [e.alloc(12) for _ in range(e.r.randrange(4))]
    for i, x in enumerate(l): e.wu(x, l[(i + 1) % len(l)], l[i - 1], 5)
    e.wu(m + 0x10, 0, h, len(l) - 1); return [m]
def _botcmd(e):
    m = e.alloc(0x40); e.wu(0x552A8C, m if chance(e, 0.8) else 0); e.wu(m, e.vtable('CBotManager')); e.engine('Cmd_Argv', e.cstr('bot_add')); return []
CV, MV, SV = 'CareerCharacterVector_', 'CareerMapVector_', 'CareerMapSetVector_'
CASES = family('ScoredItem', scored, 8, 0) + family('CareerCharacter', chars, 64, 1) + [
    case('ScoredItem_UninitializedCopy', rng(scored, 8), n=40), case('CareerCharacter_Less', _less, n=300),
    case(CV + 'InsertN', insert(characters, chars, 64), n=300), case(CV + 'Fill', fill(chars, 64), n=40), case(CV + 'CopyBackward', rng(chars, 64, 1), n=40), case(CV + 'UninitializedFillN', filln(chars, 64), n=40), case(CV + 'UninitializedCopy', rng(chars, 64), n=40),
    case(CV + 'PushBack', pushb(characters, chars)), case(CV + 'Erase', _erase, n=60),
    case(MV + 'InsertN', insert(maps, mp, 28), n=300), case(MV + 'Fill', fill(mp, 28), n=40), case(MV + 'CopyBackward', rng(mp, 28, 1), n=40), case(MV + 'UninitializedFillN', filln(mp, 28), n=40), case(MV + 'UninitializedCopy', rng(mp, 28), n=40), case(MV + 'UninitializedCopyConst', rng(mp, 28), n=40),
    case(MV + 'Copy', rng(mp, 28), n=40), case(MV + 'Insert', insert(maps, mp, 28, 1)), case(MV + 'PushBack', pushb(maps, mp)), case(MV + 'CopyConstruct', _cc, n=60), case(MV + 'Assign', _assign, n=300),
    case(SV + 'Fill', _setfill, n=60), case(SV + 'CopyBackward', _setback, n=60), case(SV + 'UninitializedFillN', _setfilln, n=60), case(SV + 'UninitializedCopy', _setcopy, n=60), case(SV + 'DestroyRange', _setrange, n=60), case(SV + 'Destroy', _setdestroy, n=60), case(SV + 'InsertN', _setins, n=300),
    case('BufPrintf', _bufp), case('CCareerTaskManager_CCareerTaskManager', _ctor, n=5), case('CCareerTaskManager_dCCareerTaskManager', _dtor), case('CCareerTaskManager_Reset', _m), case('CCareerTaskManager_AddTask', _add), case('CCareerTaskManager_SetTaskCompleteness', _setdone), case('CCareerTaskManager_HandleEvent', _event, n=60),
    case('CCareerTaskManager_PrintTasks', _m, n=60), case('CCareerTaskManager_PrintMapSets', _m), case('CCareerTaskManager_SaveMaps', _savemaps, n=100), case('CCareerTaskManager_FindMap', _find, n=600), case('CCareerTaskManager_Save', _save), case('CCareerTaskManager_FireAll', _m)] + [
    case('Career_ListRoster_f', cmd(none), n=60), case('Career_ListPool_f', cmd(none), n=60), case('Career_ClearRoster_f', cmd(none), n=60), case('Career_Reputation_f', cmd(none), n=60), case('Career_ShowTasks_f', cmd(none), n=60), case('Career_ShowMaps_f', cmd(none), n=60),
    case('Career_Fire_f', cmd(who(0x18))), case('Career_Hire_f', cmd(who(0x28)), n=300), case('Career_StartMatch_f', cmd(_start), n=300), case('Career_AddCharacter_f', cmd(_addchar)), case('Career_SetReputation_f', cmd(_setrep), n=80), case('Career_AddMapSet_f', cmd(_addset)),
    case('Career_DefeatMap_f', cmd(_defeat)), case('Career_SaveCareer_f', cmd(_savec), n=80), case('Career_LoadCareer_f', cmd(_load), n=80), case('InstallCareerTaskManager', _install, n=20),
    case('CBotManager_dCBotManager', _botdtor, n=30), case('Bot_ServerCommand', _botcmd, n=30)]
