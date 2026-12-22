/* engine_w4.h - types and prototypes of the w4 range (0x012000-0x030000) */
#ifndef ENGINE_W4_H
#define ENGINE_W4_H
#include "mathlib.h"
typedef unsigned int size_t;
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *strstr(const char *s, const char *sub);
size_t strlen(const char *s);
void *malloc(size_t n);
void free(void *p);
/* float -> int truncation as MSVC's _ftol2 (22EB94): fistp in the current rounding mode, then corrected toward zero.
 * The test image must not reload the x87 control word (gcc's (int) cast does), which would change the emulator's
 * precision for later tests. */
#ifdef XREAL_X87
static inline int Q_ftol(xreal x)
{
    long long n;
    __asm__("fistpll %0" : "=m"(n) : "t"(x) : "st");
    if (x >= 0 ? (xreal)n > x : (xreal)n < x) n += x >= 0 ? -1 : 1;
    return (int)n;
}
#else
#define Q_ftol(x) ((int)(x))
#endif
#endif
