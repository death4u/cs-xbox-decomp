#!/usr/bin/env python3
"""real_maps.py (p4): the real-data load-path difftests (original vs C) on every map of the disc, one process at a
time (the CPU is shared): for each map, each test file runs as `REALMAP=<map> difftest.py <file>` with instruction
counts on (DIFFTEST_INSCOUNT=1). Logs go to /home/claude/real_maps/<map>.log (outside the repo); a summary
table (markdown) is printed at the end.
    python3 tools/real_maps.py [map ...] [--files test_a.py,test_b.py]
Needs the disc in /home/claude/disc (never committed)."""
import os, sys, subprocess, time, re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DISC = '/home/claude/disc'
OUT = '/home/claude/real_maps'
FILES = ['test_sxwad_real_p4.py', 'test_model_real_p4.py', 'test_brushtex_real_p4.py', 'test_load_real_p4.py', 'test_xpr_real_p4.py', 'test_nav_real_p3.py', 'test_lightcache_real_p4.py', 'test_hullcheck_real_p4.py']
def maps():
    return sorted(f[:-6] for f in os.listdir(DISC) if f.endswith('.SXWad') and f[:3] in ('cs_', 'de_'))
def main():
    args = sys.argv[1:]; files = FILES
    if '--files' in args:
        i = args.index('--files'); files = args[i + 1].split(','); del args[i:i + 2]
    todo = args or maps(); os.makedirs(OUT, exist_ok=True); rc = 0
    for m in todo:
        log = open(os.path.join(OUT, m + '.log'), 'a'); t0 = time.time()
        for f in files:
            env = dict(os.environ, REALMAP=m, DIFFTEST_INSCOUNT='1', PYTHONPATH=ROOT + '/tests')
            t1 = time.time()
            p = subprocess.run([sys.executable, '-B', 'difftest.py', f], cwd=ROOT + '/tools', env=env, capture_output=True, text=True)
            out = p.stdout + p.stderr
            log.write('== %s %s rc=%d %.0fs\n%s' % (m, f, p.returncode, time.time() - t1, out)); log.flush()
            bad = [l for l in out.splitlines() if 'MISMATCH' in l or 'ERROR' in l or 'Traceback' in l or 'FAIL' in l]
            rc |= p.returncode
            print('%-14s %-24s rc=%d %4.0fs %s' % (m, f, p.returncode, time.time() - t1, ('; '.join(bad))[:300]), flush=True)
        print('%-14s done in %.0fs' % (m, time.time() - t0), flush=True)
    sys.exit(1 if rc else 0)
if __name__ == '__main__': main()
