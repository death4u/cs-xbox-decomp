/* surface_static_c2.c - around the static EngineSurface: an unused std::list (553808), the interface */
#include "mathlib.h"
typedef unsigned char byte;
#ifndef NULL
#define NULL ((void *)0)
#endif
typedef struct StdListNode { struct StdListNode *next, *prev; int value; } StdListNode;
typedef struct { int allocator; StdListNode *head; int size; } StdList;
void *malloc(unsigned size);
void free(void *p);
void StdList_Clear(StdList *self);
GLOBAL(byte, g_EngineSurface[]);             /* 553814 */
StdListNode *SurfaceList_BuyHead(void);

/* 0B3510: SurfaceList_BuyHead */
StdListNode *SurfaceList_BuyHead(void)
{
    StdListNode *node = malloc(16);
    if (node) node->next = node;             /* the compiler's checks of placement new */
    if (&node->prev) node->prev = node;
    return node;
}

/* 0B3490: SurfaceList_Construct */
StdList *SurfaceList_Construct(StdList *self)
{
    self->head = SurfaceList_BuyHead();
    self->size = 0;
    return self;
}

/* 0B34B0: SurfaceList_Destruct */
void SurfaceList_Destruct(StdList *self)
{
    StdList_Clear(self);
    if (self->head) free(self->head);
    self->head = NULL;
}

/* 0B3530: CreateEngineSurface - the InterfaceReg of "EngineSurface004" calls it */
void *CreateEngineSurface(void) { return g_EngineSurface; }
