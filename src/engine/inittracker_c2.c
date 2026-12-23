/* inittracker_c2.c - class CInitTracker: which modules were initialised and shut down (GoldSrc inittracker.cpp; Init and Shutdown are in
 * sys_init_w8.c) */
#include "startup_w8.h"
#define NUM_LISTS 4
CInitTracker *CInitTracker_Construct(CInitTracker *self);
void CInitTracker_Destruct(CInitTracker *self);
w8_initvec_t *InitVec_DefaultConstruct(w8_initvec_t *self);
w8_initvec_t *InitVec_Construct(w8_initvec_t *self, int initSize, int growSize);
void InitVec_Destruct(w8_initvec_t *self);

/* 0B0FA0: CInitTracker_Construct */
CInitTracker *CInitTracker_Construct(CInitTracker *self)
{
    for (int i = 0; i < NUM_LISTS; i++) InitVec_DefaultConstruct(&self->funcs[i]);
    for (int i = 0; i < NUM_LISTS; i++) self->numfuncs[i] = 0;
    return self;
}

/* 0B0FD0: InitVec_DefaultConstruct */
w8_initvec_t *InitVec_DefaultConstruct(w8_initvec_t *self) { return InitVec_Construct(self, 0, 0); }

/* 0B0FE0: CInitTracker_Destruct */
void CInitTracker_Destruct(CInitTracker *self)
{
    for (int l = 0; l < NUM_LISTS; l++) {
        for (int i = 0; i < self->numfuncs[l]; i++) {
            initfunc_t *f = self->funcs[l].mem[i];
            if (f->referencecount) Con_SafePrintf("Missing shutdown function for %s : %s\n", f->initname, f->shutdownname);
            free(f);
        }
        self->numfuncs[l] = 0;
        self->funcs[l].size = 0;
    }
    for (int i = NUM_LISTS - 1; i >= 0; i--) InitVec_Destruct(&self->funcs[i]);
}

/* 0B1200: InitVec_Construct */
w8_initvec_t *InitVec_Construct(w8_initvec_t *self, int initSize, int growSize)
{
    self->mem = 0;
    self->alloc = initSize;
    self->grow = growSize;
    if (initSize) self->mem = malloc(initSize * sizeof(initfunc_t *));
    self->size = 0;
    return self;
}

/* 0B1230: InitVec_Destruct - a negative grow size: the memory belongs to somebody else */
void InitVec_Destruct(w8_initvec_t *self)
{
    self->size = 0;
    if (self->grow < 0) return;
    if (self->mem) {
        free(self->mem);
        self->mem = 0;
    }
    self->alloc = 0;
}
