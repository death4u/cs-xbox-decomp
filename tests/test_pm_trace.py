from test_world import _contents, _trace, TR
CASES = [
    dict(orig=0x074F70, new='PM_HullPointContents', args=_contents, ret='eax', n=400),
    dict(orig=0x0762D0, new='PM_RecursiveHullCheck', args=_trace, out=[(TR, 0x38, 'f32')], ret='eax', n=400),
]
