/* mem_w44.c - the C++ allocation operators of the engine image (agent w44): plain malloc / free wrappers, in a stack and
 * an LTCG register (eax) variant each.  The game DLL code and the CRT call them. */
#include "w44.h"
void *malloc(unsigned int n);   /* 22D86A */
void free(void *p);             /* 22C609 */

/* 067BF0: operator_new (operator new(size): jmp malloc) */
void *operator_new(unsigned int size)
{
    return malloc(size);
}

/* 067C00: operator_new_eax (eax = size) */
void *operator_new_eax(unsigned int size)
{
    return malloc(size);
}

/* 067C10: operator_delete (operator delete(p): NULL is ignored) */
void operator_delete(void *p)
{
    if (p)
        free(p);
}

/* 067C30: operator_delete_eax (eax = p) */
void operator_delete_eax(void *p)
{
    if (p)
        free(p);
}
