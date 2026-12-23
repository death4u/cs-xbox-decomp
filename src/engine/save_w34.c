/* save_w34.c - host_cmd.c (agent w34): the save game code.  A save game (SAVE/<name>.sav) holds the game header and
 * the global state followed by copies of every SAVE/<x>.HL? file: <map>.HL1 (the entities), <map>.HL2 (the client
 * state) and <map>.HL3 (the adjacent levels' entity lists). */
#include "w34.h"

/* Sys_FindFirst / Sys_FindNext / Sys_FindClose as the compiler inlines them (the Xbox build never calls the file
 * system's FindClose: the handle is only reset) */
static const char *Sys_FindFirst_w34(const char *path, char *basename)
{
    const char *psz;
    if (g_hfind != -1)
        Sys_Error("Sys_FindFirst without close");
    psz = FS34_FindFirst(path, &g_hfind);
    if (psz && basename)
        COM_FileBase(psz, basename);
    return psz;
}
static const char *Sys_FindNext_w34(char *basename)
{
    const char *psz = FS34_FindNext(g_hfind);
    if (psz && basename)
        COM_FileBase(psz, basename);
    return psz;
}
static void Sys_FindClose_w34(void)
{
    if (g_hfind != -1)
        g_hfind = -1;
}
/* COM_FixSlashes, inlined: '/' -> '\\' */
static void COM_FixSlashes_w34(char *pname)
{
    for (; *pname; pname++)
        if (*pname == '/')
            *pname = '\\';
}
/* 0607A0: Host_SaveGameDirectory - "SAVE/" (in a static buffer) */
const char *Host_SaveGameDirectory(void)
{
    memset(g_szSaveGameDirectory, 0, sizeof g_szSaveGameDirectory);
    Q_snprintf(g_szSaveGameDirectory, sizeof g_szSaveGameDirectory, "SAVE/");
    return g_szSaveGameDirectory;
}

/* 060290: Host_FindRecentSave - the newest SAVE/<x>.sav but HLSave.sav: its name in pNameBuf (returned), NULL if none */
char *Host_FindRecentSave(char *pNameBuf)
{
    const char *findfn;
    char basefilename[0x104];
    char szPath[0x104];
    int found = 0, newest = 0, ft;

    sprintf(pNameBuf, "%s*.sav", Host_SaveGameDirectory());
    Q_snprintf(szPath, sizeof szPath, "%s", Host_SaveGameDirectory());
    findfn = Sys_FindFirst_w34(pNameBuf, basefilename);
    while (findfn) {
        if (strlen(findfn) && Q_strncasecmp(findfn, "HLSave.sav", 99999)) {
            Q_snprintf(szPath, sizeof szPath, "%s%s", Host_SaveGameDirectory(), findfn);
            ft = FS34_GetFileTime(szPath);
            if (ft > 0 && (!found || newest < ft)) {
                newest = ft;
                strcpy(pNameBuf, findfn);
                found = 1;
            }
        }
        findfn = Sys_FindNext_w34(basefilename);
    }
    Sys_FindClose_w34();
    return found ? pNameBuf : NULL;
}

/* 0607D0: Host_SavegameComment - "<title or map name, 64 wide> mm:ss" */
void Host_SavegameComment(char *pszBuffer)
{
    const char *pMapName = pr_strings + gGlobalVariables.mapname;
    const char *pName = NULL;
    char comment[64];
    unsigned int i;
    int j;
    w34_textmessage_t *pMessage;

    for (i = 0; i < sizeof gTitleComments / sizeof gTitleComments[0]; i++) {
        if (pName)
            break;
        if (!Q_strncasecmp(gTitleComments[i].pBSPName, pMapName, strlen(gTitleComments[i].pBSPName))) {
            pMessage = TextMessageGet(gTitleComments[i].pTitleName);
            if (pMessage) {
                Q_strncpy_w32(comment, pMessage->pMessage, 64);
                comment[63] = 0;
                pName = comment;
                for (j = 0; j < 64; ) {
                    if (!comment[j])
                        break;
                    if (comment[j] == '\n' || comment[j] == '\r')
                        comment[j] = 0;
                    else
                        j++;
                }
            }
        }
    }
    if (!pName) {
        pName = pMapName;
        if ((!pMapName || !*pMapName) && strlen(cl_levelname))
            pName = cl_levelname;
    }
    sprintf(pszBuffer, "%-64.64s %02d:%02d", pName, Q_ftol(sv_time * (double)(1.0 / 60.0)), Q_ftol(fmod(sv_time, 60.0)));
}

/* 060930: Host_SaveAgeList - <name>NN.sav -> <name>NN+1.sav ... <name>.sav -> <name>01.sav, the oldest removed */
void Host_SaveAgeList(const char *pName, int count)
{
    char newName[0x104], oldName[0x104];

    Q_snprintf(newName, sizeof newName, "%s%s%02d.sav", Host_SaveGameDirectory(), pName, count);
    COM_FixSlashes_w34(newName);
    FS34_RemoveFile(newName);
    while (count > 0) {
        if (count == 1)
            Q_snprintf(oldName, sizeof oldName, "%s%s.sav", Host_SaveGameDirectory(), pName);
        else
            Q_snprintf(oldName, sizeof oldName, "%s%s%02d.sav", Host_SaveGameDirectory(), pName, count - 1);
        COM_FixSlashes_w34(oldName);
        Q_snprintf(newName, sizeof newName, "%s%s%02d.sav", Host_SaveGameDirectory(), pName, count);
        COM_FixSlashes_w34(newName);
        rename(oldName, newName);
        count--;
    }
}

/* 060AF0: Host_ValidSave */
int Host_ValidSave(void)
{
    if (cmd_source != 1)
        return 0;
    if (!sv_active) {
        Con_Printf("Not playing a local game.\n");
        return 0;
    }
    if (svs_maxclients != 1) {
        Con_Printf("Can't save multiplayer games.\n");
        return 0;
    }
    if (cls_state != 5 || cls_signon != 2) {
        Con_Printf("Can't save during transition.\n");
        return 0;
    }
    if (cl_intermission) {
        Con_Printf("Can't save in intermission.\n");
        return 0;
    }
    if (W32_CL(0)->active && W32_CL(0)->edict->v.health <= 0.0f) {
        Con_Printf("Can't savegame with a dead player\n");
        return 0;
    }
    return 1;
}

/* 060BB0: SaveInit - a SAVERESTOREDATA with the entity table and a data buffer of size bytes (0: 512K) */
w34_saverestore_t *SaveInit(int size)
{
    int i, n;
    w34_saverestore_t *pSaveData;

    if (size <= 0)
        size = 0x80000;
    n = sizeof(w34_saverestore_t) + sizeof(w34_entitytable_t) * sv_num_edicts + size;
    pSaveData = malloc(n);
    memset(pSaveData, 0, n);
    pSaveData->pTable = (w34_entitytable_t *)(pSaveData + 1);
    pSaveData->tokenSize = 0;
    pSaveData->tokenCount = 0xFFF;
    pSaveData->pTokens = malloc(0xFFF * sizeof(char *));
    memset(pSaveData->pTokens, 0, 0xFFF * sizeof(char *));
    for (i = 0; i < sv_num_edicts; i++) {
        pSaveData->pTable[i].id = i;
        pSaveData->pTable[i].pent = &sv_edicts[i];
        pSaveData->pTable[i].flags = 0;
        pSaveData->pTable[i].location = 0;
        pSaveData->pTable[i].size = 0;
        pSaveData->pTable[i].classname = 0;
    }
    pSaveData->tableCount = sv_num_edicts;
    pSaveData->connectionCount = 0;
    pSaveData->pBaseData = (char *)(pSaveData->pTable + sv_num_edicts);
    pSaveData->pCurrentData = pSaveData->pBaseData;
    pSaveData->size = 0;
    pSaveData->bufferSize = size;
    pSaveData->time = gGlobalVariables.time;
    pSaveData->vecLandmarkOffset[0] = vec3_origin[0];
    pSaveData->vecLandmarkOffset[1] = vec3_origin[1];
    pSaveData->vecLandmarkOffset[2] = vec3_origin[2];
    pSaveData->fUseLandmark = 0;
    gGlobalVariables_pSaveData = pSaveData;
    return pSaveData;
}

/* 060CE0: SaveExit (esi = pSaveData) */
void SaveExit(void *p)
{
    w34_saverestore_t *pSaveData = p;
    if (pSaveData->pTokens) {
        free(pSaveData->pTokens);
        pSaveData->pTokens = NULL;
        pSaveData->tokenCount = 0;
    }
    free(pSaveData);
    gGlobalVariables_pSaveData = NULL;
}

/* 060D20: SaveGameSlot (ecx = pSaveComment) - writes SAVE/<name>.sav */
int SaveGameSlot(const char *pSaveName, const char *pSaveComment)
{
    char hlPath[256], name[256];
    char *pTokenData, *pTok;
    int tag, i;
    w20_FileHandle_t pFile;
    w34_saverestore_t *pSaveData;
    w34_gameheader_t gameHeader;

    pSaveData = SaveGamestate();
    if (!pSaveData)
        return 0;
    SaveExit(pSaveData);
    pSaveData = SaveInit(0);
    Q_snprintf(hlPath, sizeof hlPath, "%s*.HL?", Host_SaveGameDirectory());
    COM_FixSlashes_w34(hlPath);
    gameHeader.mapCount = DirectoryCount(hlPath);
    Q_strncpy_w32(gameHeader.mapName, sv_name, 31);
    gameHeader.mapName[31] = 0;
    Q_strncpy_w32(gameHeader.comment, pSaveComment, 79);
    gameHeader.comment[79] = 0;
    gEntityInterface_SaveWriteFields(pSaveData, "GameHeader", &gameHeader, gGameHeaderDescription, 3);
    gEntityInterface_SaveGlobalState(pSaveData);

    pTokenData = pSaveData->pCurrentData;
    if (pSaveData->pTokens) {
        for (i = 0; i < pSaveData->tokenCount; i++) {
            pTok = pSaveData->pTokens[i];
            if (pTok) {
                pSaveData->size += strlen(pTok) + 1;
                if (pSaveData->size > pSaveData->bufferSize) {
                    Con_Printf("Token Table Save/Restore overflow!");
                    pSaveData->size = pSaveData->bufferSize;
                    break;
                }
                do
                    *pSaveData->pCurrentData = *pTok++;
                while (*pSaveData->pCurrentData++);
            } else {
                pSaveData->size += 1;
                if (pSaveData->size > pSaveData->bufferSize) {
                    Con_Printf("Token Table Save/Restore overflow!");
                    pSaveData->size = pSaveData->bufferSize;
                    break;
                }
                *pSaveData->pCurrentData = 0;
                pSaveData->pCurrentData++;
            }
        }
    }
    pSaveData->tokenSize = pSaveData->pCurrentData - pTokenData;
    if (pSaveData->size < pSaveData->bufferSize)
        pSaveData->size -= pSaveData->tokenSize;

    Q_snprintf(name, 252, "%s%s", Host_SaveGameDirectory(), pSaveName);
    COM_DefaultExtension(name, ".sav");
    COM_FixSlashes_w34(name);
    if (Q_strncasecmp("quick", pSaveName, 99999) || Q_strncasecmp("autosave", pSaveName, 99999))
        Host_SaveAgeList(pSaveName, 1);

    pFile = FS34_Open(name, "wb");
    tag = W34_SAVEFILE_TAG;
    FS34_Write(&tag, sizeof(int), pFile);
    tag = W34_SAVEGAME_VERSION;
    FS34_Write(&tag, sizeof(int), pFile);
    FS34_Write(&pSaveData->size, sizeof(int), pFile);
    FS34_Write(&pSaveData->tokenCount, sizeof(int), pFile);
    FS34_Write(&pSaveData->tokenSize, sizeof(int), pFile);
    FS34_Write(pTokenData, pSaveData->tokenSize, pFile);
    FS34_Write(pSaveData->pBaseData, pSaveData->size, pFile);
    DirectoryCopy(hlPath, pFile);
    FS34_Close(pFile);
    SaveExit(pSaveData);
    return 1;
}

/* 061140: Host_Savegame_f - "save <name>" */
void Host_Savegame_f(void)
{
    char comment[80];

    if (!Host_ValidSave())
        return;
    if (Cmd_Argc() != 2)
        return;
    if (strstr(Cmd_Argv(1), ".."))
        return;
    Host_SavegameComment(comment);
    SaveGameSlot(Cmd_Argv(1), comment);
    CL_HudMessage("GAMESAVED");
}

/* 0611E0: Host_AutoSave_f - "autosave" */
void Host_AutoSave_f(void)
{
    char comment[80];

    if (!Host_ValidSave())
        return;
    Host_SavegameComment(comment);
    SaveGameSlot("autosave", comment);
}

/* 062EA0: FileCopy (ebx = pInput, ecx = fileSize) - in blocks of 1K */
void FileCopy(w20_FileHandle_t pOutput, w20_FileHandle_t pInput, int fileSize)
{
    char buf[1024];
    int size;

    while (fileSize > 0) {
        size = fileSize > (int)sizeof buf ? (int)sizeof buf : fileSize;
        FS34_Read(buf, size, pInput);
        FS34_Write(buf, size, pOutput);
        fileSize -= size;
    }
}

/* 062F20: DirectoryCopy - appends every file matching pPath (name[260], size, data) to pFile */
void DirectoryCopy(const char *pPath, w20_FileHandle_t pFile)
{
    const char *findfn;
    char basefindfn[0x104], szName[0x104];
    w20_FileHandle_t pCopy;
    int nSize, pos;

    findfn = Sys_FindFirst_w34(pPath, basefindfn);
    while (findfn) {
        Q_snprintf(szName, sizeof szName, "%s%s", Host_SaveGameDirectory(), findfn);
        COM_FixSlashes_w34(szName);
        pCopy = FS34_Open(szName, "rb");
        nSize = 0;
        if (pCopy) {
            pos = FS34_Tell(pCopy);
            FS34_Seek(pCopy, 0, 2);
            nSize = FS34_Tell(pCopy);
            FS34_Seek(pCopy, pos, 0);
        }
        FS34_Write(findfn, 0x104, pFile);
        FS34_Write(&nSize, sizeof(int), pFile);
        FileCopy(pFile, pCopy, nSize);
        FS34_Close(pCopy);
        findfn = Sys_FindNext_w34(basefindfn);
    }
    Sys_FindClose_w34();
}

/* 063100: DirectoryExtract (ecx = pFile) - writes fileCount files stored by DirectoryCopy back to SAVE/ */
void DirectoryExtract(w20_FileHandle_t pFile, int fileCount)
{
    char fileName[0x104], szName[0x104];
    int fileSize;
    w20_FileHandle_t pCopy;

    for (; fileCount > 0; fileCount--) {
        FS34_Read(fileName, 0x104, pFile);
        FS34_Read(&fileSize, sizeof(int), pFile);
        Q_snprintf(szName, sizeof szName, "%s%s", Host_SaveGameDirectory(), fileName);
        COM_FixSlashes_w34(szName);
        pCopy = FS34_Open(szName, "wb");
        FileCopy(pCopy, pFile, fileSize);
        FS34_Close(pCopy);
    }
}

/* 063220: DirectoryCount - the number of files matching pPath */
int DirectoryCount(const char *pPath)
{
    int count = 0;
    const char *findfn = Sys_FindFirst_w34(pPath, NULL);
    while (findfn) {
        findfn = Sys_FindNext_w34(NULL);
        count++;
    }
    Sys_FindClose_w34();
    return count;
}

/* 061220: SaveReadHeader (ebx = pFile) - checks the tag and version, reads the token table and the game header
 * (and the global state); closes pFile when the file is no save game */
int SaveReadHeader(w20_FileHandle_t pFile, w34_gameheader_t *pHeader, int readGlobalState)
{
    int i, tag, size, tokenCount, tokenSize;
    char *pszTokenList;
    w34_saverestore_t *pSaveData;

    FS34_Read(&tag, sizeof(int), pFile);
    if (tag != W34_SAVEFILE_TAG) {
        FS34_Close(pFile);
        return 0;
    }
    FS34_Read(&tag, sizeof(int), pFile);
    if (tag != W34_SAVEGAME_VERSION) {
        FS34_Close(pFile);
        return 0;
    }
    FS34_Read(&size, sizeof(int), pFile);
    FS34_Read(&tokenCount, sizeof(int), pFile);
    FS34_Read(&tokenSize, sizeof(int), pFile);
    pSaveData = malloc(sizeof(w34_saverestore_t) + tokenSize + size);
    memset(pSaveData, 0, sizeof(w34_saverestore_t) + tokenSize + size);
    pSaveData->tableCount = 0;
    pSaveData->pTable = NULL;
    pSaveData->connectionCount = 0;
    pszTokenList = (char *)(pSaveData + 1);
    if (tokenSize > 0) {
        pSaveData->tokenCount = tokenCount;
        pSaveData->tokenSize = tokenSize;
        FS34_Read(pszTokenList, tokenSize, pFile);
        if (!pSaveData->pTokens)
            pSaveData->pTokens = Mem_Calloc(tokenCount, sizeof(char *));
        for (i = 0; i < tokenCount; i++) {
            pSaveData->pTokens[i] = *pszTokenList ? pszTokenList : NULL;
            while (*pszTokenList++)
                ;
        }
    }
    pSaveData->size = 0;
    pSaveData->bufferSize = size;
    pSaveData->fUseLandmark = 0;
    pSaveData->time = 0.0f;
    pSaveData->pCurrentData = pszTokenList;
    pSaveData->pBaseData = pszTokenList;
    FS34_Read(pSaveData->pBaseData, size, pFile);
    gEntityInterface_SaveReadFields(pSaveData, "GameHeader", pHeader, gGameHeaderDescription, 3);
    if (readGlobalState)
        gEntityInterface_RestoreGlobalState(pSaveData);
    SaveExit(pSaveData);
    return 1;
}

/* 0613E0: Host_Loadgame_f - "load <savename>" */
void Host_Loadgame_f(void)
{
    if (cmd_source != 1)
        return;
    if (Cmd_Argc() != 2) {
        Con_Printf("load <savename> : load a game\n");
        return;
    }
    if (!Host_Load(Cmd_Argv(1)))
        Con_Printf("Error loading saved game\n");
}

/* 061450: Host_Load (ecx = pName) - "_<n>": the slot SAVE/Half-Life-<n> (1..12); extracts the level files of the
 * save game and starts its map */
int Host_Load(const char *pName)
{
    w20_FileHandle_t pFile;
    w34_gameheader_t gameHeader;
    char name[256];
    char slot[8];
    int i, nSlot;

    if (!pName || !pName[0])
        return 0;
    if (pName[0] == '_') {
        pName++;
        i = 0;
        while (*pName && isdigit(*pName) && i < 5)
            slot[i++] = *pName++;
        slot[i] = 0;
        nSlot = Q_atoi(slot);
        if (nSlot < 1 || nSlot > 12)
            return 0;
        Q_snprintf(name, 252, "%sHalf-Life-%i", Host_SaveGameDirectory(), nSlot);
    } else {
        Q_snprintf(name, 252, "%s%s", Host_SaveGameDirectory(), pName);
    }
    if (!svs_dll_initialized)
        Host_InitializeGameDLL();
    COM_DefaultExtension(name, ".sav");
    COM_FixSlashes_w34(name);
    Con_Printf("Loading game from %s...\n", name);
    pFile = FS34_Open(name, "rb");
    if (!pFile)
        return 0;
    S_StopAllSounds(g_553ED8);
    gEntityInterface_ResetGlobalState();
    if (!SaveReadHeader(pFile, &gameHeader, 1)) {
        giStateInfo = 1;
        Cbuf_AddText("\ndisconnect\n");
        return 0;
    }
    cls_demonum = -1;
    SV_InactivateClients();
    SCR_BeginLoadingPlaque();
    DirectoryExtract(pFile, gameHeader.mapCount);
    FS34_Close(pFile);
    Cvar_SetValue("deathmatch", 0);
    Cvar_SetValue("coop", 0);
    Q_snprintf(name, sizeof name, "map %s\n", gameHeader.mapName);
    CL_Disconnect();
    Host_Map(0, name, gameHeader.mapName, 1);
    return 1;
}

/* 062340: EntityPatchWrite (ebx = pSaveData) - <level>.HL3: the indices of the entities that left the level */
void EntityPatchWrite(void *p, const char *level)
{
    w34_saverestore_t *pSaveData = p;
    char name[0x104];
    w20_FileHandle_t pFile;
    int i, size;

    Q_snprintf(name, sizeof name, "%s%s.HL3", Host_SaveGameDirectory(), level);
    COM_FixSlashes_w34(name);
    pFile = FS34_Open(name, "wb");
    if (!pFile)
        return;
    size = 0;
    for (i = 0; i < pSaveData->tableCount; i++)
        if (pSaveData->pTable[i].flags & W34_FENTTABLE_REMOVED)
            size++;
    FS34_Write(&size, sizeof(int), pFile);
    for (i = 0; i < pSaveData->tableCount; i++)
        if (pSaveData->pTable[i].flags & W34_FENTTABLE_REMOVED)
            FS34_Write(&i, sizeof(int), pFile);
    FS34_Close(pFile);
}

/* 062490: EntityPatchRead - marks the entities listed in <level>.HL3 as removed */
void EntityPatchRead(void *p, const char *level)
{
    w34_saverestore_t *pSaveData = p;
    char name[0x104];
    w20_FileHandle_t pFile;
    int i, size, entityId;

    Q_snprintf(name, sizeof name, "%s%s.HL3", Host_SaveGameDirectory(), level);
    COM_FixSlashes_w34(name);
    pFile = FS34_Open(name, "rb");
    if (!pFile)
        return;
    FS34_Read(&size, sizeof(int), pFile);
    for (i = 0; i < size; i++) {
        FS34_Read(&entityId, sizeof(int), pFile);
        pSaveData->pTable[entityId].flags = W34_FENTTABLE_REMOVED;
    }
    FS34_Close(pFile);
}

/* 061CA0: CL_Save - <level>.HL2: the decals of the level */
void CL_Save(const char *name)
{
    w34_decallist_t decalList[W34_MAX_DECALLIST];
    int decalCount, tag, i;
    w20_FileHandle_t pFile;

    decalCount = DecalListCreate(decalList);
    pFile = FS34_Open(name, "wb");
    if (!pFile)
        return;
    tag = W34_SAVEGAME_TAG;
    FS34_Write(&tag, sizeof(int), pFile);
    tag = W34_SAVEGAME_VERSION;
    FS34_Write(&tag, sizeof(int), pFile);
    FS34_Write(&decalCount, sizeof(int), pFile);
    for (i = 0; i < decalCount; i++) {
        FS34_Write(decalList[i].name, 16, pFile);
        FS34_Write(&decalList[i].entityIndex, sizeof(short), pFile);
        FS34_Write(&decalList[i].depth, 1, pFile);
        FS34_Write(&decalList[i].flags, 1, pFile);
        FS34_Write(decalList[i].position, sizeof(vec3_t), pFile);
    }
    FS34_Close(pFile);
}

/* 061DC0: EntityInit (ecx = pEdict, eax = className) - a fresh entity of the class (its private data released) */
void EntityInit(w26_edict_t *pEdict, int className)
{
    int i;
    void (*pEntityInit)(w26_entvars_t *);

    if (!className)
        Sys_Error("Bad class!!\n");
    if (pEdict->pvPrivateData) {
        if (gNewDLLFunctions)
            gNewDLLFunctions((void *)pEdict);
        free(pEdict->pvPrivateData);
    }
    pEdict->pvPrivateData = NULL;
    pEdict->v.pContainingEntity = pEdict;
    pEdict->v.classname = className;
    for (i = 0; i < g_iextdllMac; i++) {
        pEntityInit = (void (*)(w26_entvars_t *))GetDispatch(pr_strings + className);
        if (pEntityInit) {
            pEntityInit(&pEdict->v);
            return;
        }
    }
}

/* 061680: SaveGamestate - writes the level's entities to SAVE/<map>.HL1 (and .HL2 / .HL3); NULL when the game DLL
 * cannot change level */
void *SaveGamestate(void)
{
    char name[256];
    char *pTableData, *pTokenData, *pTok, *p, c;
    w20_FileHandle_t pFile;
    int i, dataSize, tableSize, tag;
    w26_edict_t *pent;
    w34_saveheader_t header;
    w34_saverestore_t *pSaveData;
    w34_savelightstyle_t light;

    if (!gEntityInterface_ParmsChangeLevel)
        return NULL;
    pSaveData = SaveInit(0);
    Q_snprintf(name, sizeof name, "%s%s.HL1", Host_SaveGameDirectory(), sv_name);
    COM_FixSlashes_w34(name);
    gEntityInterface_ParmsChangeLevel();

    header.version = build_number();
    header.skillLevel = Q_ftol(skill.value);
    header.entityCount = pSaveData->tableCount;
    header.connectionCount = pSaveData->connectionCount;
    header.time = sv_time;
    Q_strncpy_w32(header.skyName, sv_skyname.string, 31);
    header.skyName[31] = 0;
    header.skyColor_r = Q_ftol(sv_skycolor_r.value);
    header.skyColor_g = Q_ftol(sv_skycolor_g.value);
    header.skyColor_b = Q_ftol(sv_skycolor_b.value);
    *(int *)&header.skyVec_x = *(int *)&sv_skyvec_x.value;
    *(int *)&header.skyVec_y = *(int *)&sv_skyvec_y.value;
    *(int *)&header.skyVec_z = *(int *)&sv_skyvec_z.value;
    pSaveData->time = 0.0f;
    Q_strncpy_w32(header.mapName, sv_name, 31);
    header.mapName[31] = 0;
    header.lightStyleCount = 0;
    for (i = 0; i < 64; i++)
        if (sv_lightstyles[i])
            header.lightStyleCount++;
    gEntityInterface_SaveWriteFields(pSaveData, "Save Header", &header, gSaveHeaderDescription, 13);
    *(int *)&pSaveData->time = *(int *)&header.time;

    for (i = 0; i < pSaveData->connectionCount; i++)
        gEntityInterface_SaveWriteFields(pSaveData, "ADJACENCY", &pSaveData->levelList[i], gAdjacencyDescription, 4);
    for (i = 0; i < 64; i++) {
        if (sv_lightstyles[i]) {
            light.index = i;
            Q_strncpy_w32(light.style, sv_lightstyles[i], 63);
            light.style[63] = 0;
            gEntityInterface_SaveWriteFields(pSaveData, "LIGHTSTYLE", &light, gLightstyleDescription, 2);
        }
    }
    for (i = 0; i < sv_num_edicts; i++) {
        pent = &sv_edicts[i];
        pSaveData->currentIndex = i;
        pSaveData->pTable[i].location = pSaveData->size;
        pSaveData->pTable[i].size = 0;
        if (!pent->free) {
            gEntityInterface.pfnSave(pent, pSaveData);
            if (i > 0 && i < svs_maxclients + 1)
                pSaveData->pTable[i].flags |= W34_FENTTABLE_PLAYER;
        }
    }

    tableSize = pSaveData->size;
    pTableData = pSaveData->pCurrentData;
    for (i = 0; i < sv_num_edicts; i++)
        gEntityInterface_SaveWriteFields(pSaveData, "ETABLE", &pSaveData->pTable[i], gEntityTableDescription, 5);
    dataSize = pSaveData->size - tableSize;
    pTokenData = pSaveData->pCurrentData;
    if (pSaveData->pTokens) {
        for (i = 0; i < pSaveData->tokenCount; i++) {
            pTok = pSaveData->pTokens[i];
            if (pTok) {
                do
                    *pSaveData->pCurrentData = *pTok++;
                while (*pSaveData->pCurrentData++);
            } else {
                *pSaveData->pCurrentData = 0;
                pSaveData->pCurrentData++;
            }
        }
    }
    pSaveData->tokenSize = pSaveData->pCurrentData - pTokenData;

    /* FS_CreateDirHierarchy, inlined: every directory of the path */
    for (p = name + 1; *p; p++) {
        c = *p;
        if (c == '/' || c == '\\') {
            *p = 0;
            FS34_CreateDirHierarchy(name);
            *p = c;
        }
    }
    pFile = FS34_Open(name, "wb");
    if (!pFile) {
        Con_Printf("Unable to open save game file %s.", name);
        return NULL;
    }
    tag = W34_SAVEGAME_TAG;
    FS34_Write(&tag, sizeof(int), pFile);
    tag = W34_SAVEGAME_VERSION;
    FS34_Write(&tag, sizeof(int), pFile);
    FS34_Write(&pSaveData->size, sizeof(int), pFile);
    FS34_Write(&pSaveData->tableCount, sizeof(int), pFile);
    FS34_Write(&pSaveData->tokenCount, sizeof(int), pFile);
    FS34_Write(&pSaveData->tokenSize, sizeof(int), pFile);
    FS34_Write(pTokenData, pSaveData->tokenSize, pFile);
    FS34_Write(pTableData, dataSize, pFile);
    FS34_Write(pSaveData->pBaseData, tableSize, pFile);
    FS34_Close(pFile);
    EntityPatchWrite(pSaveData, sv_name);
    Q_snprintf(name, sizeof name, "%s%s.HL2", Host_SaveGameDirectory(), sv_name);
    COM_FixSlashes_w34(name);
    CL_Save(name);
    return pSaveData;
}

/* 061E50: LoadSaveData - reads SAVE/<level>.HL1 into a new SAVERESTOREDATA (NULL if missing or not a level file) */
void *LoadSaveData(const char *level)
{
    char name[0x104];
    char *pszTokenList;
    w20_FileHandle_t pFile;
    int i, size, tokenCount, tokenSize, tableCount, tag;
    w34_saverestore_t *pSaveData;

    Q_snprintf(name, sizeof name, "%s%s.HL1", Host_SaveGameDirectory(), level);
    COM_FixSlashes_w34(name);
    Con_Printf("Loading game from %s...\n", name);
    pFile = FS34_Open(name, "rb");
    if (!pFile) {
        Con_Printf("ERROR: couldn't open.\n");
        return NULL;
    }
    FS34_Read(&tag, sizeof(int), pFile);
    if (tag != W34_SAVEGAME_TAG)
        return NULL;
    FS34_Read(&tag, sizeof(int), pFile);
    if (tag > W34_SAVEGAME_VERSION)
        return NULL;
    FS34_Read(&size, sizeof(int), pFile);
    FS34_Read(&tableCount, sizeof(int), pFile);
    FS34_Read(&tokenCount, sizeof(int), pFile);
    FS34_Read(&tokenSize, sizeof(int), pFile);
    pSaveData = Mem_Calloc(sizeof(w34_saverestore_t) + tableCount * sizeof(w34_entitytable_t) + tokenSize + size, 1);
    pSaveData->tableCount = tableCount;
    pSaveData->tokenCount = tokenCount;
    pSaveData->tokenSize = tokenSize;
    Q_strncpy_w32(pSaveData->szCurrentMapName, level, 31);
    pSaveData->szCurrentMapName[31] = 0;
    pszTokenList = (char *)(pSaveData + 1);
    if (tokenSize > 0) {
        FS34_Read(pszTokenList, pSaveData->tokenSize, pFile);
        if (!pSaveData->pTokens)
            pSaveData->pTokens = Mem_Calloc(tokenCount, sizeof(char *));
        for (i = 0; i < tokenCount; i++) {
            pSaveData->pTokens[i] = *pszTokenList ? pszTokenList : NULL;
            while (*pszTokenList++)
                ;
        }
    }
    pSaveData->pTable = (w34_entitytable_t *)pszTokenList;
    pSaveData->connectionCount = 0;
    pSaveData->size = 0;
    pSaveData->pBaseData = pszTokenList + pSaveData->tableCount * sizeof(w34_entitytable_t);
    pSaveData->pCurrentData = pSaveData->pBaseData;
    pSaveData->bufferSize = size;
    pSaveData->fUseLandmark = 1;
    pSaveData->time = 0.0f;
    *(int *)&pSaveData->vecLandmarkOffset[0] = 0;
    *(int *)&pSaveData->vecLandmarkOffset[1] = 0;
    *(int *)&pSaveData->vecLandmarkOffset[2] = 0;
    gGlobalVariables_pSaveData = pSaveData;
    FS34_Read(pSaveData->pBaseData, size, pFile);
    FS34_Close(pFile);
    return pSaveData;
}

/* Hunk_Alloc as the compiler inlines it in ParseSaveTables: a zeroed block appended to the hunk's block list */
static void *Hunk_AllocBlock_w34(int size)
{
    w34_hunkblock_t *blk = malloc(size + sizeof(w34_hunkblock_t));
    if (blk) {
        blk->prev = NULL;
        blk->next = NULL;
        blk->size = size;
        blk->unk = 0;
    }
    memset(blk + 1, 0, size);
    if (!blk)
        Sys_Error("X_AddBlockToListTail : <block> was NULL!\n");
    if (!g_HunkList.head) {
        g_HunkList.head = blk;
        g_HunkList.tail = blk;
        blk->prev = NULL;
        blk->next = NULL;
    } else {
        g_HunkList.tail->next = blk;
        blk->prev = g_HunkList.tail;
        blk->next = NULL;
        g_HunkList.tail = blk;
    }
    return blk + 1;
}

/* 062110: ParseSaveTables (esi = pSaveData) - the entity table, the save header, the adjacency list and the light
 * styles (into sv.lightstyles when updateGlobals) */
void ParseSaveTables(void *p, w34_saveheader_t *pHeader, int updateGlobals)
{
    w34_saverestore_t *pSaveData = p;
    w34_savelightstyle_t light;
    int i;
    char *s;

    for (i = 0; i < pSaveData->tableCount; i++) {
        gEntityInterface_SaveReadFields(pSaveData, "ETABLE", &pSaveData->pTable[i], gEntityTableDescription, 5);
        pSaveData->pTable[i].pent = NULL;
    }
    pSaveData->pBaseData = pSaveData->pCurrentData;
    pSaveData->size = 0;
    gEntityInterface_SaveReadFields(pSaveData, "Save Header", pHeader, gSaveHeaderDescription, 13);
    pSaveData->connectionCount = pHeader->connectionCount;
    *(int *)&pSaveData->time = *(int *)&pHeader->time;
    pSaveData->fUseLandmark = 1;
    *(int *)&pSaveData->vecLandmarkOffset[0] = 0;
    *(int *)&pSaveData->vecLandmarkOffset[1] = 0;
    *(int *)&pSaveData->vecLandmarkOffset[2] = 0;
    for (i = 0; i < pSaveData->connectionCount; i++)
        gEntityInterface_SaveReadFields(pSaveData, "ADJACENCY", &pSaveData->levelList[i], gAdjacencyDescription, 4);
    if (updateGlobals)
        memset(sv_lightstyles, 0, sizeof sv_lightstyles);
    for (i = 0; i < pHeader->lightStyleCount; i++) {
        gEntityInterface_SaveReadFields(pSaveData, "LIGHTSTYLE", &light, gLightstyleDescription, 2);
        if (updateGlobals) {
            s = Hunk_AllocBlock_w34(strlen(light.style) + 1);
            sv_lightstyles[light.index] = s;
            Q_strncpy_w32(s, light.style, 3);
            s[3] = 0;
        }
    }
}

/* 0625A0: LoadGamestate (ecx = level) - restores the level's entities from SAVE/<level>.HL1 */
int LoadGamestate(const char *level, int createPlayers)
{
    int i;
    w26_edict_t *pent;
    w34_saveheader_t header;
    w34_saverestore_t *pSaveData;
    w34_entitytable_t *pEntInfo;
    w8_cvar_t *pCvar;

    pSaveData = LoadSaveData(level);
    if (!pSaveData)
        return 0;
    ParseSaveTables(pSaveData, &header, 1);
    EntityPatchRead(pSaveData, level);
    Cvar_SetValue("skill", header.skillLevel);
    Q_strncpy_w32(sv_name, header.mapName, 63);
    sv_name[63] = 0;
    pCvar = Cvar_FindVar("sv_skyname");
    if (pCvar)
        Cvar_DirectSet(pCvar, header.skyName);
    Cvar_SetValue("sv_skycolor_r", header.skyColor_r);
    Cvar_SetValue("sv_skycolor_g", header.skyColor_g);
    Cvar_SetValue("sv_skycolor_b", header.skyColor_b);
    Cvar_SetValue("sv_skyvec_x", header.skyVec_x);
    Cvar_SetValue("sv_skyvec_y", header.skyVec_y);
    Cvar_SetValue("sv_skyvec_z", header.skyVec_z);

    for (i = 0; i < pSaveData->tableCount; i++) {
        pEntInfo = &pSaveData->pTable[i];
        pent = NULL;
        if (pEntInfo->classname && pEntInfo->size && !(pEntInfo->flags & W34_FENTTABLE_REMOVED)) {
            if (pEntInfo->id == 0) {
                pent = sv_edicts;
                EntityInit(pent, pEntInfo->classname);
            } else if (pEntInfo->id < svs_maxclients + 1) {
                if (!(pEntInfo->flags & W34_FENTTABLE_PLAYER))
                    Sys_Error("ENTITY IS NOT A PLAYER: %d\n", i);
                pent = W32_CL(pEntInfo->id - 1)->edict;
                if (createPlayers && pent)
                    EntityInit(pent, pEntInfo->classname);
                else
                    pent = NULL;
            } else {
                pent = CreateNamedEntity(pEntInfo->classname);
            }
        }
        pEntInfo->pent = pent;
    }
    for (i = 0; i < pSaveData->tableCount; i++) {
        pEntInfo = &pSaveData->pTable[i];
        pent = pEntInfo->pent;
        pSaveData->currentIndex = i;
        pSaveData->size = pEntInfo->location;
        pSaveData->pCurrentData = pSaveData->pBaseData + pEntInfo->location;
        if (pent) {
            if (gEntityInterface.pfnRestore(pent, pSaveData, 0) < 0) {
                pSaveData->pTable[i].pent = NULL;
                ED_Free(pent);
            } else {
                SV_LinkEdict(pent, 0);
            }
        }
    }
    SaveExit(pSaveData);
    sv_time = header.time;
    return 1;
}

/* 062870: EntryInTable (eax = pSaveData, ebx = pMapName, ecx = index) - the next adjacency entry for the map */
int EntryInTable(void *p, const char *pMapName, int index)
{
    w34_saverestore_t *pSaveData = p;
    int i;
    for (i = index + 1; i < pSaveData->connectionCount; i++)
        if (!strcmp(pSaveData->levelList[i].mapName, pMapName))
            return i;
    return -1;
}

/* 0628D0: LandmarkOrigin (edx = pLandmarkName) - the landmark's origin from the adjacency list (or 0 0 0) */
void LandmarkOrigin(void *p, float *output, const char *pLandmarkName)
{
    w34_saverestore_t *pSaveData = p;
    int i;
    for (i = 0; i < pSaveData->connectionCount; i++) {
        if (!strcmp(pSaveData->levelList[i].landmarkName, pLandmarkName)) {
            ((int *)output)[0] = ((int *)pSaveData->levelList[i].vecLandmarkOrigin)[0];
            ((int *)output)[1] = ((int *)pSaveData->levelList[i].vecLandmarkOrigin)[1];
            ((int *)output)[2] = ((int *)pSaveData->levelList[i].vecLandmarkOrigin)[2];
            return;
        }
    }
    ((int *)output)[0] = 0;
    ((int *)output)[1] = 0;
    ((int *)output)[2] = 0;
}

/* 062960: EntityInSolid (eax = pent) - is the centre of the entity's box in solid (not for followers of a client) */
int EntityInSolid(w26_edict_t *pent)
{
    vec3_t point;
    int contents, c;

    if (pent->v.movetype == MOVETYPE_FOLLOW && pent->v.aiment && (pent->v.aiment->v.flags & FL_CLIENT))
        return 0;
    point[0] = (pent->v.absmax[0] + pent->v.absmin[0]) * 0.5;
    point[1] = (pent->v.absmax[1] + pent->v.absmin[1]) * 0.5;
    point[2] = (pent->v.absmax[2] + pent->v.absmin[2]) * 0.5;
    sv_groupmask = pent->v.groupinfo;
    contents = SV_HullPointContents((byte *)sv_worldmodel + 0xD0, 0, point);
    if (contents <= -9 && contents >= -14)
        contents = -3;
    else if (contents == -2)
        return 1;
    c = SV_LinkContents(sv_areanodes, point);
    if (c != -1)
        contents = c;
    return contents == -2;
}

/* 062A30: CreateEntityList (edi = pSaveData) - creates the entities of an adjacent level that move into this one;
 * returns how many moved */
int CreateEntityList(void *p, int levelMask)
{
    w34_saverestore_t *pSaveData = p;
    int i, active, movedCount = 0, num;
    w26_edict_t *pent;
    w34_entitytable_t *pEntInfo;

    for (i = 0; i < pSaveData->tableCount; i++) {
        pEntInfo = &pSaveData->pTable[i];
        pent = NULL;
        if (pEntInfo->classname && pEntInfo->size && pEntInfo->id > 0) {
            active = (pEntInfo->flags & levelMask) ? 1 : 0;
            if (pEntInfo->id < svs_maxclients + 1) {
                pent = W32_CL(pEntInfo->id - 1)->edict;
                if (active) {
                    if (!(pEntInfo->flags & W34_FENTTABLE_PLAYER))
                        Sys_Error("ENTITY IS NOT A PLAYER: %d\n", i);
                    if (W32_CL(pSaveData->pTable[i].id - 1)->active && pent)
                        EntityInit(pent, pEntInfo->classname);
                    else
                        pent = NULL;
                }
            } else if (active) {
                pent = CreateNamedEntity(pEntInfo->classname);
            }
        }
        pSaveData->pTable[i].pent = pent;
    }
    for (i = 0; i < pSaveData->tableCount; i++) {
        pEntInfo = &pSaveData->pTable[i];
        pent = pEntInfo->pent;
        pSaveData->currentIndex = i;
        pSaveData->size = pEntInfo->location;
        pSaveData->pCurrentData = pSaveData->pBaseData + pEntInfo->location;
        if (pent && (pEntInfo->flags & levelMask)) {
            if (pEntInfo->flags & W34_FENTTABLE_GLOBAL) {
                gEntityInterface.pfnRestore(pent, pSaveData, 1);
                ED_Free(pent);
            } else {
                num = (unsigned int)((byte *)pent - (byte *)sv_edicts) / sizeof(w26_edict_t);
                if (num < 0 || num >= sv_num_edicts)
                    Sys_Error("NUM_FOR_EDICT: bad pointer");
                if (gEntityInterface.pfnRestore(pent, pSaveData, 0) < 0) {
                    ED_Free(pent);
                } else {
                    SV_LinkEdict(pent, 0);
                    if (!(pSaveData->pTable[i].flags & W34_FENTTABLE_PLAYER) && EntityInSolid(pent)) {
                        ED_Free(pent);
                    } else {
                        movedCount++;
                        pSaveData->pTable[i].flags = W34_FENTTABLE_REMOVED;
                    }
                }
            }
        }
    }
    return movedCount;
}

/* 062C30: LoadAdjacentEntities - brings the entities of the adjacent levels that crossed into this level */
void LoadAdjacentEntities(const char *pOldLevel, const char *pLandmarkName)
{
    w34_saveheader_t header;
    w34_saverestore_t currentLevelData, *pSaveData;
    int i, test, flags, index, movedCount = 0;
    vec3_t landmarkOrigin;

    memset(&currentLevelData, 0, sizeof currentLevelData);
    gGlobalVariables_pSaveData = &currentLevelData;
    gEntityInterface_ParmsChangeLevel();
    for (i = 0; i < currentLevelData.connectionCount; i++) {
        for (test = 0; test < i; test++)
            if (!strcmp(currentLevelData.levelList[i].mapName, currentLevelData.levelList[test].mapName))
                break;
        if (test < i)
            continue;
        pSaveData = LoadSaveData(currentLevelData.levelList[i].mapName);
        if (!pSaveData)
            continue;
        ParseSaveTables(pSaveData, &header, 0);
        EntityPatchRead(pSaveData, currentLevelData.levelList[i].mapName);
        pSaveData->time = sv_time;
        pSaveData->fUseLandmark = 1;
        flags = 0;
        LandmarkOrigin(&currentLevelData, landmarkOrigin, pLandmarkName);
        LandmarkOrigin(pSaveData, pSaveData->vecLandmarkOffset, pLandmarkName);
        pSaveData->vecLandmarkOffset[0] = landmarkOrigin[0] - pSaveData->vecLandmarkOffset[0];
        pSaveData->vecLandmarkOffset[1] = landmarkOrigin[1] - pSaveData->vecLandmarkOffset[1];
        pSaveData->vecLandmarkOffset[2] = landmarkOrigin[2] - pSaveData->vecLandmarkOffset[2];
        if (!strcmp(currentLevelData.levelList[i].mapName, pOldLevel))
            flags |= W34_FENTTABLE_PLAYER;
        index = -1;
        while ((index = EntryInTable(pSaveData, sv_name, index)) >= 0)
            flags |= 1 << index;
        if (flags)
            movedCount = CreateEntityList(pSaveData, flags);
        if (movedCount)
            EntityPatchWrite(pSaveData, currentLevelData.levelList[i].mapName);
        SaveExit(pSaveData);
    }
    gGlobalVariables_pSaveData = NULL;
}

/* 064720: Host_EndSection - the end of a training / logo / demo section: back to the menu (disconnect) */
void Host_EndSection(const char *pszSection)
{
    giActive = 2;
    giSubState5EF188 = 1;
    giStateInfo = 1;
    if (!pszSection || !*pszSection) {
        Con_Printf(" endsection with no arguments\n");
    } else if (!Q_strncasecmp("_oem_end_training", pszSection, 99999)) {
        giStateInfo = 1;
    } else if (!Q_strncasecmp("_oem_end_logo", pszSection, 99999)) {
        giStateInfo = 2;
    } else if (!Q_strncasecmp("_oem_end_demo", pszSection, 99999)) {
        giStateInfo = 3;
    }
    Cbuf_AddText("\ndisconnect\n");
}
