#!/usr/bin/env python3
"""reach.py: which stubs of the Vita build (port/gen/stubs.c: decomp_missing) the game can reach, and how early.

Call graph of port/vita/build/csx.elf (linked with -q, so every call / address-taking keeps its relocation):
  - code -> function: R_ARM_THM_CALL / JUMP24 (direct calls) and MOVW/MOVT / ABS32 of a function symbol (its address
    taken: callback, table entry built in code);
  - code -> data object: MOVW/MOVT / ABS32 of a data symbol inside the original data image (xdata; objects are the
    named globals of port/gen/symbols.ld, each up to the next name);
  - data object -> function: port/gen/relocs.c reloc_func (the original image's function pointers: vtables, command
    tables, g_engfuncs ...), attributed to the object that contains the word;
  - data object -> data object: relocs.c reloc_data (pointers inside the image, their original target).
Reaching a data object makes every function it points to reachable (over-approximation: a vtable reached = all of its
virtual functions).  Breadth-first, a phase not entering the roots of later phases; from the roots of each phase; a stub's rank is (first phase that reaches it, depth).

usage: reach.py [--elf port/vita/build/csx.elf] [--md docs/boot_stubs.md]"""
import os, re, subprocess, sys, struct, bisect, collections, argparse
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VITASDK = os.environ.get('VITASDK', '/home/claude/vitasdk')
XLO = 0x3210C0

# phases: (name, root functions).  Roots missing from the build are reported.
PHASES = [
    ('1 start-up (relocs, static constructors)', ['main', 'plat_apply_relocs', 'plat_run_static_ctors']),
    ('2 CS_main up to RunEngine', ['CS_main', 'XboxUI_InitLauncher', 'XboxUI_InitGame']),
    ('3 RunEngine / Sys_InitGame / Host_Init', ['RunEngine', 'Sys_InitGame', 'Host_Init']),
    ('4 main loop, first frame, front end (FrontEnd.SXWad UI)', ['CEngine_Frame', 'Host_Frame', 'Host_RunFrame', 'VGui_Paint', 'XboxUI_Init']),
    ('5 map load (de_aztec)', ['Host_Map_f', 'Host_Map', 'SV_SpawnServer', 'Mod_ForName', 'Mod_LoadBrushModel', 'CL_ParseServerInfo', 'R_NewMap', 'WorldMesh_Build']),
    ('6 game frame (client, server, bots)', ['SV_Frame', 'SV_Physics', 'StartFrame', 'CCSBotManager_StartFrame', 'CCSBot_Update', 'ClientDLL_Frame', 'CL_ParseServerMessage', 'CL_ReadPackets', 'CL_Move', 'HUD_Frame', 'V_RenderView', 'R_RenderView']),
]

def run(cmd): return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--elf', default=ROOT + '/port/vita/build/csx.elf'); ap.add_argument('--md')
    a = ap.parse_args()
    # symbols
    funcs, data, addr_of = {}, {}, {}
    weak_syms = set()
    for l in run([VITASDK + '/bin/arm-vita-eabi-nm', a.elf]).split('\n'):
        p = l.split()
        if len(p) != 3: continue
        v, t, n = int(p[0], 16), p[1], p[2]
        addr_of[n] = v
        if t in 'Ww': weak_syms.add(n)
        (funcs if t in 'TtWw' else data)[n] = v
    xstart = addr_of['xdata_start']
    # stubs and their original addresses
    stub_addr = {}
    for m in re.finditer(r'void (\w+)\(void\) \{ decomp_missing\(0x([0-9A-F]+)\); \}', open(ROOT + '/port/gen/stubs.c').read()):
        if m.group(1) in weak_syms or m.group(1).startswith('FUN_'): stub_addr[m.group(1)] = int(m.group(2), 16)
    # (a weak named stub overridden by a strong definition is not a stub: STL instantiations defined through macros)
    # xdata objects: named symbols inside xdata (by original VA)
    objs = sorted((v - xstart + XLO, n) for n, v in addr_of.items() if xstart <= v < xstart + 0x4E7000 and n != 'xdata_start')
    okeys = [o[0] for o in objs]
    def obj_at(va):
        i = bisect.bisect_right(okeys, va) - 1
        return objs[i][1] if i >= 0 else None
    # code edges
    edges = collections.defaultdict(set); calls = collections.defaultdict(set); cur = None
    dis = subprocess.Popen([VITASDK + '/bin/arm-vita-eabi-objdump', '-dr', '--no-show-raw-insn', a.elf], stdout=subprocess.PIPE, text=True)
    hdr = re.compile(r'^[0-9a-f]+ <([^>]+)>:'); rel = re.compile(r'R_ARM_(\w+)\t([^\s+-]+)(?:([+-])0x([0-9a-f]+))?')
    for line in dis.stdout:
        m = hdr.match(line)
        if m: cur = m.group(1); continue
        m = rel.search(line)
        if m and cur:
            kind, tgt = m.group(1), m.group(2)
            if kind in ('THM_CALL', 'THM_JUMP24', 'JUMP24', 'CALL') and tgt in funcs: calls[cur].add(tgt)
            if tgt == 'xdata_start' and m.group(4):
                va = XLO + int(m.group(4), 16) * (1 if m.group(3) == '+' else -1)
                o = obj_at(va)
                if o: edges[cur].add('@' + o)
            elif tgt in funcs: edges[cur].add(tgt)
            elif tgt in addr_of and xstart <= addr_of[tgt] < xstart + 0x4E7000: edges[cur].add('@' + tgt)
    # data edges from relocs.c
    rel_c = open(ROOT + '/port/gen/relocs.c').read()
    for off, fn in re.findall(r'\{ 0x([0-9A-F]+), (\w+) \}', rel_c):
        o = obj_at(XLO + int(off, 16))
        if o: edges['@' + o].add(fn)
    img = open(ROOT + '/ref/cs_image.bin', 'rb').read()
    m = re.search(r'reloc_data\[\d+\] = \{(.*?)\};', rel_c, re.S)
    for off in re.findall(r'0x([0-9A-F]+)', m.group(1)):
        va = XLO + int(off, 16); o = obj_at(va)
        tgt = struct.unpack_from('<I', img, va - 0xFFF8)[0]; t = obj_at(tgt) if XLO <= tgt < 0x807FE0 else None
        if o and t and t != o: edges['@' + o].add('@' + t)
    # BFS per phase, in two tiers: (a) direct calls only, (b) everything (function pointers, tables)
    first = {}; parent = {}; missing_roots = []
    seen = set()
    for tier, graph in ((0, calls), (1, edges)):
      for pi, (pname, roots) in enumerate(PHASES):
        barrier = {r for _, rs in PHASES[pi + 1:] for r in rs}   # later phases' roots are not entered early
        q = collections.deque()
        for n in [r for r in roots if r in funcs] + (sorted(x for x in seen if first[x][0] == pi) if tier else []):
            if n not in seen: seen.add(n); parent[n] = None; first[n] = (pi, tier, 0)
            q.append((n, first[n][2]))
        while q:
            n, d = q.popleft()
            for t in sorted(graph.get(n, ())):
                if t not in seen and t not in barrier:
                    seen.add(t); parent[t] = n; first[t] = (pi, tier, d + 1); q.append((t, d + 1))
    missing_roots = [r for _, rs in PHASES for r in rs if r not in funcs]
    reach = sorted(((first[s][1], first[s][0], first[s][2]), s) for s in stub_addr if s in first)
    owners = {}
    for f, who in (('missing_named_game.tsv', 'p4 (named game)'), ('missing_named_lib.tsv', None)):
        for l in open(ROOT + '/docs/' + f):
            p = l.split()
            if len(p) >= 2:
                ad = int(p[0], 16)
                if who: owners[p[1]] = who
                elif 0x1FE800 <= ad < 0x240220: owners[p[1]] = 'p4 (CRT / XAPI)'
                elif 0x303900 <= ad < 0x318200: owners[p[1]] = 'p1 (D3D)'
                elif 0x244900 <= ad < 0x2D0800 or 0x2F9140 <= ad < 0x303900: owners[p[1]] = 'p3 (sound)'
                elif 0x2D0800 <= ad < 0x2F9140: owners[p[1]] = 'XGraphics (nobody)'
    NET = re.compile(r'^(XNet|XOnline|WSA|socket|closesocket|setsockopt|getsockopt|sendto|recvfrom|send_|recv_|bind_|select_|ioctlsocket|htons|ntohs|htonl|ntohl|inet_|getsockname|connect_|listen_|accept_)')
    frag = {}
    for l in open(ROOT + '/docs/fragments_c2.tsv'):
        p = l.rstrip('\n').split('\t')
        if len(p) >= 4 and re.fullmatch(r'[0-9A-F]{6}', p[0]): frag[int(p[0], 16)] = p[3]
    def owner(s):
        if stub_addr[s] in frag: return 'none needed (docs/fragments_c2.tsv: %s)' % frag[stub_addr[s]][:60]
        if NET.match(s): return 'network (unowned; platform xapi_net.c)'
        if s.startswith('XMVDecoder'): return 'movie / XMV (unowned)'
        if 0x318200 <= stub_addr[s] < 0x31A000: return 'p2 input (done in xapi_input.c)'
        if s in owners: return owners[s]
        ad = stub_addr[s]
        if 0x1FE800 <= ad < 0x240220: return 'p4 (CRT / XAPI)'
        if 0x103800 <= ad < 0x107900: return 'p3 (XACT engine)'
        if 0x303900 <= ad < 0x318200: return 'p1 (D3D)'
        if 0x244900 <= ad < 0x2D0800 or 0x2F9140 <= ad < 0x303900: return 'p3 (sound)'
        if 0x2D0800 <= ad < 0x2F9140: return 'XGraphics (nobody)'
        return 'nobody'
    def path(s):
        p = []; n = s
        while n is not None and len(p) < 40: p.append(n); n = parent.get(n)
        return ' <- '.join(p[1:6])
    out = ['# Stubs reachable on the boot path (tools/reach.py)', '',
           'Generated by `python3 tools/reach.py --md docs/boot_stubs.md` from port/vita/build/csx.elf (after gen_skeleton + make).',
           'Phase = the first phase whose roots reach the stub; "call" = through direct calls only (certainly on the path when its',
           'caller runs), "table" = only through function pointers / tables (vtables, g_engfuncs, callbacks); depth = hops.  Reachability goes',
           'through function-pointer tables (vtables, g_engfuncs, command lists), so it over-approximates: "reachable" means',
           '"can be called", earlier phases and smaller depths first.  "via" shows the first callers on one shortest path.', '',
           'Stubs: %d, reachable: %d.  Roots not in the build: %s.' % (len(stub_addr), len(reach), ', '.join(missing_roots) or 'none'), '']
    cnt = collections.Counter(owner(s).split(' (docs/')[0] for _, s in reach)
    out.append('Owners of the reachable stubs: ' + ', '.join('%s %d' % kv for kv in cnt.most_common()) + '.')
    callcnt = collections.Counter(owner(s).split(' (docs/')[0] for (t, p, d), s in reach if t == 0)
    out.append('Of them reached by direct calls: ' + ', '.join('%s %d' % kv for kv in callcnt.most_common()) + '.')
    out.append('')
    out += ['Notes (p2, 2026-12-23):',
            '- Implemented natively by p2 this round (so no longer stubs): XPP input rest (XGetDevices_xb, XGetDeviceChanges_xb,',
            '  XGetDeviceEnumerationStatus_xb, XInputClose_xb, XInputSetState, XDEVICE_TYPE_VOICE_*) in src/platform/vita/xapi_input.c;',
            '  every WinSock _xb / XNet / XOnline call the game makes and the XMV movie decoder in src/platform/vita/xapi_live_net.c',
            '  (offline: no cable, no sign-in; intro movies end at once); 0BF330 (jmp to DirtyDisc_ShowScreen) in src/engine/startup_p2.c.',
            '- "none needed": addresses docs/fragments_c2.tsv records as not separate functions (catch blocks, replaced',
            '  iostream instantiations, tails); they are reached only through table words the relocator treats as pointers.',
            '- The Xbox Live UI library (UIXCreateLiveEngine, LiveEngine_*, UIXSkin_*, XFriends_*, 0x207000-0x20B000, XAPI range) is',
            '  implemented by p2 as an inert offline engine in src/platform/vita/uix_live.c: Live_Init runs on every boot',
            '  (RunEngine -> GameSession_F2CF0) and shows the dirty-disc screen if UIXCreateLiveEngine fails.', '']
    for pi, (pname, roots) in enumerate(PHASES):
        rows = [(t, d, s) for (t, p, d), s in reach if p == pi]
        out += ['## Phase %s (%d stubs: %d by direct calls)' % (pname, len(rows), sum(1 for r in rows if r[0] == 0)), '', 'roots: ' + ', '.join(roots), '',
                '| reached by | depth | stub | address | owner | via |', '|---|---|---|---|---|---|']
        for t, d, s in rows:
            o = owner(s)
            if t and stub_addr[s] & 0xF and s.startswith('FUN_'): o += ' (doubtful: an unaligned table word, probably not a function pointer)'
            out.append('| %s | %d | %s | %06X | %s | %s |' % ('call' if t == 0 else 'table', d, s, stub_addr[s], o, path(s)))
        out.append('')
    text = '\n'.join(out) + '\n'
    if a.md: open(a.md, 'w').write(text)
    else: print(text)
    print('stubs %d, reachable %d; %s' % (len(stub_addr), len(reach), dict(cnt)), file=sys.stderr)

if __name__ == '__main__':
    main()
