# The difftest suite in strict mode (p4, round 10)

**Strict mode is now the default** (tools/difftest.py; `DIFFTEST_STRICT=0` turns it off, for comparison only). The whole
suite has been run strict (333 files, one file per process; the run was interrupted after test_xbox_util_c24 and
finished from test_postfx_c24 on): no call of any test stops at the limit any more. With strict the default, the
wall-clock timeout per call went from 5 s to 30 s: 50M instructions take about a second in unicorn, so the instruction
count is the real limit and the timeout is only a backstop that a loaded machine (shared CPUs) cannot trip by accident.
The error now says which limit stopped the call (`instruction (50000000)` or `time (30.2 s)`). w9util's setup calls
follow the same default. test_load_real_p4 / test_model_real_p4 restore difftest's default limit after their long
case instead of writing 5 s back.

Strict mode makes it an error when a call stops at the instruction or time limit (50M
instructions / 30 s by default; `Machine.limit` raises it for one case) instead of returning. Without it, unicorn stops
silently, and two runs cut off at the same place compare as equal. The c2lib harness was already strict: a run that does not
return is a fault. If it is the original's, the case counts as a bad setup and is skipped, never compared; more than a
quarter of such cases fail the test. If it is the C's, the case is a mismatch. So c2lib cases cannot pass falsely, and
strict mode leaves them as they are. (The first strict run briefly counted the original's runs that did not return as
failures. That made test_filecache_containers_c21's CacheTree_InsertAt and CacheTree_InsertNode fail: their random
trees sometimes send the original's rebalancing into a loop, and those cases were skipped as bad setup, correctly.)
w9util's setup calls are checked too.
`DIFFTEST_STATS=file` appends the longest call of each function, in seconds of emulation, for each file.

Run: `cd tools && DIFFTEST_JOBS=1 DIFFTEST_STATS=/home/claude/strict_stats.tsv PYTHONPATH=../tests python3 difftest.py`
(the whole suite, one file at a time: several hours).

## Tests that hit the limit

| test | function | cause | fix |
|---|---|---|---|
| test_cl_tent_w27.py | CL_ParsePings (0319A0) | harness: some cases cut the message short. Past the end, the original's MSG_ReadBit returns 1 (and sets msg_badread), so the `while (MSG_ReadBits(1))` loop never ends on either side; both runs stopped at the limit and compared equal | the message is never cut short (the real game never hands the parser a truncated packet). Passes strict |
| test_host_w32.py | Host_EndGame, Host_Error | not a limit: the test's longjmp stub ends the run with emu_stop on purpose | difftest records a stub's emu_stop (`Uc.emu_stop` wrapped), so strict mode tells it apart from the limit. Passes strict (34 functions) |
| test_postfx_c24.py | PostEffect_RestoreStates | not a limit: found when the suite run reached it (the test also failed to load outside the repo root: it opened `src/test/sigs_*.txt` relative to the cwd; now relative to the repo). A real C bug: D3DRS_LINEWIDTH passed the float value converted to int to SetRenderState_LineWidth, whose prototype (like every other caller's) takes the float's bits as an int: 49 of 300 cases mismatched | passes the bits (src/engine/postfx_c2.c). Passes strict (15 functions) |

Longest calls (DIFFTEST_STATS, /home/claude/strict_stats.tsv): GL_BuildLightmaps 17.4 s and Mod_LoadBrushModel 2.0 s
(both with their own raised limit), then COM_BinPrintf 1.15 s and CL_ParsePings 0.89 s; everything else under 1 s.
(The table's 1587 s for R_DrawCustomBeams was the container being suspended during a call; rerun: 0.004 s.)
