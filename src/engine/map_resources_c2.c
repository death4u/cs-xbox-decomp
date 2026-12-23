/* map_resources_c2.c - the .xpr files (textures) that belong to a map, to the loading screen and to the pie menus, the player models of a
 * map, and the decals that are always needed (decompiled from default.xbe) */
#include "../ui/ingame_c2.h"
#include "loadscreen_c2.h"
void Sys_Error(const char *format, ...);
int strcmp(const char *a, const char *b);
int wcscmp(const wchar16 *a, const wchar16 *b);
#include "xbox_memory_c2.h"
#include "com_loadfile_c2.h"
GLOBAL(int, g_bLauncherUI);                     /* 551854 */
typedef struct { byte map[0x20]; } LanguageMap;
GLOBAL(LanguageMap, g_LangNames);               /* 553850 */
GLOBAL(byte, g_ExportPrecacheList[]);           /* 553E78 */
GLOBAL(char *, g_pszDetailTextures);            /* 5520A0: "<map>_detail.xpr" */
GLOBAL(char *, g_pszPlayerModels[3]);           /* 5430D8: "models/player.mdl", a terrorist and a counter-terrorist for this map */
GLOBAL(char *, g_pszHostageModel);              /* 5520C4 */
GLOBAL(char, g_szLoadPictureFile[2][256]);      /* 5520D0: files of the loading picture */
GLOBAL(char, g_szLastMapInFile[]);              /* 5266E0 */
GLOBAL(char, g_progressText[]);                 /* 526AE8 */
GLOBAL(byte, g_bPlumRugOfDoom);                 /* 551E74: a joke for the player of that name */
GLOBAL(int, loadscreen_count);                  /* 37A5B8 */
GLOBAL(void *, g_pDecalWad);                    /* 551930 */
GLOBAL(void *, g_pfnFreeFileHook);              /* 378604 */
GLOBAL(byte, g_bRunningFromDVD);                /* 552060 */
/* pie menus: two buffers for their textures, used by turns */
enum { PIE_BUFFER_SIZE = 0x104000 };
GLOBAL(CString, g_PieNames[2]);                 /* 385378: of the menus that are loaded */
GLOBAL(byte *, g_PieBuffers[2]);                /* 5522D0: and their buffers */
GLOBAL(unsigned, g_iPieCount);                  /* 5522D8 */
GLOBAL(byte *, g_PieFreeBuffers[2]);            /* 553ED0 */
GLOBAL(int, g_iPieFreeCount);                   /* 37A5F0 */
GLOBAL(byte, g_526CEC);
CString *LanguageMap_Get(LanguageMap *self, const int *language);
CString *MStr_ConcatCS(CString *result, const char *a, const CString *b);
CString *MStr_ConcatSC(CString *result, const CString *a, const char *b);
CString *MStr_Concat(CString *result, const CString *a, const CString *b);
int MStr_Compare(const CString *self, unsigned position, unsigned count, const char *text, unsigned length);
int GetFileAttributes_xb(const char *name);
void *ExportPrecacheList_Load(void *self, const char *fileName, byte *buffer, unsigned bufferSize);
void ExportPrecacheList_Unload(void *self, const char *fileName);
char *COM_ParseFile(char *data, char *token);
void D3DDevice_Clear(int count, const void *rects, int flags, int color, float z, int stencil);
void D3DDevice_Swap(int flags);
int UTIL_FindEntityInMap(const char *name, float *origin, float *angles);
int Draw_DecalIndexFromName(const char *name);              /* 043310 */
int Draw_DecalIndex(int decal);                             /* 043110: its place in the .wad file */
void Draw_CacheWadPreload(void *wad, const int *list, int count);   /* 043640 (ecx = count): Draw_CacheGetList, same order */
void DetailTexture_CreateDefault(void);                     /* 0136A0 (a grey one, once) */
void DetailTexture_LoadMap(const char *mapname);            /* 013C60 (which textures of the map have details) */
void Water_Init(void);                                      /* 0152D0 (the water with a pixel shader, once) */
void CL_ExecLightConfig(const char *mapname);
char *PlayerModels_FindMap(char *data, const char *mapname);
void PlayerModels_Load(void);
void R_CacheDecals(void);
void LoadScreen_LoadPicture(const char *mapname, int number);
void LoadScreen_Hide(void);
void XPR_LoadByName(const char *name);
void XPR_UnloadByName(const char *name);
void XPR_UnloadCharacters(const char *mapname);

/* 0C2860: PlayerModels_FindMap - the text behind the name of the map */
char *PlayerModels_FindMap(char *data, const char *mapname)
{
    char token[1024];
    for (data = COM_ParseFile(data, token); data; data = COM_ParseFile(data, token)) {
        if (!strcmp(token, mapname)) return data;
        strcpy_(g_szLastMapInFile, token);
    }
    return NULL;
}

/* 0C37E0: PlayerModels_Load - playermodels.txt: "map terrorist counter-terrorist", for a cs_ map also the hostage */
void PlayerModels_Load(void)
{
    char token[128];
    char *text, *data;
    int length;
    g_pszPlayerModels[0] = "models/player.mdl";
    text = (char *)COM_LoadFile_inl("playermodels.txt", LOADFILE_MALLOC, &length);
    if (g_pszPlayerModels[1]) free(g_pszPlayerModels[1]);
    if (g_pszPlayerModels[2]) free(g_pszPlayerModels[2]);
    if (text) {
        data = PlayerModels_FindMap(text, g_pszLevelName);
        if (data) {
            data = COM_ParseFile(data, token);
            g_pszPlayerModels[1] = X_StrDup(token);
            data = COM_ParseFile(data, token);
            g_pszPlayerModels[2] = X_StrDup(token);
            if (g_pszLevelName[0] == 'c' && g_pszLevelName[1] == 's' && g_pszLevelName[2] == '_') {
                COM_ParseFile(data, token);
                g_pszHostageModel = X_StrDup(token);
            }
        }
        ((void (*)(char **))g_pfnFreeFileHook)(&text);
        if (text) free(text);
        if (g_pszPlayerModels[1]) return;       /* sic: a freed pointer, if the map is not in the file and had models before */
    }
    sprintf(token, "models/player/default/arctic.mdl");
    g_pszPlayerModels[1] = X_StrDup(token);
    sprintf(token, "models/player/default/sas.mdl");
    g_pszPlayerModels[2] = X_StrDup(token);
}

/* 0C3B10: R_CacheDecals - loads the usual decals now if the map can be played */
void R_CacheDecals(void)
{
    static const char *const names[] = { "{shot1", "{shot2", "{shot3", "{shot4", "{shot5", "{scorch1", "{scorch2", "{blood1", "{blood2", "{blood3",
        "{blood4", "{blood5", "{blood6", "}sitea", "}arrow2d", "}siteb", "}arrow2c", "{target2" };
    enum { COUNT = sizeof names / sizeof names[0] };
    int list[COUNT], i;
    vec3_t origin, angles;
    if (!UTIL_FindEntityInMap("info_player_start", origin, angles) && !UTIL_FindEntityInMap("info_player_deathmatch", origin, angles) &&
        !UTIL_FindEntityInMap("info_player_coop", origin, angles)) return;
    for (i = 0; i < COUNT; i++) list[i] = Draw_DecalIndex(Draw_DecalIndexFromName(names[i]));
    Draw_CacheWadPreload(g_pDecalWad, list, COUNT);
}

/* 0C3D00: LoadScreen_LoadPicture - "de_dust-1.xpr": the map may also be named without cs_ or de_ */
void LoadScreen_LoadPicture(const char *mapname, int number)
{
    static const char *const formats[] = { "D:\\media\\textures\\%s\\loadscreens\\%s-%d.xpr", "D:\\media\\textures\\%s\\loadscreens\\cs_%s-%d.xpr",
        "D:\\media\\textures\\%s\\loadscreens\\de_%s-%d.xpr" };
    char *path = g_szLoadPictureFile[number - 1];
    int i, language;
    for (i = 0; i < 3; i++) {
        language = GetLanguage_xb();
        sprintf(path, formats[i], CString_Text(LanguageMap_Get(&g_LangNames, &language)), mapname, number);
        if (ExportPrecacheList_Load(g_ExportPrecacheList, path, NULL, 0)) return;
    }
}

/* 0C3DF0: LoadScreen_Hide - a black screen; the pictures are not needed any more */
void LoadScreen_Hide(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        D3DDevice_Clear(0, NULL, 0xF3, 0, 1, 0);
        D3DDevice_Swap(0);
    }
    for (i = 0; i < 2; i++) if (g_szLoadPictureFile[i][0]) ExportPrecacheList_Unload(g_ExportPrecacheList, g_szLoadPictureFile[i]);
    g_iLevelPicture = -1;
}

/* 0C3E90: XPR_LoadMapTextures - frees what belongs to the last map; NULL: it is the same map, or there is no such file */
void *XPR_LoadMapTextures(const char *mapname)
{
    void *textures;
    char *name;
    int i;
    if (!mapname) return NULL;
    DetailTexture_CreateDefault();
    if (!strcmp(mapname, "de_aztec") || !strcmp(mapname, "de_piranesi")) Water_Init();
    g_bPlumRugOfDoom = !wcscmp(u"PlumRugOfDoom", g_ProfileState.name);
    if (g_pszLevelName) {
        if (!strcmp(mapname, g_pszLevelName)) return NULL;
        XPR_UnloadByName(g_pszLevelName);
        free((char *)g_pszLevelName);
        if (g_pszDetailTextures) {
            XPR_UnloadByName(g_pszDetailTextures);
            free(g_pszDetailTextures);
        }
        XPR_UnloadCharacters(g_pszLevelName);   /* sic: already freed */
        for (i = 0; i < 3; i++) {
            if (g_pszPlayerModels[i]) free(g_pszPlayerModels[i]);
            g_pszPlayerModels[i] = NULL;
        }
    }
    LoadScreen_LoadPicture(mapname, 1);
    LoadScreen_Draw();
    if (loadscreen_count < 0) loadscreen_count = 0;
    sprintf(g_progressText, "PROGRESS BAR: changed status text to %s\n", "#GameUI_StartingServer");
    g_pszLevelName = name = malloc(strlen_(mapname) + 64);
    sprintf(name, "d:\\media\\textures\\%s.xpr", mapname);
    textures = ExportPrecacheList_Load(g_ExportPrecacheList, g_pszLevelName, NULL, 0);
    strcpy_(name, mapname);
    g_pszDetailTextures = malloc(strlen_(mapname) + 64);
    sprintf(g_pszDetailTextures, "d:\\media\\textures\\%s_detail.xpr", mapname);
    ExportPrecacheList_Load(g_ExportPrecacheList, g_pszDetailTextures, NULL, 0);
    sprintf(g_pszDetailTextures, "%s_detail.xpr", mapname);
    DetailTexture_LoadMap(mapname);
    CL_ExecLightConfig(mapname);
    PlayerModels_Load();
    LoadScreen_LoadPicture(mapname, 2);
    return textures;
}

/* 0C40B0: XPR_LoadByName */
void XPR_LoadByName(const char *name)
{
    char path[128];
    sprintf(path, "d:\\media\\textures\\%s.xpr", name);
    ExportPrecacheList_Load(g_ExportPrecacheList, path, NULL, 0);
}

/* 0C4110: XPR_UnloadByName */
void XPR_UnloadByName(const char *name)
{
    char path[128];
    sprintf(path, "d:\\media\\textures\\%s.xpr", name);
    ExportPrecacheList_Unload(g_ExportPrecacheList, path);
}

/* 0C4170: XPR_UnloadCharacters */
void XPR_UnloadCharacters(const char *mapname)
{
    char path[128];
    sprintf(path, "d:\\media\\textures\\%s_characters.xpr", mapname);
    ExportPrecacheList_Unload(g_ExportPrecacheList, path);
}

/* the textures of a pie menu: "D:\CacheTree-English\media\piemenuui\buy.xpr", or from the copy in the cache partition */
static void PieMenu_GetPath(CString *path, const CString *name)
{
    CString folder, a, b;
    CString_Init(path);
    if (!g_bRunningFromDVD) {
        int language = GetLanguage_xb();
        CString whole;
        MStr_ConcatCS(&folder, "D:\\CacheTree-", LanguageMap_Get(&g_LangNames, &language));
        MStr_ConcatSC(&a, &folder, "\\media\\piemenuui\\");
        MStr_Concat(&b, &a, name);
        MStr_AssignSub(path, MStr_ConcatSC(&whole, &b, ".xpr"), 0, ~0u);
        CString_Free(&whole);
        CString_Free(&b);
        CString_Free(&a);
        CString_Free(&folder);
        if (!g_bRunningFromDVD && GetFileAttributes_xb(CString_Text(path)) != -1) return;
    }
    MStr_ConcatCS(&a, "Z:\\media\\piemenuui\\", name);
    MStr_AssignSub(path, MStr_ConcatSC(&b, &a, ".xpr"), 0, ~0u);
    CString_Free(&b);
    CString_Free(&a);
}

/* 0C41D0: UI_LoadScreenResources - returns the resource, or its buffer if this menu was loaded already */
void *UI_LoadScreenResources(const char *screenName)
{
    CString name, path, text;
    void *result = NULL;
    unsigned i;
    CString_Init(&name);
    StdString_Assign(&name, screenName, strlen_(screenName));
    PieMenu_GetPath(&path, &name);
    g_526CEC = TRUE;
    if (g_bLauncherUI) {
        result = ExportPrecacheList_Load(g_ExportPrecacheList, CString_Text(&path), NULL, 0);
    } else {
        for (i = 0; i < g_iPieCount; i++)
            if (!MStr_Compare(&g_PieNames[i], 0, g_PieNames[i].size, CString_Text(&name), name.size)) break;
        if (i < g_iPieCount) {
            result = g_PieBuffers[i];
        } else if (g_iPieFreeCount) {
            byte *buffer = g_PieFreeBuffers[g_iPieFreeCount - 1];
            result = ExportPrecacheList_Load(g_ExportPrecacheList, CString_Text(&path), buffer, PIE_BUFFER_SIZE);
            if (result) {
                g_iPieFreeCount--;
                MStr_AssignSub(&g_PieNames[g_iPieCount], &name, 0, ~0u);
                g_PieBuffers[g_iPieCount++] = buffer;
            }
        } else {
            CString_Init(&text);
            StdString_Assign(&text, "Ran out of free pie menu caches\n", 32);
            for (i = 0; i < g_iPieCount; i++) {
                MStr_AppendPtr(&text, "Old pie: ", 9);
                MStr_AppendSub(&text, &g_PieNames[i], 0, ~0u);
                MStr_AppendPtr(&text, "\n", 1);
            }
            MStr_AppendPtr(&text, "New pie: ", 9);
            MStr_AppendPtr(&text, screenName, strlen_(screenName));
            MStr_AppendPtr(&text, "\n", 1);
            Sys_Error(CString_Text(&text), 1);
            result = ExportPrecacheList_Load(g_ExportPrecacheList, CString_Text(&path), NULL, 0);
            CString_Free(&text);
        }
    }
    CString_Free(&path);
    CString_Free(&name);
    return result;
}

/* 0C4770: UI_FreeScreenResources */
void UI_FreeScreenResources(const char *screenName)
{
    CString name, path;
    unsigned i;
    CString_Init(&name);
    StdString_Assign(&name, screenName, strlen_(screenName));
    PieMenu_GetPath(&path, &name);
    ExportPrecacheList_Unload(g_ExportPrecacheList, CString_Text(&path));
    for (i = 0; i < g_iPieCount; i++) {
        if (MStr_Compare(&g_PieNames[i], 0, g_PieNames[i].size, CString_Text(&name), name.size)) continue;
        g_PieFreeBuffers[g_iPieFreeCount++] = g_PieBuffers[i];
        for (g_iPieCount--; i < g_iPieCount; i++) {
            MStr_AssignSub(&g_PieNames[i], &g_PieNames[i + 1], 0, ~0u);
            g_PieBuffers[i] = g_PieBuffers[i + 1];
        }
    }
    CString_Free(&path);
    CString_Free(&name);
}
