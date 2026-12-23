# Brief for decompilation agents

You decompile functions of Counter-Strike (Xbox, default.xbe 2003) into readable C, one verified function at a time.

## Your workspace
- Your git worktree: /home/claude/csdecomp-wN (your branch wN). Work and commit only there. Never touch another
  worktree or /home/claude/csdecomp (master); the coordinator merges your branch.
- Original image: ref/cs_image.bin (file offset = VA - 0xFFF8). Ghidra's rough C: `python3 tools/show.py ADDR`.
  Disassembly: `python3 tools/disasm.py ADDR [N]`. Function list: ghidra/export/functions.tsv (addr, size, name, callees).
  Strings each function uses: ghidra/strings.tsv. Names found so far: docs/names_strings.tsv.
- Reference sources (for names, structures and logic; the Xbox build differs in places, so the binary decides):
  /home/claude/tools/regamedll (CS 1.6 game DLL), /home/claude/tools/hlsdk (Half-Life SDK), /home/claude/tools/xash3d (GoldSrc-like engine).

## The rule: every function is checked against the original
1. Write the C in src/<your module>/<file>.c. Header comment per function, exactly this form (tools/progress.py reads it):
   `/* 0B7E80: SV_RecursiveHullCheck ... */` (6 hex digits, colon, name).
2. Types: reuse src/common/mathlib.h and src/engine/bspfile.h; anything new goes in a header in your own module
   directory (do not edit the shared headers; note in your report what should move there).
3. Globals of the original: declare with `GLOBAL(type, name);` and put `name = 0xADDRESS;` in src/test/globals_wN.ld.
4. Intermediates the original keeps on the x87 stack: use `xreal` (long double in the test build), match the order of
   operations of the disassembly when a float result depends on it.
5. LTCG register arguments: the C takes normal parameters; the test maps them with orig_regs={'ecx': 0, ...}.
6. Test in tests/test_<module>_wN.py (see tests/test_world.py, tests/test_mathlib.py): random but meaningful inputs
   built in memory (SCRATCH area), outputs compared (`out=[(addr, nbytes, 'f32'|'bytes')]`, `ret='eax'|'eax_lo8'`).
   Run: `./tools/build_test.sh && cd tools && PYTHONPATH=../tests python3 difftest.py test_<module>_wN.py`.
7. A function counts only when its test passes. Then `git add -A && git -c user.name=agent -c user.email=agent@local commit -m "..."`.
   Commit after every verified function or two.
8. If a function cannot be tested in isolation (needs lots of game state), you may still decompile it, but mark the
   header `/* ADDR: Name (untested: reason) */` and keep it rare.

## Pace
Work continuously through your module in address order (callees before callers when practical). Do not stop after a
few functions: keep going until your context is nearly used up. Then finish with a short report: functions done
(addresses, names), anything untested, types that should move to shared headers, and where the next agent should continue.

## Pitfalls found so far
- Do not cast float to int with `(int)` in code that runs in tests: gcc reloads the x87 control word (fldcw). Use
  `Q_ftol` from src/engine/engine_w4.h (MSVC _ftol2 semantics). difftest now resets the FPU control word per call.
- Test helpers from w4 you may use: tests/w4util.py (patch_heap: bump allocator for the original malloc/free;
  patch_fs: fake IFileSystem; patch_log(addr, nargs): log calls to any cdecl function). CRT addresses (strcmp, sprintf,
  malloc, ...) are in src/test/globals_w4.ld.
- 0x012000-0x01DB50 is not model loading: STL, DetailTexture, NewWater, profile save, sequence.c, cdll callbacks.
  Model/BSP loading is elsewhere (find it by strings such as "Mod_" / lump errors).

## Library calls (from docs/CARRYOVER.md)
- Code at 0x1FE800 and above is XAPI / C runtime / libm, and 0x103800-0x107900 is the XACT sound engine: do not
  decompile it. When a game function calls one, call the native name instead: XAPI names are in docs/xapi_names.tsv
  and declared in src/platform/xapi/xapi.h; CRT calls use the standard C names (malloc 22D86A, free 22C609,
  sprintf 22C5B1 ...). In tests, keep mapping them to their original addresses through src/test/*.ld.
- Before decompiling a renderer function, read docs/CARRYOVER.md "Renderer": the decompiled renderer keeps world
  geometry on the GPU, skins models on the GPU, batches particles, re-encodes lightmaps from surf->samples and only
  rebuilds the gamma table (0BEB70) when its inputs change. Decompile faithfully first; these changes come after,
  behind the same function names.
- A call by name to an original function you have not decompiled must still link in the Vita build: declare it in a
  header with its address comment (`void Foo(int x);   /* 123456 */`), list it in a tests/*thunks*.py table, or add
  it to docs/extern_funcs.tsv. Check with `python3 tools/gen_skeleton.py && make -C port/vita`.

## Test isolation when callees get decompiled (learned merging w1-w7 and chat2)
- If your tests stub an ORIGINAL callee (w3lib Stubs, patched addresses), your C must call the original in the test
  image even after another module decompiles that callee, or the merged test runs the other C on your fake data.
  Do as w3/w6 do: thunks named `<tag>o_NAME` (globl) plus a weak plain `NAME` alias for others, and a generated
  `<tag>_test_redirect.h` (`#ifdef DECOMP_TEST #define NAME <tag>o_NAME`) included first by your module header.
  See tests/w6_thunks.py. A cdecl original needs only `<tag>o_NAME = 0xADDR;` in your globals .ld.
- Never give one global two names/addresses across .ld files; grep src/test/*.ld before adding one.
- Declaration comments must not look like definition headers: use `/* ADDR (note) */`, not `/* ADDR: Name */`.
- Float constants under -fexcess-precision=standard: `(1.0f/360)`, `(M_PI/360.0)`, `(1/M_PI)` fold at long-double
  precision and no longer equal the original's float/double constant. Cast the folded value: `(float)(1.0f/360)`.
- Before adding any name to a .ld file, grep every src/test/*.ld for it (tools/ld_clash.py): a second definition of a
  name is silently ignored, and your test then reads someone else's address.
- Register arguments: when you call an original that takes arguments in registers, declare ALL of them (disassemble the
  call sites: `tools/disasm.py`); a C prototype with fewer arguments links fine and reads garbage on the Vita.
