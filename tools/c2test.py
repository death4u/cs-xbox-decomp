#!/usr/bin/env python3
"""c2test.py [-v|-vv] [-n N] [FILE or function-name ...]: run the chat2 tests (tests/test_*_c2*.py) with coverage and details.
-v shows invalid cases and the instructions of the original that no case executed."""
import sys, os, time, importlib.util
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT + '/tests', ROOT + '/tools']; os.chdir(ROOT)
if not os.path.exists(ROOT + '/build/OK'): sys.exit('the last tools/build_test.sh failed: the test image is stale')
import c2lib
def main():
    a = sys.argv[1:]; v = 0; n = None; pat = []
    while a:
        x = a.pop(0)
        if x in ('-v', '-vv'): v = len(x) - 1
        elif x == '-n': n = int(a.pop(0))
        else: pat.append(os.path.basename(x))
    fs = sorted(f for f in os.listdir(ROOT + '/tests') if f.startswith('test_') and '_c2' in f and f.endswith('.py'))
    sel = [f for f in fs if f in pat]; names = [p for p in pat if p not in fs]; tot = ok = 0; t0 = time.time()
    for f in (sel or fs):
        sp = importlib.util.spec_from_file_location(f[:-3], ROOT + '/tests/' + f); mod = importlib.util.module_from_spec(sp)
        try: sp.loader.exec_module(mod)
        except Exception as e: tot += 1; print('%s does not load: %s: %s  BAD' % (f, type(e).__name__, e)); continue
        for c in mod.CASES:
            if names and not any(x == c['new'] or x.upper() == '%06X' % c['orig'] for x in names): continue
            if sys.stdout.isatty() or v: print('%06X %s' % (c['orig'], c['new']))
            try: b = c2lib.run(c, n, v)
            except Exception as e:
                if v: raise
                b = 1; print('  %s: %s' % (type(e).__name__, e))
            tot += 1; ok += not b
            print('%06X %-44s %s  cov %3.0f%%%s' % (c['orig'], c['new'], 'ok ' if not b else 'BAD', c.get('cov', 0), '  invalid %d' % c['invalid'] if c.get('invalid') else ''))
    print('%d of %d ok (%.0f s)' % (ok, tot, time.time() - t0)); sys.exit(ok != tot)
if __name__ == '__main__': main()
