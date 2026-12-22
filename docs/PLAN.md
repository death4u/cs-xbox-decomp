# Counter-Strike (Xbox) decompilation for the PS Vita

Goal: readable C source for the Xbox `default.xbe` (built 2003-10-22, XDK 5659) that compiles natively for the Vita
(and a host build for testing), with a native Vita platform layer in place of the Xbox libraries. Target: 30+ fps on
de_aztec with bots on hardware.

## Inputs
- `ref/cs_image.bin`: the loaded XBE image (file offset = VA - 0xFFF8; header at 0x10000; kernel thunks at 0x3210C0
  still ordinals). Sections: `docs/xbe_sections.json`. Kernel imports: `docs/kernel_imports.tsv` (145).
- Game data (maps .SXWad, media) stays on the user's PC: `Downloads/Counter-Strike (USA) (En,Fr,Es,It,Ko)/`.
- Reference sources (names, structures, behaviour; not copied in): Half-Life SDK (client/server game code), ReGameDLL
  (CS 1.6 game logic, function-by-function), Xash3D FWGS (GoldSrc engine behaviour), Cxbx-Reloaded (kernel ordinals).

## Image map
| range | what |
|---|---|
| .text 0x012000-0x240220 | game: engine, client, server/game DLL, statically linked CRT |
| D3DX, D3D, XGRPH | Direct3D 8 (LTCG, parts inlined into game code), D3DX, XGraphics |
| DSOUND, XACTENG | DirectSound, XACT |
| XNET, XONLINE | network, Xbox Live |
| XMV, WMADEC | movies, WMA music |
| XPP | controllers |

## Method
1. Ghidra database of the image (`tools/ghidra_import.sh`, `ghidra/scripts/SeedFunctions.java`), function
   inventory and reference decompilation (`ghidra/scripts/ExportDecomp.java` -> `ghidra/export/`).
2. Module map: which functions are engine / client / server / CRT / Xbox library, named from the reference sources.
3. Decompile game code module by module into `src/`, real types and names. Each function is checked against the
   original with `tools/difftest.py`: the original runs in Unicorn (x86-32) on the image, the decompiled C is built
   with `gcc -m32 -ffreestanding` and linked flat into the same address space, both get the same inputs, outputs and
   memory writes are compared.
4. Platform layer in `src/platform/`: files, threads, timing, memory, input, audio (XACT/DirectSound replaced by a
   mixer), graphics (the D3D8 calls the game makes, implemented on GXM; host build on OpenGL for testing).
5. Order: math/BSP/collision -> world and model rendering -> particles/effects -> client -> server/bots -> front end
   (UIX) -> sound.

## Backups
The work lives in a git repo. It is pushed to GitHub (private) after every change, and a bundle is copied to the
kept output folder - the cloud workspace can be replaced at any time.
