#ifndef BSPFILE_H
#define BSPFILE_H
#include "mathlib.h"
#define CONTENTS_EMPTY -1
#define CONTENTS_SOLID -2
#define CONTENTS_TRANSLUCENT -15
typedef struct dclipnode_s { int planenum; short children[2]; } dclipnode_t;
typedef struct hull_s {
    dclipnode_t *clipnodes;
    mplane_t *planes;
    int firstclipnode, lastclipnode;
    vec3_t clip_mins, clip_maxs;
} hull_t;
typedef struct { vec3_t normal; float dist; } pmplane_t;
typedef struct trace_s {
    int allsolid, startsolid, inopen, inwater;
    float fraction;
    vec3_t endpos;
    pmplane_t plane;
    void *ent;
    int hitgroup;
} trace_t;
#endif
