#!/usr/bin/env python3
"""real_maps_table.py (p4): the per-map table of docs/v3k_load_findings.md from tools/real_maps.py's logs
(/home/claude/real_maps/<map>.log). Instruction counts are original / C, in millions (M) or thousands (k)."""
import os, re, sys
LOGS = '/home/claude/real_maps'
def fmt(n):
    n = int(n)
    return '%.1fM' % (n / 1e6) if n >= 1e6 else '%.0fk' % (n / 1e3)
def main():
    rows = []
    for f in sorted(os.listdir(LOGS)):
        if not f.endswith('.log'): continue
        m = f[:-4]; txt = open(os.path.join(LOGS, f)).read()
        lines = [l for l in txt.splitlines() if re.match(r'test_\w+\.py\s+[0-9A-F]{6} -> ', l)]
        ok = [l for l in lines if ' ok (' in l]; bad = [l for l in lines if ' ok (' not in l]
        def ins(fn, label=None):
            for l in lines:
                if ('-> ' + fn + ' ') in l and (label is None or label in l):
                    g = re.search(r'insns orig (\d+) C (\d+)', l)
                    if g: return '%s / %s' % (fmt(g.group(1)), fmt(g.group(2)))
            return '-'
        nmdl = sum(1 for l in lines if 'Mod_LoadStudioModel' in l); nspr = sum(1 for l in lines if 'Mod_LoadSpriteModel' in l)
        nav = 'no .nav' if 'LoadNavigationMap' not in txt else ins('LoadNavigationMap')
        rows.append('| %s | %d/%d | %s | %s | %s | %s | %s | %d / %d | %s |' % (
            m, len(ok), len(lines), ins('Mod_LoadBrushModel', 'with textures'), ins('Mod_LoadTextures'), ins('GL_BuildLightmaps'),
            nav, ins('CXBPackedResource_Create'), nmdl, nspr, '; '.join(re.sub(r'\s+', ' ', b)[:120] for b in bad) or ''))
    print('| map | cases ok | Mod_LoadBrushModel (whole map, textures) | Mod_LoadTextures | GL_BuildLightmaps | LoadNavigationMap | CXBPackedResource_Create (.xpr) | studio / sprite files | failures |')
    print('|---|---|---|---|---|---|---|---|---|')
    print('\n'.join(rows))
if __name__ == '__main__': main()
