/* career_manager_c2.c - the career mode: the player builds up reputation points, hires bots for the team and wins maps by completing
   tasks (decompiled from default.xbe; ReGameDLL career_tasks.cpp has only the task part of it) */
#include "career_manager_c2.h"

enum { MAPS_PER_SET = 3, CAREER_SAVE_SIZE = 0x4000, LAUNCH_DATA_SIZE = 0xC00, LDT_FROM_DEBUGGER_CMDLINE = 3 };

/* 126480: BufPrintf (append to a buffer; returns the new end, NULL when it is full) */
char *BufPrintf(char *buffer, int *remaining, const char *format, ...)
{
    __builtin_va_list args;
    if (*remaining <= 0) return NULL;
    __builtin_va_start(args, format);
    _vsnprintf(buffer, *remaining, format, args);
    __builtin_va_end(args);
    *remaining -= strlen_(buffer);
    return buffer + strlen_(buffer);
}

/* 126530: CCareerTaskManager_CCareerTaskManager */
CCareerTaskManager *CCareerTaskManager_CCareerTaskManager(void *memory)
{
    CCareerTaskManager *self = memory;
    self->m_tasks.begin = self->m_tasks.end = self->m_tasks.capacity = NULL;
    self->m_team.begin = self->m_team.end = self->m_team.capacity = NULL;
    self->m_available.begin = self->m_available.end = self->m_available.capacity = NULL;
    self->m_mapSets.begin = self->m_mapSets.end = self->m_mapSets.capacity = NULL;
    CCareerTaskManager_Reset(self);
    return self;
}

/* 1265A0: CCareerTaskManager_dCCareerTaskManager */
void CCareerTaskManager_dCCareerTaskManager(CCareerTaskManager *self)
{
    for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++)
        if (*task) free(*task);

    if (self->m_mapSets.begin) {
        for (CareerMapVector *set = self->m_mapSets.begin; set != self->m_mapSets.end; set++) {
            if (set->begin) free(set->begin);
            set->begin = set->end = set->capacity = NULL;
        }
        if (self->m_mapSets.begin) free(self->m_mapSets.begin);
    }
    self->m_mapSets.begin = self->m_mapSets.end = self->m_mapSets.capacity = NULL;

    if (self->m_available.begin) free(self->m_available.begin);
    self->m_available.begin = self->m_available.end = self->m_available.capacity = NULL;
    if (self->m_team.begin) free(self->m_team.begin);
    self->m_team.begin = self->m_team.end = self->m_team.capacity = NULL;
    if (self->m_tasks.begin) free(self->m_tasks.begin);
    self->m_tasks.begin = self->m_tasks.end = self->m_tasks.capacity = NULL;
}

/* 126660: CCareerTaskManager_Reset */
void CCareerTaskManager_Reset(CCareerTaskManager *self)
{
    CCareerTaskManager_FireAll(self);
    self->m_reputation = 0;
    for (CareerMapVector *set = self->m_mapSets.begin; set != self->m_mapSets.end; set++)
        for (int i = 0; i < MAPS_PER_SET; i++) set->begin[i].m_isDefeated = 0;
    for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++) V_CCareerTask_Reset(*task);
}

/* 1266C0: CCareerTaskManager_AddTask */
void CCareerTaskManager_AddTask(CCareerTaskManager *self, CCareerTask *task)
{
    CareerTaskVector *tasks = &self->m_tasks;
    unsigned size = tasks->begin ? tasks->end - tasks->begin : 0;
    if (tasks->begin && size < (unsigned)(tasks->capacity - tasks->begin))
        *tasks->end++ = task;
    else
        CareerTaskVector_InsertN(tasks, tasks->end, 1, &task);
}

/* 126720: CCareerTaskManager_SetTaskCompleteness */
void CCareerTaskManager_SetTaskCompleteness(CCareerTaskManager *self, const char *mapName, const char *taskName, unsigned char isComplete)
{
    for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++)
        if (CCareerTask_IsForMap(mapName, *task) && FStrEq(taskName, (*task)->m_pszName)) (*task)->m_bComplete = isComplete;
}

/* 126790: CCareerTaskManager_HandleEvent */
void CCareerTaskManager_HandleEvent(CCareerTaskManager *self, int event)
{
    const char *mapName = STRING(gpGlobals->mapname);
    for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++) V_CCareerTask_OnEvent(*task, mapName, event);
}

/* 1267D0: CCareerTaskManager_PrintTasks */
void CCareerTaskManager_PrintTasks(CCareerTaskManager *self)
{
    for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++)
        Con_Printf("[%s] %s on %s\n", (*task)->m_bComplete ? "X" : " ", (*task)->m_pszName, (*task)->m_szMapName);
}

/* 126820: CCareerTaskManager_PrintMapSets (maps still to be beaten are shown in brackets) */
void CCareerTaskManager_PrintMapSets(CCareerTaskManager *self)
{
    for (CareerMapVector *set = self->m_mapSets.begin; set != self->m_mapSets.end; set++) {
        const CCareerMap *map = set->begin;
        Con_Printf("[%5.5s] %s%s%s %s%s%s %s%s%s\n", map[0].m_tier,
                   map[0].m_isDefeated ? "" : "[", map[0].m_name, map[0].m_isDefeated ? "" : "]",
                   map[1].m_isDefeated ? "" : "[", map[1].m_name, map[1].m_isDefeated ? "" : "]",
                   map[2].m_isDefeated ? "" : "[", map[2].m_name, map[2].m_isDefeated ? "" : "]");
    }
}

/* 1268E0: CCareerTaskManager_SaveMaps (writes one console command for each beaten map) */
char *CCareerTaskManager_SaveMaps(CCareerTaskManager *self, char *buffer, int *remaining)
{
    for (CareerMapVector *set = self->m_mapSets.begin; set != self->m_mapSets.end; set++) {
        const CCareerMap *maps[MAPS_PER_SET] = { &set->begin[0], &set->begin[1], &set->begin[2] };
        for (int i = 0; i < MAPS_PER_SET; i++)
            if (maps[i]->m_isDefeated) buffer = BufPrintf(buffer, remaining, "defeatmap %s\n", maps[i]->m_name);
    }
    return buffer;
}

static int IsTaskOpenOn(const CCareerTask *task, const char *where)
{
    return FStrEq(where, task->m_szMapName) && !task->m_bComplete;
}

/* 126950: CCareerTaskManager_FindMap (NULL when it does not exist or, with onlyUnlocked, cannot be played yet: every map and task of the
   sets before it has to be done, and the tasks of a tier before the next tier) */
CCareerMap *CCareerTaskManager_FindMap(CCareerTaskManager *self, const char *name, unsigned char onlyUnlocked)
{
    const char *previousTier = NULL;
    int areTasksDone = 1;
    for (CareerMapVector *set = self->m_mapSets.begin; set != self->m_mapSets.end; set++) {
        const char *tier = set->begin->m_tier;
        if (onlyUnlocked && previousTier && tier && !FStrEq(previousTier, tier)) {
            for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++)
                if (IsTaskOpenOn(*task, previousTier)) areTasksDone = 0;
            if (!areTasksDone) return NULL;
        }
        previousTier = tier;

        int areMapsDone = 1;
        for (int i = 0; i < MAPS_PER_SET; i++) {
            CCareerMap *map = &set->begin[i];
            if (stricmp(name, map->m_name) == 0) return map;
            if (!map->m_isDefeated) areMapsDone = 0;
            for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++)
                if (IsTaskOpenOn(*task, map->m_name)) areTasksDone = 0;
        }
        if (onlyUnlocked && !areMapsDone) return NULL;
    }
    return NULL;
}

/* 126B50: CCareerTaskManager_Save (a saved career is a list of console commands) */
unsigned char CCareerTaskManager_Save(CCareerTaskManager *self, const char *name)
{
    char buffer[CAREER_SAVE_SIZE], *end = buffer;
    int remaining = CAREER_SAVE_SIZE;

    Cvar_DirectSet(&cv_career_gamename, name);
    end = BufPrintf(end, &remaining, "cv_career_gamename %s\n", name);
    end = BufPrintf(end, &remaining, "setreputation %d\n", self->m_reputation);
    for (CCareerCharacter *character = self->m_team.begin; character != self->m_team.end; character++)
        end = BufPrintf(end, &remaining, "hire %s\n", character->m_name);
    for (CCareerTask **task = self->m_tasks.begin; task != self->m_tasks.end; task++)
        end = BufPrintf(end, &remaining, "settask %s %s %d\r\n", (*task)->m_szMapName, (*task)->m_pszName, (*task)->m_bComplete);
    CCareerTaskManager_SaveMaps(self, end, &remaining);
    return SaveGame_WriteFile(UI_Localize(name), buffer, strlen_(buffer) + 1) != 0;
}

/* 126C60: CCareerTaskManager_FireAll (the whole team becomes available again) */
void CCareerTaskManager_FireAll(CCareerTaskManager *self)
{
    for (unsigned i = 0; self->m_team.begin && i < (unsigned)(self->m_team.end - self->m_team.begin); i++)
        CareerCharacterVector_PushBack(&self->m_available, &self->m_team.begin[i]);
    CareerCharacterSort_Sort(self->m_available.begin, self->m_available.end, self->m_available.end - self->m_available.begin);
    if (self->m_team.begin) free(self->m_team.begin);
    self->m_team.begin = self->m_team.end = self->m_team.capacity = NULL;
}

static int CCareerTaskManager_PointsUsed(const CCareerTaskManager *self)
{
    int points = 0;
    for (const CCareerCharacter *character = self->m_team.begin; character != self->m_team.end; character++) points += character->m_points;
    return points;
}

static void PrintReputation(const CCareerTaskManager *career)
{
    Con_Printf("You have %d reputation points, with %d used\n", career->m_reputation, CCareerTaskManager_PointsUsed(career));
}

/* the original mixes up the numbers: "skill" shows the aggression and the other way round */
static void PrintCharacter(const CCareerCharacter *character)
{
    Con_Printf("[%d] %s: skill(%d) aggression(%d) teamwork(%d) %s\n", character->m_points, character->m_name, character->m_aggression,
               character->m_skill, character->m_teamwork, character->m_weapon);
}

/* 126D40: Career_ListRoster_f */
void Career_ListRoster_f(void)
{
    Con_Printf("Your current team:\n");
    for (CCareerCharacter *character = TheCareerTasks->m_team.begin; character != TheCareerTasks->m_team.end; character++)
        PrintCharacter(character);
}

/* 126DA0: Career_ListPool_f */
void Career_ListPool_f(void)
{
    Con_Printf("Available characters:\n");
    for (CCareerCharacter *character = TheCareerTasks->m_available.begin; character != TheCareerTasks->m_available.end; character++)
        PrintCharacter(character);
}

/* 126E00: Career_ClearRoster_f */
void Career_ClearRoster_f(void)
{
    CCareerTaskManager_FireAll(TheCareerTasks);
}

/* 126E10: Career_Reputation_f */
void Career_Reputation_f(void)
{
    PrintReputation(TheCareerTasks);
}

/* 126E50: Career_Fire_f */
void Career_Fire_f(void)
{
    if (Cmd_Argc() != 2) {
        Con_Printf("usage: fire <character>\n");
        return;
    }
    for (CCareerCharacter *character = TheCareerTasks->m_team.begin; character != TheCareerTasks->m_team.end; character++) {
        if (stricmp(Cmd_Argv(1), character->m_name) != 0) continue;
        Con_Printf("%s has left your team.\n", character->m_name);
        CareerCharacterVector_PushBack(&TheCareerTasks->m_available, character);
        CCareerTaskManager *career = TheCareerTasks;
        CCareerCharacter *next;
        CareerCharacterVector_Erase(&career->m_team, &next, character);
        CareerCharacterSort_Sort(career->m_available.begin, career->m_available.end, career->m_available.end - career->m_available.begin);
        PrintReputation(career);
        return;
    }
    Con_Printf("%s is not on your team!\n", Cmd_Argv(1));
}

/* 126FC0: Career_Hire_f (its usage message is the one of "fire") */
void Career_Hire_f(void)
{
    if (Cmd_Argc() != 2) {
        Con_Printf("usage: fire <character>\n");
        return;
    }
    for (CCareerCharacter *character = TheCareerTasks->m_available.begin; character != TheCareerTasks->m_available.end; character++) {
        if (stricmp(Cmd_Argv(1), character->m_name) != 0) continue;
        if (character->m_points > TheCareerTasks->m_reputation - CCareerTaskManager_PointsUsed(TheCareerTasks)) {
            Con_Printf("%s refuses to join your team.\n", character->m_name);
            return;
        }
        Con_Printf("%s has joined your team.\n", character->m_name);
        CareerCharacterVector_PushBack(&TheCareerTasks->m_team, character);
        CCareerTaskManager *career = TheCareerTasks;
        CCareerCharacter *next;
        CareerCharacterVector_Erase(&career->m_available, &next, character);
        CareerCharacterSort_Sort(career->m_team.begin, career->m_team.end, career->m_team.end - career->m_team.begin);
        PrintReputation(career);
        return;
    }
    Con_Printf("%s is not available for hiring!\n", Cmd_Argv(1));
}

/* 127150: Career_ShowTasks_f */
void Career_ShowTasks_f(void)
{
    CCareerTaskManager_PrintTasks(TheCareerTasks);
}

/* 127160: Career_StartMatch_f (writes the command line and the script of the match, saves the career and restarts the program) */
void Career_StartMatch_f(void)
{
    if (Cmd_Argc() != 2) {
        Con_Printf("usage: startmatch <map>\n");
        return;
    }
    CCareerMap *map = CCareerTaskManager_FindMap(TheCareerTasks, Cmd_Argv(1), 1);
    if (!map) {
        Con_Printf("startmatch %s FAILED\n", Cmd_Argv(1));
        return;
    }

    remove("T:\\releasemap.txt");
    FILE *file = fopen("Z:\\releasemap.txt", "wb");
    if (file) {
        fprintf(file, "+cv_career_gamename %s +cv_exec_career_rc 1 +map %s +teampreference 2 +mp_autoteambalance 0 +wait +bot_difficulty %d\r\n",
                cv_career_gamename.string, Engine_CmdArgv(1), map->m_difficulty);
        fclose(file);
        file = fopen("T:\\career.rc", "wb");
        if (file) {
            fprintf(file, "loadcareer %s\r\n", cv_career_gamename.string);
            for (int i = 0; i < map->m_numBots; i++) fprintf(file, "bot_add_t\r\n");
            for (CCareerCharacter *character = TheCareerTasks->m_team.begin; character != TheCareerTasks->m_team.end; character++)
                fprintf(file, "bot_add_ct %s\r\n", character->m_name);
            fclose(file);
            if (CCareerTaskManager_Save(TheCareerTasks, cv_career_gamename.string)) {
                int launchData[LAUNCH_DATA_SIZE / sizeof(int)];
                memset(launchData, 0, sizeof(launchData));
                launchData[0] = LDT_FROM_DEBUGGER_CMDLINE;
                Sys_RelaunchGame(launchData);
                return;
            }
        }
    }
    Con_Printf("Could not start the game!\n");
}

/* 1273A0: Career_ShowMaps_f */
void Career_ShowMaps_f(void)
{
    CCareerTaskManager_PrintMapSets(TheCareerTasks);
}

/* 1273B0: Career_AddCharacter_f (Ghidra shows the second half as 1273D3) */
void Career_AddCharacter_f(void)
{
    if (Cmd_Argc() != 7) {
        Con_Printf("usage: addcharacter <name> <points> <skill> <aggr> <teamwork> <weap>\n");
        return;
    }
    CareerCharacterVector *available = &TheCareerTasks->m_available;
    const char *weapon = Cmd_Argv(6), *teamwork = Cmd_Argv(5), *aggression = Cmd_Argv(4), *skill = Cmd_Argv(3), *points = Cmd_Argv(2);
    const char *name = Cmd_Argv(1);
    CCareerCharacter character;
    character.m_teamwork = Q_atoi(teamwork);
    character.m_aggression = Q_atoi(aggression);
    character.m_skill = Q_atoi(skill);
    character.m_points = Q_atoi(points);
    strncpy(character.m_name, name, sizeof(character.m_name));
    character.m_name[sizeof(character.m_name) - 1] = 0;
    strncpy(character.m_weapon, weapon, sizeof(character.m_weapon));
    character.m_weapon[sizeof(character.m_weapon) - 1] = 0;
    CareerCharacterVector_PushBack(available, &character);
    CareerCharacterSort_Sort(available->begin, available->end, available->end - available->begin);
}

/* 1275D0: Career_SetReputation_f */
void Career_SetReputation_f(void)
{
    if (Cmd_Argc() != 2) {
        Con_Printf("usage: setreputation <points>\n");
        return;
    }
    int points = Q_atoi(Cmd_Argv(1));
    TheCareerTasks->m_reputation = points;
}

/* 127630: Career_AddMapSet_f */
void Career_AddMapSet_f(void)
{
    if (Cmd_Argc() != 11) {
        Con_Printf("usage: addmapset <tier> {<map1> <diff> <numBots>}*3\n");
        return;
    }
    CareerMapVector maps = { 0 };
    for (int i = 0; i < MAPS_PER_SET; i++) {
        const char *numBots = Cmd_Argv(3 * i + 4), *difficulty = Cmd_Argv(3 * i + 3), *tier = Cmd_Argv(1), *name = Cmd_Argv(3 * i + 2);
        CCareerMap map;
        map.m_numBots = Q_atoi(numBots);
        map.m_difficulty = Q_atoi(difficulty);
        strncpy(map.m_name, name, sizeof(map.m_name));
        map.m_name[sizeof(map.m_name) - 1] = 0;
        strncpy(map.m_tier, tier, sizeof(map.m_tier));
        map.m_tier[sizeof(map.m_tier) - 1] = 0;
        map.m_isDefeated = 0;
        CareerMapVector_PushBack(&maps, &map);
    }

    CareerMapVector copy;
    CareerMapVector_CopyConstruct(&maps, &copy);
    CareerMapSetVector *sets = &TheCareerTasks->m_mapSets;
    if (sets->begin && sets->end - sets->begin < sets->capacity - sets->begin) {
        CareerMapSetVector_UninitializedFillN(sets->end, 1, &copy);
        sets->end++;
    } else {
        CareerMapSetVector_InsertN(sets, sets->end, 1, &copy);
    }
    if (copy.begin) free(copy.begin);
    if (maps.begin) free(maps.begin);
}

/* 127880: Career_DefeatMap_f */
void Career_DefeatMap_f(void)
{
    if (Cmd_Argc() != 2) {
        Con_Printf("usage: defeatmap <name>\n");
        return;
    }
    CCareerMap *map = CCareerTaskManager_FindMap(TheCareerTasks, Cmd_Argv(1), 1);
    if (map) map->m_isDefeated = 1;
}

/* 1278F0: Career_SaveCareer_f */
void Career_SaveCareer_f(void)
{
    if (Cmd_Argc() != 2) {
        Con_Printf("usage: savecareer <name>\n");
        return;
    }
    if (!CCareerTaskManager_Save(TheCareerTasks, Cmd_Argv(1))) Con_Printf("Could not save the game!\n");
}

/* 127960: Career_LoadCareer_f (without a name: a new career) */
void Career_LoadCareer_f(void)
{
    if (Cmd_Argc() > 2) {
        Con_Printf("usage: loadcareer [name]\n");
        return;
    }
    CCareerTaskManager_Reset(TheCareerTasks);
    if (Cmd_Argc() == 2) {
        char *commands = SaveGame_ReadFile(Cmd_Argv(1));
        if (commands) {
            Cbuf_AddText(commands);
            Cbuf_Execute();
            free(commands);
        }
    } else {
        Cbuf_AddText("exec career.cfg\r\n");
        Cbuf_Execute();
    }
}

/* an empty function in this version (its code is shared with every other empty function: 1141E0) */
static void Career_ShowHonors_f(void) {}

void AddTask_f(void);        /* 14F1E0 */
void SetTask_f(void);        /* 14F540 */

/* 127A10: InstallCareerTaskManager */
void InstallCareerTaskManager(void)
{
    if (!g_isCareerMode) return;
    Cmd_AddCommand("listroster", Career_ListRoster_f);
    Cmd_AddCommand("listpool", Career_ListPool_f);
    Cmd_AddCommand("clearroster", Career_ClearRoster_f);
    Cmd_AddCommand("fire", Career_Fire_f);
    Cmd_AddCommand("hire", Career_Hire_f);
    Cmd_AddCommand("rep", Career_Reputation_f);
    Cmd_AddCommand("showtasks", Career_ShowTasks_f);
    Cmd_AddCommand("showhonors", Career_ShowHonors_f);
    Cmd_AddCommand("startmatch", Career_StartMatch_f);
    Cmd_AddCommand("showmaps", Career_ShowMaps_f);
    Cmd_AddCommand("addcharacter", Career_AddCharacter_f);
    Cmd_AddCommand("setreputation", Career_SetReputation_f);
    Cmd_AddCommand("addmapset", Career_AddMapSet_f);
    Cmd_AddCommand("savecareer", Career_SaveCareer_f);
    Cmd_AddCommand("loadcareer", Career_LoadCareer_f);
    Cmd_AddCommand("addtask", AddTask_f);
    Cmd_AddCommand("settask", SetTask_f);
    Cmd_AddCommand("defeatmap", Career_DefeatMap_f);

    void *memory = malloc(sizeof(CCareerTaskManager));
    TheCareerTasks = memory ? CCareerTaskManager_CCareerTaskManager(memory) : NULL;
    Cbuf_AddText("exec career.cfg\r\n");
    Cbuf_Execute();
}
