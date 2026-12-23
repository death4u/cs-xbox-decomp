#ifndef CVAR_C2_H
#define CVAR_C2_H
typedef struct cvar_s { const char *name, *string; int flags; float value; struct cvar_s *next; } cvar_t;
#endif
