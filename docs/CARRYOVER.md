# What the lost recompile (xita-cs, Nov-Dec 2026) taught, and where it goes in the decompilation

The recompile's source is gone, but its findings are in the project docs (claude/xita-*.md). This is what carries over.

## Scope
- Game code is .text 0x12000-0x1FE800 (6,624 functions, ~1.7 MB) without the XACT engine linked at 0x103800-0x107900.
  0x1FE800-0x240220 is XAPI + the C runtime + libm (statically linked): the platform layer replaces it, no
  decompilation. docs/kernel_callers.tsv lists every function there that calls the kernel (227): they name themselves
  by what they call (1FE8E5 CreateFile, 1FED71 ReadFile, 1FEE5E WriteFile, 1FF2F2 CloseHandle, 200487 GetTickCount,
  200AA0 SleepEx, 202F3A XMemFree, 200D7F thread creation, 1FC970/1FC4F0/1FC6B0 the game's file reads).
- 0x012000-0x01DB50 holds STL instantiations, DetailTexture.cpp, NewWater.cpp (Xbox D3D water), the profile save,
  sequence.c and the client callbacks (w4's report).

## Start-up
- Entry 0x202C3C (XAPI) -> thread 0x202BC8 -> CRT init 0x206F40, 0x203943, 0x206EB3, 0x206E5B (TLS, heap, static
  constructors) -> game main 0x0BF470 (main(0,0,0)). The platform calls main directly; the static-constructor table
  (__xc_a..__xc_z) has to be turned into a list of decompiled constructor calls.

## Data and files (platform)
- Disc layout on the Vita: same as the recompile used, so the user's installed data keeps working:
  `ux0:data/xita-cs/disc/` = the extracted disc (D:\). Saves T:\ / U:\ -> `ux0:data/csx/save/`. Log `ux0:data/csx/log.txt`.
- Formats: maps in .SXWad (zlib entries; header <4I>, entries <4I> + padded name); BSP v30 without miptex pixels;
  textures in media/textures/<map>.xpr (XPR1, DXT1/DXT5, not swizzled); sounds in XACT .xwb/.xsb (XACT1 v11).
  The game reads all of these itself (its SXWad reader is at 0x1FCAB0); the platform only maps paths.

## Input (platform, XInputGetState / XPP at 0x318200)
- Xbox layout (rule: Xbox layout, no touch). Default config RStickRBut: left stick move, right stick look,
  LT +duck, RT +attack, A +jump, B +attack2, X +use, Y cycle_weapon, White drop, Black cycle_grenade,
  L3 +buymenu, R3 +fastlook, D-pad radio, Start menu, Back +showscores.
- Vita mapping (user, 2026-12-22): **holding Circle opens the buy menu** (L3's job; a tap stays B = +attack2).
  R3 (+fastlook), White (drop) and Black (cycle_grenade) are not needed: left unmapped.
- Look curve, aim assist and the buy menu are game code (0x19E160-0x19E652, 0x0CD470...): decompiled, not rewritten.

## Renderer (platform: the game's D3D8 calls -> GXM)
- Lessons: GXM depth surface D32F+S8 must not be force-loaded zeroed (mask 0 discards everything on hardware;
  Vita3K hides it); vitashark's compiler reads *size as the source length (set size = strlen(src)); per-program
  shader caches; one GPU thread is enough once there is no push-buffer translation.
- Design the decompiled renderer for these from the start (the recompile only got there late):
  - world geometry built once per map in GPU memory (the Xbox records the whole map in one push buffer, ~517 draws);
  - studio models skinned on the GPU (the Xbox already uses vertex programs with bone constants: 194E80/196240);
  - particles batched by state with an overlap-safe reorder (additive particles commute), light lookups cached
    per 16-unit cell with light styles checked every 8th frame;
  - DrawVerticesUP surface chains (015BC0) written straight into a vertex ring.
- Lightmaps: the shipped .xpr lightmap pages are darker than the BSP light data in places (black patches at the aztec
  CT spawn); the recompile re-encoded every face from surf->samples (DXT5: rgb normalised to the brightest channel,
  alpha = brightness). Do the same at map load.
- Per-frame waste found in the original: 0BEB70 rebuilds a gamma ramp and a 64x64 lookup texture every frame
  (512 pow calls + swizzle) though its inputs rarely change: only when they change.

## Threads (later, measured)
- Server frame (Host_ServerFrame 0x0A1D20) alongside the client render on core 1, joined at the next host frame
  (Halo's tick thread). Needed: per-thread copies of the globals listed in claude/xita-port.md (Cmd tokenizer, MSG
  read/write, va(), net_message, box hull, pmove pointer, com_token ...), locks on the zone allocator and loopback.
- Particle system updates on a worker, started early at the client view (0x04EF00) and joined at the particle frame.
- Sound update (1045B0) runs ~5 times a frame (S_ExtraUpdate); its cost was ~4-7% of the game thread.

## Sound (platform)
- The game's sound is XACT wave/sound banks over DirectSound: the platform implements the ~20 XACT entry points the
  game calls (claude/xita-port-n11.md lists them) on a mixer thread to sceAudioOut, with Xbox ADPCM decoding.
