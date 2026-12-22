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
#endif
