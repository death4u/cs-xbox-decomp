/* startup_w13.h - the start-up path after w8 (agent w13): CS_main's remaining callees (language table, entity link
 * table, input, profiles, the launcher UI) and the launcher's engine loop (RunEngine, CEngine_Frame, Host_Frame). */
#ifndef STARTUP_W13_H
#define STARTUP_W13_H
#include "startup_w8.h"
#include "w13_test_redirect.h"   /* after startup_w8.h: undoes its redirects of the functions w13 defines */
#include "stl_w12.h"

/* std::map<int, std::string> (node 0x30, mapis_node of stl_w12.h) and its operator[] */
typedef struct { void *alval; mapis_node *head; unsigned size; } mapis_map;
msvc_string *MapIS_Index(const int *key, mapis_map *m);       /* 0AE5E0 (ecx = &key, edx = map): operator[] */

/* language table (lang.cpp?): language id (XGetLanguage) -> name, and the loaded string table */
GLOBAL(mapis_map, g_LangNames);              /* 553850: map<int, string> */
GLOBAL(msvc_string, g_LangGame);             /* 384DC0: the game directory ("cstrike") */
GLOBAL(msvc_string, g_LangFileSuffix);       /* 384E30 */
void Lang_Init(void);                                         /* 0BA550 */
void Lang_Clear(void);                                        /* 0BAAA0 */
int Lang_SetGame(const char *game);                           /* 0BABF0 (edx = game) */
int Lang_LoadFile(msvc_string path);                          /* 0BAD30 (string by value, the callee destroys it) */

/* the export table: the game DLL's exported functions by name (the Xbox has one image, no GetProcAddress); a
 * multimap<const char *, void *> keyed by the name pointer, a function-local static */
typedef struct exptab_node_s { struct exptab_node_s *left, *parent, *right; const char *name; void *fn; char color, isnil; } exptab_node;
typedef struct { void *alval; exptab_node *head; unsigned size; } exptab_map;
typedef struct { const char *name; void *fn; } exptab_pair;
typedef struct { exptab_node *it; char inserted; } exptab_result;
exptab_map *ExportTable_Get(void);                                                    /* 0C25D0 */
exptab_result *ExportTable_Insert(exptab_map *m, const exptab_pair *val, exptab_result *res); /* 0C2980 (eax = map, ebx = val) */
void LinkEntityTable_Init(void);                                                      /* 0C2710 */
void HUD_GetStudioModelInterface(void);  /* 193BF0 (cl_dll) */
void Server_GetBlendingInterface(void);  /* 131B20 */
void light(void);                        /* 133D10 */
void ammo_9mm(void);                     /* 133310 */
void item_suit(void);                    /* 12AF50 */
void func_door(void);                    /* 134880 */
void cycler_sprite(void);                /* 130D40 */
void info_target(void);                  /* 16CE90 */
void env_lightning(void);                /* 12C4E0 (env_beam) */
#endif
