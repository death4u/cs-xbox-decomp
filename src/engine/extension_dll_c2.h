#ifndef EXTENSION_DLL_C2_H
#define EXTENSION_DLL_C2_H
/* the game DLLs' exported functions; the Xbox image has the game built in and leaves the tables empty */
typedef struct { unsigned int pFunction; const char *pFunctionName; } functiontable_t;
typedef struct { void *lDLLHandle; functiontable_t *functionTable; int functionCount; } extensiondll_t;
#define MAX_EXTENSION_DLL 50
GLOBAL(extensiondll_t, g_rgextdll[MAX_EXTENSION_DLL]);   /* 5EEEA0 */
GLOBAL(int, g_iextdllMac);                       /* 551FD0 */
#endif
