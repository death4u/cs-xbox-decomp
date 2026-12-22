/* utlvector_c2.h - CUtlMemory / CUtlVector (utlmemory.h, utlvector.h of the Valve tier libraries) */
#ifndef UTLVECTOR_C2_H
#define UTLVECTOR_C2_H
#include "cbase_c2.h"
void *realloc(void *memory, unsigned size);
void *memmove(void *to, const void *from, unsigned size);
__SIZE_TYPE__ strlen(const char *s);
int strcmp(const char *a, const char *b);
char *strcpy(char *to, const char *from);
/* growSize 0: double the memory; < 0: the memory is not ours */
typedef struct { void *m_pMemory; int m_nAllocated, m_nGrowSize, m_Size; void *m_pElements; /* unused: for the debugger */ } CUtlVector;

static inline void CUtlMemory_Purge(CUtlVector *self)
{
    if (self->m_nGrowSize < 0) return;
    if (self->m_pMemory) {
        free(self->m_pMemory);
        self->m_pMemory = NULL;
    }
    self->m_nAllocated = 0;
}

/* CUtlVector::GrowVector: num more elements at the end */
static inline void CUtlVector_Grow(CUtlVector *self, int num, int elementSize)
{
    while (self->m_Size + num - 1 >= self->m_nAllocated) {
        if (self->m_nGrowSize) self->m_nAllocated += self->m_nGrowSize;
        else self->m_nAllocated += self->m_nAllocated ? self->m_nAllocated : 1;
        unsigned size = self->m_nAllocated * elementSize;
        self->m_pMemory = self->m_pMemory ? realloc(self->m_pMemory, size) : malloc(size);
    }
    self->m_Size += num;
}
#endif
