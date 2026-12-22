/* career_tasks_c2.c - tasks of the single player missions, e.g. "kill 3 enemies and survive the round" (decompiled from default.xbe; ReGameDLL career_tasks.cpp) */
#include "gamerules_c2.h"

GLOBAL(CCareerTaskManager *, TheCareerTasks);   /* 552A78 */
GLOBAL(void *, CCareerTask_vtbl[]);             /* 3510E4 */
GLOBAL(void *, CEventTask_vtbl[]);              /* 3510DC */
GLOBAL(void *, CRoundTask_vtbl[]);              /* 3510D4 */
/* what the manager sends to its tasks */
enum { TASK_EVENT_DEFUSE, TASK_EVENT_RESCUE, TASK_EVENT_DIE, TASK_EVENT_KILL, TASK_EVENT_KILL_ALL, TASK_EVENT_KNIFE = 6, TASK_EVENT_GRENADE, TASK_EVENT_PISTOL, TASK_EVENT_SUBMACHINEGUN,
    TASK_EVENT_RIFLE, TASK_EVENT_SNIPER, TASK_EVENT_BLIND, TASK_EVENT_CTS_WIN, TASK_EVENT_TERRORISTS_WIN, TASK_EVENT_ROUND_DRAW };
/* names of the task types (37EB04) */
enum { TASK_DEFUSE, TASK_RESCUE, TASK_KILLALL, TASK_KILLANDLIVE, TASK_KILL3ANDLIVE, TASK_KILLKNIFE, TASK_KILLGRENADE, TASK_KILLPISTOL, TASK_KILLSUBMACHINEGUN, TASK_KILLRIFLE,
    TASK_KILLSNIPER, TASK_KILLBLIND };
GLOBAL(const char *, g_pszTaskNames[12]);
/* console command arguments of the engine */
GLOBAL(int, cmd_argc);                          /* 4253E8 */
GLOBAL(const char *, cmd_argv[]);               /* 4251A8 */
GLOBAL(const char *, cmd_null_string);          /* 3720A8 */
extern __attribute__((stdcall)) void (*Profile_Mark)(void);              /* 378558 */
extern void (*Profile_Index)(unsigned *index);                           /* 37855C */
void Con_Printf(const char *format, ...);
int Q_atoi(const char *string);
CMapTaskInfo *CCareerTaskManager_FindMapInfo(CCareerTaskManager *self, const char *mapName, int x);
void CCareerTaskManager_AddTask(CCareerTaskManager *self, CCareerTask *task);
void CCareerTaskManager_SetTaskComplete(CCareerTaskManager *self, const char *mapName, const char *taskName, int complete);

/* 14EF80: CCareerTask_Reset */
void CCareerTask_Reset(CCareerTask *self)
{
    self->m_bComplete = FALSE;
    self->m_bJustCompleted = FALSE;
}

/* 14EF90: CCareerTask_IsForMap (a task may name its map, any map, or a mission that contains the map) */
byte CCareerTask_IsForMap(const char *mapName, const CCareerTask *task)
{
    if (!strcmp_(mapName, task->m_szMapName) || !strcmp_(task->m_szMapName, "any")) return TRUE;
    const CMapTaskInfo *info = CCareerTaskManager_FindMapInfo(TheCareerTasks, mapName, 0);
    if (info && !strcmp_(info->m_szName, task->m_szMapName)) return TRUE;
    if (gpGlobals) {
        info = CCareerTaskManager_FindMapInfo(TheCareerTasks, STRING(gpGlobals->mapname), 0);
        if (info && !strcmp_(info->m_szName, mapName)) return TRUE;
    }
    return FALSE;
}

static void CCareerTask_Init(CCareerTask *self, const char *taskName, const char *mapName)
{
    self->vtbl = CCareerTask_vtbl;
    self->m_bComplete = FALSE;
    self->m_bJustCompleted = FALSE;
    self->m_pszName = taskName;
    strcpy_(self->m_szMapName, mapName);
}

/* 14F0B0: CEventTask_CEventTask (a task that is done as soon as one event happens) */
CCareerTask *CEventTask_CEventTask(CCareerTask *self, const char *taskName, const char *mapName, int event)
{
    CCareerTask_Init(self, taskName, mapName);
    self->vtbl = CEventTask_vtbl;
    self->m_event = event;
    return self;
}

/* 14F0F0: CEventTask_OnEvent */
void CEventTask_OnEvent(CCareerTask *self, const char *mapName, int event)
{
    if (CCareerTask_IsForMap(mapName, self) && event == self->m_event && !self->m_bComplete) {
        self->m_bComplete = TRUE;
        self->m_bJustCompleted = TRUE;
    }
}

/* 14F120: CRoundTask_CRoundTask (kill some enemies in a round and survive it) */
CCareerTask *CRoundTask_CRoundTask(CCareerTask *self, const char *taskName, const char *mapName, int killsNeeded)
{
    CCareerTask_Init(self, taskName, mapName);
    self->m_iKills = 0;
    self->m_bDied = FALSE;
    self->vtbl = CRoundTask_vtbl;
    self->m_iKillsNeeded = killsNeeded;
    return self;
}

/* 14F160: CRoundTask_OnEvent */
void CRoundTask_OnEvent(CCareerTask *self, const char *mapName, int event)
{
    if (!CCareerTask_IsForMap(mapName, self)) return;
    switch (event) {
    case TASK_EVENT_KILL: self->m_iKills++; break;
    case TASK_EVENT_DIE: self->m_bDied = TRUE; break;
    case TASK_EVENT_CTS_WIN:
    case TASK_EVENT_TERRORISTS_WIN:
    case TASK_EVENT_ROUND_DRAW:   /* the round is over */
        if (self->m_iKills >= self->m_iKillsNeeded && !self->m_bDied) self->m_bComplete = TRUE;
        self->m_bDied = FALSE;
        self->m_iKills = 0;
        break;
    }
}

static const char *Cmd_Argv(unsigned index)
{
    Profile_Index(&index);
    return index < (unsigned)cmd_argc ? cmd_argv[index] : cmd_null_string;
}

/* 14F1E0: AddTask_f (console command "addtask") */
void AddTask_f(void)
{
    static const struct { int name, event; } eventTasks[] = {
        { TASK_DEFUSE, TASK_EVENT_DEFUSE }, { TASK_RESCUE, TASK_EVENT_RESCUE }, { TASK_KILLBLIND, TASK_EVENT_BLIND }, { TASK_KILLALL, TASK_EVENT_KILL_ALL }, { TASK_KILLKNIFE, TASK_EVENT_KNIFE },
        { TASK_KILLGRENADE, TASK_EVENT_GRENADE }, { TASK_KILLPISTOL, TASK_EVENT_PISTOL }, { TASK_KILLSUBMACHINEGUN, TASK_EVENT_SUBMACHINEGUN }, { TASK_KILLRIFLE, TASK_EVENT_RIFLE },
        { TASK_KILLSNIPER, TASK_EVENT_SNIPER },
    };
    static const struct { int name, kills; } roundTasks[] = { { TASK_KILLANDLIVE, 1 }, { TASK_KILL3ANDLIVE, 3 } };
    Profile_Mark();
    if (cmd_argc != 3) {
        Con_Printf("usage: addtask <mapname> <taskname>\n");
        return;
    }
    const char *mapName = Cmd_Argv(1), *taskName = Cmd_Argv(2);
    for (unsigned i = 0; i < sizeof(eventTasks) / sizeof(eventTasks[0]); i++)
        if (!stricmp(taskName, g_pszTaskNames[eventTasks[i].name])) {
            CCareerTask *task = malloc(0x1C);
            if (task) task = CEventTask_CEventTask(task, g_pszTaskNames[eventTasks[i].name], mapName, eventTasks[i].event);
            CCareerTaskManager_AddTask(TheCareerTasks, task);
            Con_Printf("task added\n");
            return;
        }
    for (unsigned i = 0; i < sizeof(roundTasks) / sizeof(roundTasks[0]); i++)
        if (!stricmp(taskName, g_pszTaskNames[roundTasks[i].name])) {
            CCareerTask *task = malloc(0x24);
            if (task) task = CRoundTask_CRoundTask(task, g_pszTaskNames[roundTasks[i].name], mapName, roundTasks[i].kills);
            CCareerTaskManager_AddTask(TheCareerTasks, task);
            Con_Printf("task added\n");
            return;
        }
    Con_Printf("task not added - unknown task type [%s]\n", taskName);
}

/* 14F540: SetTask_f (console command "settask") */
void SetTask_f(void)
{
    Profile_Mark();
    if (cmd_argc != 4) {
        Con_Printf("usage: settask <mapname> <taskname> <completed>\n");
        return;
    }
    const char *mapName = Cmd_Argv(1), *taskName = Cmd_Argv(2);
    int complete = Q_atoi(Cmd_Argv(3)) != 0;
    CCareerTaskManager_SetTaskComplete(TheCareerTasks, mapName, taskName, complete);
}

static void HandleEvent(int event)
{
    if (TheCareerTasks) CCareerTaskManager_HandleEvent(TheCareerTasks, event);
}

/* 14F620: CareerTasks_OnBombDefused */
void CareerTasks_OnBombDefused(void) { HandleEvent(TASK_EVENT_DEFUSE); }

/* 14F640: CareerTasks_OnHostageRescued */
void CareerTasks_OnHostageRescued(void) { HandleEvent(TASK_EVENT_RESCUE); }

/* 14F660: CareerTasks_HandleEnemyKill */
void CareerTasks_HandleEnemyKill(int bKilledByHuman, int bWasBlind, const char *weaponName)
{
    static const struct { const char *weapon; int event; } weapons[] = {
        { "knife", TASK_EVENT_KNIFE }, { "grenade", TASK_EVENT_GRENADE }, { "hegrenade", TASK_EVENT_GRENADE },
        { "usp", TASK_EVENT_PISTOL }, { "glock18", TASK_EVENT_PISTOL }, { "deagle", TASK_EVENT_PISTOL }, { "p228", TASK_EVENT_PISTOL }, { "elite", TASK_EVENT_PISTOL }, { "fiveseven", TASK_EVENT_PISTOL },
        { "mp5navy", TASK_EVENT_SUBMACHINEGUN }, { "tmp", TASK_EVENT_SUBMACHINEGUN }, { "p90", TASK_EVENT_SUBMACHINEGUN }, { "mac10", TASK_EVENT_SUBMACHINEGUN }, { "ump45", TASK_EVENT_SUBMACHINEGUN },
        { "galil", TASK_EVENT_RIFLE }, { "famas", TASK_EVENT_RIFLE }, { "ak47", TASK_EVENT_RIFLE }, { "m4a1", TASK_EVENT_RIFLE }, { "sg552", TASK_EVENT_RIFLE }, { "aug", TASK_EVENT_RIFLE },
        { "awp", TASK_EVENT_SNIPER }, { "g3sg1", TASK_EVENT_SNIPER }, { "sg550", TASK_EVENT_SNIPER }, { "scout", TASK_EVENT_SNIPER },   /* shotguns and the machine gun have no task */
    };
    if (!TheCareerTasks || !bKilledByHuman) return;
    HandleEvent(TASK_EVENT_KILL);
    if (bWasBlind) HandleEvent(TASK_EVENT_BLIND);
    for (unsigned i = 0; i < sizeof(weapons) / sizeof(weapons[0]); i++)
        if (FStrEq(weaponName, weapons[i].weapon)) {
            HandleEvent(weapons[i].event);
            return;
        }
}

/* 14F940: GameEvents_OnCTsWin (all enemies are dead) */
void GameEvents_OnCTsWin(void) { HandleEvent(TASK_EVENT_KILL_ALL); }
