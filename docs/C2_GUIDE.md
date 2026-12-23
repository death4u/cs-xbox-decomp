# Guide for the game-DLL agents (chat2, 0x100000-0x1A0000)

Read docs/AGENT_BRIEF.md first (goal, tools show.py / disasm.py, reference sources); where this file differs, this file wins.
You are agent N; your worktree is /home/claude/csdecomp-c2-N on branch c2-N. Only touch files there. Never run anything in
another worktree, never push. Every 3-4 rounds take over the others' work: commit, `git merge chat2` into your branch, resolve, build, run your
tests, commit. (`git checkout --ours docs/progress.tsv` if it conflicts.) The agent whose sub-range contains an address decides its name, argument
order and return type; everybody else adapts their signature lines AND calls. Look in src/test/sigs_c2*.txt before naming a foreign function.
After a merge run
`python3 tools/sig_unify.py` (renames everything to the owner's names, takes the owner's types, lists argument orders you must change by hand)
and `python3 tools/field_clash.py` (fields declared differently: find out from the code which offset is right, do not just pick one). Do not edit another agent's files except to adapt names to the owner's.

## Files you write
| what | where |
|---|---|
| C source | `src/dlls/<module>_c2.c` (bots: `src/dlls/bot/<module>_c2.c`), named after the ReGameDLL file; private headers `<module>_c2.h` |
| class fields, virtuals | `src/dlls/fields_c2N.txt` |
| signatures of original functions | `src/test/sigs_c2N.txt` |
| addresses of globals | `src/test/globals_c2N.ld`: `PROVIDE(name = 0xADDR);` always PROVIDE, never a plain assignment |
| tests | `tests/test_<module>_c2N.py` |
Do not edit the shared `*_c2.txt/.ld/.h/.py` files without a digit; if you find a real bug in them, fix it minimally, in a
commit of its own, and say so in the report. Generated, never edited or committed: `src/test/thunks_c2.c`, `src/dlls/classes_c2.h`.

## One signature line per function (formats: top of tools/gen_c2.py)
`119250 BuyZoneIcon_Set v c eax:p:player` = address, C name, return type, who pops the stack (c caller, r callee), arguments
with the place where the original expects them (LTCG register or `s` = next stack slot).
Read the convention off the disassembly of the function AND a caller. The line gives you: the test's calling convention, a weak C
entry point (thunk) so your C can call functions nobody has decompiled yet, and e.stub(). Methods: `Class_Method`, `self` first.
`self` comes first also when it is on the stack and another argument in a register
(`123C00 CBasePlayer_DropPlayerItem v r s:p:self eax:s:pszItemName s:i:bForced`). Virtual methods are thiscall: `ecx:p:self`, stack arguments, `r`. Vector results: hidden result pointer (`s:o:result`), returned in eax.
A by-value Vector argument is 3 floats. Double arguments are type `d`.
Name every function as ReGameDLL/HLSDK does (docs/names_strings.tsv is a guess by strings and often wrong for the exact method;
docs/virtual_names_c2.tsv and docs/entities_c2.tsv come from the vtables and are reliable; "shared or folded" lists several users).
Folded identical functions: define once under a sensible name, list the others in the header comment.

## C style
`#include "cbase_c2.h"`: entvars_t, edict_t, globals, engine table (`g_engfuncs.pfnX`), WRITE_*, gmsg*, C library. Fields by name:
`player->m_iMenu`; add the ones you identify to fields_c2N.txt (`class CBasePlayer` then `  0x364 int m_iMenu`; docs/save_fields.tsv
has offsets straight from the image; use ReGameDLL's names). Unknown: `m_x3D2`-style names, never raw pointer arithmetic on
objects. Virtual calls: `V_CBaseEntity_IsPlayer(p)`; new slots with `virtual CLASS SLOT RET NAME TYPES`. This must be readable source for the Vita port: real names, real
control flow, no gotos copied from Ghidra, no FUN_xxx, no magic addresses (globals through GLOBAL()). Header comment per function:
`/* 119250: BuyZoneIcon_Set */`. Do not define functions outside your sub-range, even tiny ones; give them a signature line instead.
strcmp/strlen/strcpy were inlined by the compiler: use strcmp_, strlen_, strcpy_, FStrEq. __ftol2 is a plain (int) cast. The stack
cookie (call 239001) is dropped. SEH prologues (fs:[0]) are dropped. Uninlined Vector operators are written out.
The test build rounds like C on the x87 says (-fexcess-precision=standard, tools/fconst.pl): expressions are evaluated at 80 bits, every
assignment to `float`, cast and constant rounds to its type.
Float math: `xreal` for intermediates that stay on the x87 stack, `float` where the original stores to memory.

## Tests (tests/c2lib.py, examples tests/test_player_c2.py, tests/test_sound_c2.py)
`def _setup(e): ... return [args]` builds the state with e.player(), e.ent('Class', field=...), e.set(obj, 'Class', field=v),
e.set(e.pev(obj), 'entvars_t', ...), e.gamerules(), e.string('name') (string_t), e.cstr('x'), e.wi/e.f(addr, ...), e.cvar(name=1.0),
random numbers from e.r only. Compared automatically: return value, ALL memory either side writes, and the ordered log of engine
calls, stubs and fake virtuals. e.stub('Name', ret, fn) replaces a callee on both sides; prefer letting small callees run for real and
stub big ones. Out-parameters are filled by fn(e, args) (use e.u.mem_write for stack addresses).
e.engine('TraceLine', fn=...), e.virtual(obj, 'CBaseEntity', 'IsPlayer', 1).
Build and run: `./tools/build_test.sh && python3 tools/c2test.py -v test_x_c2N.py` (or a function name). -v lists the original's
instructions that no case executed.
Rules:
- Aim for 100 % coverage; 70 % is the floor. Lower mincov only with the reason in `note=`, never just to pass.
- A test that passes proves nothing if the inputs never vary: make every condition go both ways, including exact equality on
  float compares, NULLs, both teams, dead/alive.
- Never loosen tol/atol, use e.ignore or drop cases to hide a mismatch you have not explained. A mismatch means the C is wrong until shown
  otherwise. If you cannot make a function match, leave it out and list it in the report.
- "original faults" cases mean the setup is unrealistic: fix the setup.
- `/* ADDR: Name (untested: reason) */` only for what really cannot run; keep it rare and list each in the report.

## Pace
Work through your sub-range in address order, callees first where practical, 5-15 functions per edit/build/test round (that is much
faster than one by one). Big functions count too: do not skip them, only defer them to the end of a round. Commit every round:
`git add -A && git -c user.name=agent -c user.email=agent@local commit -qm "c2-N: ..."`. The machine has 2 cores shared by 4 agents: keep n=200 or less, run only
your own test files, and do not print large outputs. Keep going until your context is nearly used up; do not stop early to ask. Final report
(short): functions done (count, address range), left out or untested with reasons, bugs in shared files, next address to continue from.

## Round 2 (0x0D0000-0x100000 and 0x190000-0x1FE800: front end, client DLL)
- master and chat2 share this tree now. `git grep "/\* ADDR:"` before starting any address; weapons 0x1BD000-0x1CC350, HUD weapon selection
  0x1ABF30-0x1AC6E0, player movement 0x1A1040-0x1A5B20, 0x1B7B20-0x1B7BA0, 0x1B7140 and SXWad 0x1FB9F0-0x1FD9E0 are done (tests in the main chat's
  own style, sources without the _c2 suffix).
- Read the last sections of docs/AGENT_BRIEF.md: library calls (0x1FE800+ = XAPI/CRT: call by native name, src/platform/xapi/xapi.h,
  docs/xapi_names.tsv; never decompile), test isolation (automatic for *_c2 files: NAME is redirected to the original through c2o_NAME when the main
  chat has decompiled it; so a function of yours must never have the name of a function in a non-_c2 file: the build then reports a multiple
  definition; pick a distinct name).
- .ld files: only `PROVIDE(NAME = 0xADDR);`, one per line, one name per address, one address per name. `git grep 0xADDR -- 'src/test/*.ld'` first.
- Never cast a va_list to void *; use VA_AS_PTR(ap) from src/dlls/filesystem/fs_base_c2.h.
- Folders: src/ui (front end, VGUI), src/cl_dll (client DLL). Existing headers to build on: src/ui/*_c2.h (VGUI Panel, Label ... with vtables),
  src/cl_dll/cl_dll_c2.h, studio_c2.h, hl_weapons, input; tests/ui21lib.py (VGUI objects), tests/clc23.py (fake client engine).
- What the project knows about the front end is in the project doc claude/xbox-frontend.md (Projects tool, project_read), also
  claude/xbox-controls-buymenu.md.
- Entries that turn out to be tails or catch blocks go into docs/fragments_c2.tsv with the evidence, after checking they are covered.
- Float code needs n >= 100 cases: 1A9780 passed with n=20 and failed at case 59 (a sum kept on the x87 stack was rounded). Try every float function
  once with `c2test.py -n 300 NAME` before you call it done.

## Round 3 (engine, 0x090000-0x0D0000)
- GoldSrc engine code; reference: /home/claude/tools/xash3d/engine (server, client, common; it is a rewrite: names and logic help, details differ),
  Quake's public names, hlsdk/engine and hlsdk/common headers. The binary decides. Names: GoldSrc/Quake style (SV_SpawnServer, Netchan_Transmit,
  MSG_WriteByte, Info_SetValueForStarKey), plain C, no classes.
- New sources go to src/engine/<file>_c2.c with headers src/engine/<file>_c2.h. The main chat's engine modules are src/engine/*_w*.c with
  headers model_w10.h (model_t, cache), sv_world_w1.h, sv_game_w6.h, cl_w11.h, cl_w15.h, w14.h (cvar, cmd, sizebuf, net), engine_w4.h: REUSE their
  types and global names (`git grep -n "0xADDR" -- 'src/test/*.ld'` for every global; `git grep -nw NAME -- src`); do not edit those files. Put
  shared structures (server_t sv, server_static_t svs, client_t, netchan_t, sizebuf_t) into one header src/engine/server_c2.h /
  netchan_c2.h that builds on theirs; the agent whose range uses a structure most defines it, the others take it over (look at the other branches).
- Names must not collide with the game or client DLL (same GoldSrc names exist on both sides): `python3 tools/ld_clash.py` must stay
  silent except for atoi/atol/out. Prefix the engine's one with `eng_` or `SV_`/`CL_` if needed.
- `python3 tools/c2test.py` with c2lib works for engine code as well: e.stub / e.stub_addr for callees, e.fn for function pointers; no player/entity
  helpers needed. Engine functions are called directly, not through g_engfuncs.
- xreal (int) casts: use Q_ftol from engine_w4.h semantics only if a value can exceed the int range.
- 64-bit or double members of structures: int64_a4 / double_a4 where the original aligns to 4 (tools/layout_check.py). Always `signed char` when negative
  values matter. ARM check for your branch: /home/claude/armcheck.sh /home/claude/csdecomp-c2-N (slow; once at the end).
- Every rule above about tests holds: vary all inputs, >= 100 cases for float code, coverage >= 70 % (aim for 100), original bugs kept and marked "sic".
