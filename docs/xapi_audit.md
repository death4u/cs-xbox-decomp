# XAPI / kernel / CRT audit (p3, round 17)

The system layer the game links against (`src/platform/vita/xapi_*.c`, `src/platform/vita/crt/*`), checked
against what the original Xbox functions do **and what the game actually relies on** (its callers in the
decompiled C, image addresses from `tools/disasm.py`). Ranked by impact. Input (`xapi_input.c`) is in
docs/xinput.md, D3D in docs/d3d_side_effects.md.

Host test: `tests/host/run_xapi_file.sh` (sceIo on POSIX; `XAPI_FILE_SRC=<old xapi_file.c>` runs it against
another version — the pre-round-17 file fails all 5 checks, the new one passes).

## Fixed this round

| # | function | Xbox behaviour | ours (before) | fix |
|---|---|---|---|---|
| 1 | startup `srand(g_StartTSC)` (startup_w8.c, Vita branch) | seeded from RDTSC at start: different `rand()` stream every boot | `tsc = 0` → every boot drew the *same* `rand()` numbers (any `rand()` user: menus, sounds, anything not on the engine's `idum`/`RandomLong`) | seed from `sceRtcGetCurrentTick` (µs) |
| 2 | `WriteFile` with OVERLAPPED | writes at `Offset/OffsetHigh`; completion sets `Internal` (status) and `InternalHigh` (bytes); signals `hEvent` | ignored the OVERLAPPED: wrote at the file pointer, never set `InternalHigh` → `GetOverlappedResult` reported 0 bytes | `sceIoPwrite` at the offset, status + byte count + event like `ReadFile` |
| 3 | `CreateFileA` last error | 183 `ERROR_ALREADY_EXISTS` after OPEN_ALWAYS/CREATE_ALWAYS on an existing file, 80 for CREATE_NEW on one, 2/3 file/path not found, else 0 | `last_error` untouched (stale value from an earlier call) | stat first, set the Win32 codes |
| 4 | `XMemAlloc` physical alignment | attribute bits 24–27 = n → alignment `2^(n+1)` (0 → 4 KB) | `1 << n` for n ≥ 12 — half the asked alignment (0xBC800000-style attrs asked 8 KB, got 4 KB) | `n == 0 ? 4096 : 2u << n`, min 256 for the GPU heap |

Impact of #2: the game's `CopyFileOverlapped` (copy_files_c2.c, 0BD0C0) first `SetFilePointerEx(aligned)` +
`SetEndOfFile`, then writes overlapped at its own offsets. With the old `WriteFile` every write landed *after*
the pre-sized end, the "0 bytes written" result never advanced the write offset, and the final truncate
left a file of zeros. Latent today (the Z: cache copy of the disc goes through the SXWad path, verified
byte-identical in round 17: e.g. `ct_buymenuroot.xpr` SAME), but any `CopyFileOverlapped` /
`CopyDirectoryFiles` user (profile/save copies) produced garbage. The host test replays that exact loop.

## 1. Timing

| function | Xbox | ours | verdict |
|---|---|---|---|
| `QueryPerformanceFrequency` | 733 333 333 (CPU clock) | 1 000 000 (`sceKernelGetProcessTimeWide`, µs) | OK: `Sys_Init` (sys_init_w8.c) shifts the counter right until freq ≤ 2 MHz → our shift is 0, resolution 1 µs (Xbox ends at ~1.4 MHz) |
| `QueryPerformanceCounter` | RDTSC | process time µs, 64-bit | OK. `Sys_FloatTime` (sys_dll_c2.c) uses the unsigned 32-bit delta of `counter >> shift` — wrap-safe (2^32 µs = 71 min, delta handled) |
| `CStopwatch` (xbox_util_c2.c, static ctors) | QPC ticks × float `secondsPerTick` from QPF | same, 1e-6 | OK |
| `GetTickCount` | ms since boot | ms since process start | OK: only deltas are used |
| `KeQuerySystemTime` / `time()` / `GetSystemTime` | 100 ns since 1601 / RTC | RTC | OK. `idum` seeded with `time(0)` |
| `Sleep` / `SleepEx` | ms, ≥ 1 quantum | `sceKernelDelayThread(ms*1000)`; `Sleep(0)` = 100 µs delay (a yield) | OK |

Game speed and physics do not depend on the counter's frequency anywhere: every user divides by QPF.

## 2. Threads and sync

| function | Xbox | ours | verdict |
|---|---|---|---|
| `CreateThread` | handle, `CREATE_SUSPENDED`, priority via `SetThreadPriority` | UID handle, cores 1\|2 (core 0 = main), `plat_cpu_register` | OK (3 cores used: docs/threads.md) |
| `SetThreadPriority` | −15..15 | `160 − prio*16`, clamped 64..191 | OK |
| events (`CreateEvent`, `Set/Reset/PulseEvent`) | manual: stays set; auto: one waiter, then reset | event flags; auto = `WAITCLEAR_PAT` | OK |
| `WaitForSingleObject` / `Multiple` | `WAIT_OBJECT_0+i`, `WAIT_TIMEOUT` 0x102, `INFINITE` | same codes; 0 → poll; thread handles wait for exit | OK. `WAIT_ABANDONED` N/A (game creates no mutants) |
| critical sections | recursive; `OwningThread`, `RecursionCount` | recursive LwMutex | OK: game never reads the CS fields |
| `Interlocked*` | lock-prefixed | compiler atomics | OK (no game users outside our layer) |

## 3. Files

| function | Xbox | ours | verdict |
|---|---|---|---|
| `CreateFileA` | dispositions, sharing, `FILE_FLAG_NO_BUFFERING` (sector-aligned I/O), `OVERLAPPED` | dispositions mapped to `SCE_O_*`; sharing ignored; no alignment rule | fixed last error (#3). Sharing/alignment are restrictions only — the game obeys them, so ignoring them is safe |
| `ReadFile` overlapped | async; `ERROR_IO_PENDING` | synchronous `sceIoPread` at the offset, completes before return, event set | OK: the game handles immediate completion (`GetOverlappedResult` true at once) |
| `WriteFile` overlapped | as above | **fixed (#2)** | |
| `GetOverlappedResult` | bytes = `InternalHigh` | same | OK (now fed by WriteFile too) |
| `SetFilePointerEx` / `SetEndOfFile` | extend / truncate | `sceIoLseek` / `sceIoChstatByFd(SCE_CST_SIZE)` | OK (host-tested extend + truncate) |
| `GetFileSize`, `GetFileTime`/`SetFileTime` | | stat size; times via sceRtc + `sceIoChstatByFd` | OK (the copy loop sets only the creation time) |
| `FindFirstFile` / `GetLastError` | 2 `ERROR_FILE_NOT_FOUND` on no match | same | OK: the game only tests 997 and 2 |
| `XGetDiskSectorSize` | 0x800 on DVD | 0x800 | intentional: `g_bRunningFromDVD = 1` makes the game copy its cache files to Z: (= `ux0:data/csx/cache`, shared with the gxp cache; the game never wipes Z: root, gxp preload filters `*.gxp`) |
| save API (`XCreateSaveGame`, `XFindFirstSaveGame`, `XDeleteSaveGame`, …) | per-title dirs with `SaveMeta.xbx` (name) | `ux0:data/csx/save/<hash of name>/`, `savename.bin` holds the display name | OK: `XGAME_FIND_DATA` layout (wfd 0x140, dir 0x104, name WCHAR[128]) matches what profile_w51.c / xboxui_commands_c2.c read; display names round-trip |
| `XCalculateSignature*` | HMAC-SHA1 with the title key | 160-bit FNV-style hash | OK for us: only our own saves are ever verified; not Xbox-compatible (Xbox saves can't be imported — not a goal) |

## 4. Memory

| function | Xbox | ours | verdict |
|---|---|---|---|
| `XMemAlloc` attributes | bit 31 physical, bit 30 zero, 24–27 alignment | GPU heap for physical, zeroed if asked | **fixed alignment (#4)** |
| `MmAllocateContiguousMemory` / `XPhysicalAlloc` | contiguous, write-combined | `memalign` / GPU heap | OK: game uses `XPhysicalAlloc` only for movie packets (CPU-only) |
| `GlobalMemoryStatus` | 64 MB total | 64 / 32 MB | OK: result unused for budgets in the game C |

## 5. CRT (`src/platform/vita/crt/*`)

Already written against the image (addresses in the source): `lstrcpynA` 201FFF, `_itoa` 22D7ED (unsigned in
radix ≠ 10), `_atoi64` 22C9BB, `ctime` 22F9AE (32-bit time_t, NULL for negative), MSVC `_vsnprintf` 22CDC6
(−1 on overflow, no terminator when exactly full), `swprintf` on 16-bit wchar, stdio path mapping and
locking wrappers (crt_path.c). Spot-checked this round: no discrepancies.

## Open

- `ReadFile`/`WriteFile` are synchronous; a big overlapped read blocks the caller (the game's only users are
  the copy loop and the loading code, both on the loader thread).
- Sharing modes are not enforced; harmless while only the game opens its files.
