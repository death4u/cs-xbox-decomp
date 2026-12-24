# The difftest suite in strict mode (p4, round 10)

`DIFFTEST_STRICT=1` (tools/difftest.py) makes it an error when a call stops at the instruction or time limit (50M
instructions / 5 s by default; `Machine.limit` raises it for one case) instead of returning. Without it, unicorn stops
silently, and two runs cut off at the same place compare as equal. The c2lib harness was already strict: a run that does not
return is a fault. If it is the original's, the case counts as a bad setup and is skipped, never compared; more than a
quarter of such cases fail the test. If it is the C's, the case is a mismatch. So c2lib cases cannot pass falsely, and
strict mode leaves them as they are. (The first strict run briefly counted the original's runs that did not return as
failures. That made test_filecache_containers_c21's CacheTree_InsertAt and CacheTree_InsertNode fail: their random
trees sometimes send the original's rebalancing into a loop, and those cases were skipped as bad setup, correctly.)
w9util's setup calls are checked too.
`DIFFTEST_STATS=file` appends the longest call of each function, in seconds of emulation, for each file.

Run: `cd tools && DIFFTEST_STRICT=1 DIFFTEST_JOBS=1 DIFFTEST_STATS=/home/claude/strict_stats.tsv PYTHONPATH=../tests python3 difftest.py`
(the whole suite, one file at a time: several hours).

## Tests that hit the limit

| test | function | cause | fix |
|---|---|---|---|
| test_cl_tent_w27.py | CL_ParsePings (0319A0) | harness: some cases cut the message short. Past the end, the original's MSG_ReadBit returns 1 (and sets msg_badread), so the `while (MSG_ReadBits(1))` loop never ends on either side; both runs stopped at the limit and compared equal | the message is never cut short (the real game never hands the parser a truncated packet). Passes strict |
| test_host_w32.py | Host_EndGame, Host_Error | not a limit: the test's longjmp stub ends the run with emu_stop on purpose | difftest records a stub's emu_stop (`Uc.emu_stop` wrapped), so strict mode tells it apart from the limit. Passes strict (34 functions) |
