# Counter-Strike (Xbox) decompilation

A decompilation of **Counter-Strike for the original Xbox** (`default.xbe`, built 2003-10-22 with XDK 5659) into
readable C. Every decompiled function is checked against the original machine code by running both side by side in
an x86 emulator with the same inputs and comparing the results.

## Status

The decompilation is complete:

| | |
|---|---|
| Game functions decompiled | 6,566 of 6,624; the other 58 are recorded pieces of decompiled functions (tails, labels, SEH funclets) |
| Stubs left | 0 |
| Strict difftest suite | 348 test files, 7,470 functions, **0 mismatches** |

"Game code" means the engine, client, server/game DLL and bots in `.text` up to the statically linked XAPI/CRT. The
Xbox libraries (Direct3D 8, D3DX, DirectSound, XACT, XNet/XOnline, XMV, WMA, XPP) are not decompiled; the game code
calls them through the interfaces they define.

## What is not here

**No game data and no Microsoft or Valve binaries are in this repository.** You need your own copy of the game:

- `ref/cs_image.bin`: the loaded image of the game's `default.xbe` (file offset = virtual address − 0xFFF8; the XBE
  header sits at 0x10000). The difftest harness runs the original functions from it. It is gitignored.
- The game's maps and media (`*.SXWad`, `Media/`) are only needed by the tests that load real maps.

## Layout

| Path | What |
|---|---|
| `src/engine/` | the GoldSrc-derived engine: BSP, collision, rendering, sound, network, file system, console |
| `src/cl_dll/` | client: HUD, prediction, events, temp entities, particles |
| `src/dlls/` | server / game DLL: entities, weapons, game rules, player |
| `src/pm_shared/` | player movement shared by client and server |
| `src/ui/` | the Xbox front end (UIX) |
| `src/xfile/` | the Xbox file layer, `.SXWad` archives |
| `src/common/` | shared headers and maths |
| `src/platform/` | the small host-side XAPI shims and headers the test build links against |
| `src/test/` | linker scripts and glue for the flat test image |
| `tests/` | the difftest cases (`test_*.py`), one file per module |
| `tools/` | difftest harness, generators, prototype / name / layout checkers, progress report, Ghidra helpers |
| `ghidra/` | Ghidra scripts, seeds and the function inventory (`ghidra/export/functions.tsv`) |
| `docs/` | method, guides, audits and the tables used by the tools (names, prototypes, fragments, progress) |

File names carry the work round that produced them (`_w*`, `_c2*`, `_p*`); function headers are
`/* ADDRESS: Name ... */` with the original address.

## How it is checked

`tools/difftest.py` loads `ref/cs_image.bin` into [Unicorn](https://www.unicorn-engine.org/) (x86-32). The decompiled
sources are built with `gcc -m32 -ffreestanding` into one flat image at 0x10000000 (`build/decomp.elf`) and mapped
into the same address space. Each test case calls the original function and its C counterpart with the same
arguments and memory, intercepts the same callees, and compares return values, outputs and memory writes. Strict mode
(the default) also fails any call that stops at the instruction or time limit, so two runs that are cut off at the
same point can't compare as equal. Details: `docs/strict_suite.md`, `docs/C2_GUIDE.md`.

## Building and running the tests

Requirements: Linux, `gcc` with 32-bit support (`gcc-multilib`), GNU `ld`, Python 3 with `unicorn` and `capstone`,
and your own `ref/cs_image.bin`.

```sh
sh tools/build_test.sh                     # generates the game-DLL glue (tools/gen_c2.py) and builds build/decomp.elf
python3 tools/difftest.py test_mathlib.py     # one test file (names are files in tests/)
DIFFTEST_JOBS=1 python3 tools/difftest.py      # the whole suite, one file per process (several hours)
python3 tools/progress.py                  # decompiled vs. total game functions
python3 tools/proto_check.py               # prototypes against definitions
```

## Method

1. A Ghidra database of the image (`tools/ghidra_import.sh`, `ghidra/scripts/`) gives the function inventory and a
   reference decompilation.
2. Functions are mapped to modules (engine, client, server, CRT, Xbox libraries) and named from public references.
3. Game code is decompiled module by module into `src/` with real types and names, and each function gets a difftest
   case before it counts as done.

Names, structures and behaviour were cross-checked against public references: the Half-Life SDK, ReGameDLL (CS 1.6
game logic), Xash3D FWGS (GoldSrc engine behaviour) and Cxbx-Reloaded (Xbox kernel ordinals). No code was copied from
them.

## Legal

This is an unofficial, non-commercial research project, not affiliated with or endorsed by Valve or Microsoft.
Counter-Strike is a trademark of Valve Corporation; Xbox is a trademark of Microsoft. The repository contains no
game assets or original binaries; you need a legally owned copy of the game to use it.
