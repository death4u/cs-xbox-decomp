/* career_tasks_c2.h - the career mode manager (tournament maps, hired bots, tasks) and its console commands */
#ifndef CAREER_TASKS_C2_H
#define CAREER_TASKS_C2_H
#include "cbase_c2.h"
#include "basedll_c22.h"

typedef struct { float score; int value; } ScoredItem;      /* sorted by descending score */
typedef struct _iobuf FILE;

GLOBAL(int, g_isCareerMode);                    /* 551854 */
GLOBAL(cvar_t, cv_career_gamename);          /* 37BD9C */

/* cmd.c of the engine: Cmd_Argc and Cmd_Argv, inlined into every command */
GLOBAL(unsigned, cmd_argc);                      /* 4253E8 */
GLOBAL(const char *, cmd_argv[80]);              /* 4251A8 */
GLOBAL(const char *, cmd_null_string);           /* 3720A8 */
typedef void (*CmdArgcHook)(void);
typedef void (*CmdArgvHook)(int *index);
GLOBAL(CmdArgcHook, g_pfnCmdArgcHook);           /* 378558 */
GLOBAL(CmdArgvHook, g_pfnCmdArgvHook);           /* 37855C */
static inline int Cmd_Argc(void)
{
    g_pfnCmdArgcHook();
    return cmd_argc;
}
static inline const char *Cmd_Argv(int index)
{
    g_pfnCmdArgvHook(&index);
    return (unsigned)index < cmd_argc ? cmd_argv[index] : cmd_null_string;
}

/* the rest of the engine */
void Con_Printf(const char *format, ...);
void Cmd_AddCommand(const char *name, void (*function)(void));
void Cbuf_AddText(const char *text);
void Cbuf_Execute(void);
void Cvar_DirectSet(cvar_t *var, const char *value);
const char *Engine_CmdArgv(int index);
int Q_atoi(const char *str);
void Sys_RelaunchGame(void *launchData);
const unsigned short *Str_ToWide(const char *str);
int SaveGame_WriteFile(const unsigned short *name, const void *data, int size);
char *SaveGame_ReadFile(const char *name);        /* the contents in a malloc block, or NULL */
int remove(const char *path);
int _vsnprintf(char *, unsigned, const char *, __builtin_va_list);
FILE *fopen(const char *path, const char *mode);
int fprintf(FILE *file, const char *format, ...);
int fclose(FILE *file);

char *BufPrintf(char *buffer, int *remaining, const char *format, ...);
unsigned char CareerCharacter_Less(const CCareerCharacter *a, const CCareerCharacter *b);
void CareerCharacterSort_Sort(CCareerCharacter *first, CCareerCharacter *last, int ideal);
void CareerCharacterVector_PushBack(CareerCharacterVector *self, const CCareerCharacter *value);
CCareerCharacter **CareerCharacterVector_Erase(CareerCharacterVector *self, CCareerCharacter **result, CCareerCharacter *pos);
void CareerMapVector_PushBack(CareerMapVector *self, const CCareerMap *value);
CareerMapVector *CareerMapVector_CopyConstruct(const CareerMapVector *source, CareerMapVector *self);
void CareerMapSetVector_InsertN(CareerMapSetVector *self, CareerMapVector *pos, unsigned count, const CareerMapVector *value);
void CareerMapSetVector_UninitializedFillN(CareerMapVector *dest, unsigned count, const CareerMapVector *value);
void CareerTaskVector_InsertN(CareerTaskVector *self, CCareerTask **pos, unsigned count, CCareerTask *const *value);

GLOBAL(CCareerTaskManager *, TheCareerTasks);    /* 552A78 */
CCareerTaskManager *CCareerTaskManager_CCareerTaskManager(void *memory);
void CCareerTaskManager_Reset(CCareerTaskManager *self);
void CCareerTaskManager_FireAll(CCareerTaskManager *self);
CCareerMap *CCareerTaskManager_FindMap(CCareerTaskManager *self, const char *name, unsigned char onlyUnlocked);
unsigned char CCareerTaskManager_Save(CCareerTaskManager *self, const char *name);
void CCareerTaskManager_PrintTasks(CCareerTaskManager *self);
void CCareerTaskManager_PrintMapSets(CCareerTaskManager *self);
unsigned char CCareerTask_IsForMap(const char *mapName, const CCareerTask *self);     /* 14EF90 */
#endif
