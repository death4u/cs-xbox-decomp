from c2lib import *
def _playrnd(e):
    p = e.ent(); e.wi(0x552AF8, e.r.choice([0, 1, 1, 1, 1])); nm = e.r.choice(['', '!HG_1', '!CT_GO3'])
    e.stub('SENTENCEG_GetIndex', e.r.choice([-1, 3, 7]))
    e.stub('USENTENCEG_Pick', e.r.choice([-1, 0, 4]), lambda e, a: e.u.mem_write(a[1], nm.encode() + b'\0'))   # stack buffer
    e.stub('EMIT_SOUND_DYN'); return [e.edict(p), e.cstr('HG_GREN'), e.r.uniform(0, 1), 0.8, e.r.choice([0, 32]), e.r.choice([100, 95])]
CASES = [case('SENTENCEG_PlayRndSz', _playrnd)]
