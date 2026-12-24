# The difftest suite in strict mode (p4, round 10)

`DIFFTEST_STRICT=1` (tools/difftest.py) makes it an error when a call stops at the instruction or time limit (50M
instructions / 5 s by default; `Machine.limit` raises it for one case) instead of returning. Without it, unicorn stops
silently, and two runs cut off at the same place compare as equal. The c2lib harness treats a run that does not return
as a fault. Without strict, up to a quarter of a function's cases may fault in the original and get skipped as
"bad setup"; in strict mode an original that hits the limit counts as a failure. w9util's setup calls are checked too.
`DIFFTEST_STATS=file` appends the longest call of each function, in seconds of emulation, for each file.

Run: `cd tools && DIFFTEST_STRICT=1 DIFFTEST_JOBS=1 DIFFTEST_STATS=/home/claude/strict_stats.tsv PYTHONPATH=../tests python3 difftest.py`
(the whole suite, one file at a time: several hours).

## Tests that hit the limit

| test | function | cause | fix |
|---|---|---|---|
| test_cl_tent_w27.py | CL_ParsePings (0319A0) | harness: some cases cut the message short. Past the end, the original's MSG_ReadBit returns 1 (and sets msg_badread), so the `while (MSG_ReadBits(1))` loop never ends on either side; both runs stopped at the limit and compared equal | the message is never cut short (the real game never hands the parser a truncated packet). Passes strict |
