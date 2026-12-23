/* host_cmd_w32.c - host_cmd.c (agent w32): the map commands and the Xbox map list */
#include "w32.h"

static const char *const w32_maps[W32_NUMMAPS] = {
    "de_airstrip", "de_aztec", "de_chateau", "de_cbble", "de_corruption", "de_dust", "de_dust2", "de_fastline",
    "cs_havana", "de_inferno", "cs_italy", "cs_miami", "cs_militia", "cs_office", "de_piranesi", "de_prodigy",
    "de_stadium", "de_tides", "de_truth", "de_vostok",
};

/* 05F830: Map_IndexForName - the map's place in the Xbox map list, -1 if it is not there */
int Map_IndexForName(const char *name)
{
    int i;
    if (!name)
        return -1;
    for (i = 0; i < W32_NUMMAPS; i++)
        if (!stricmp(name, w32_maps[i]))
            return i;
    return -1;
}

/* 05FA20: Map_NameForIndex - copies the list's map name (empty when out of range) */
void Map_NameForIndex(char *out, int index)
{
    if ((unsigned)index > W32_NUMMAPS - 1) {
        out[0] = 0;
        return;
    }
    strcpy(out, w32_maps[index]);
}

/* 05FCE0: Map_PickRandom - another map of the list, at random (not cs_office / de_inferno unless available) */
void Map_PickRandom(const char *current, char *out)
{
    int cur = Map_IndexForName(current), i;
    do
        i = Q_ftol((xreal)rand() * (float)(1.0 / 32767) * 20.0f);
    while (i == W32_NUMMAPS || i == cur || (!g_LaunchSetting0 && i == 13) || (!g_LaunchSetting1 && i == 9));
    Map_NameForIndex(out, i);
}

/* 05F750: Host_WriteReleaseMap - restarts the game into the map: "+map <name>" in Z:\releasemap.txt, then a relaunch
 * (launch data type 4) */
void Host_WriteReleaseMap(const char *mapname)
{
    char cmd[256];
    struct { int dwID; byte data[0x200]; int x204; byte rest[0xC00 - 0x208]; } ld;
    w8_FILE *f;
    if (!PF_IsMapValid_I(mapname))
        return;
    remove("T:\\releasemap.txt");
    f = fopen("Z:\\releasemap.txt", "wb");
    Q_snprintf(cmd, sizeof cmd, "+map %s\n", mapname);
    cmd[255] = 0;
    fwrite(cmd, strlen(cmd) + 1, 1, f);
    fclose(f);
    memset(&ld, 0, sizeof ld);
    ld.dwID = 4;
    ld.x204 = 0;
    Sys_RelaunchGame(&ld);
}

/* 05F520: Host_Map - shuts the server down and spawns mapName (loadGame: from the saved state) */
void Host_Map(qboolean bIsDemo, const char *mapstring, const char *mapName, qboolean loadGame)
{
    char *d;
    const char *s;
    int n, i;
    (void)bIsDemo;
    Host_ShutdownServer(0);
    key_dest = 0;   /* key_game */
    SCR_BeginLoadingPlaque();
    LoadScreen_SetText(mapName, 1);
    LoadScreen_Init();
    Unk_0C3E90(mapName);
    if (!loadGame) {
        S_StopAllSounds(g_553ED8);   /* Host_ClearGameState */
        ((void (*)(void))gEntityInterface.pfnResetGlobalState)();
        SV_InactivateClients();
        svs_serverflags = 0;
    }
    d = cls_mapstring;   /* Q_strncpy(cls.mapstring, mapstring, 63), inlined */
    s = mapstring;
    n = 63;
    if (*s) {
        do {
            if (n-- == 0)
                break;
            *d++ = *s++;
        } while (*s);
        if (n > 0)
            *d = 0;
    } else
        *d = 0;
    cls_mapstring[63] = 0;
    if (!SV_SpawnServer(mapName, NULL))
        return;
    if (loadGame) {
        if (!LoadGamestate(mapName, 1))
            ED_LoadFromFile(*(char **)((byte *)sv_worldmodel + 0x180));   /* SV_LoadEntities */
        sv_paused = 1;
        sv_loadgame = 1;
        SV_ActivateServer(0);
    } else {
        ED_LoadFromFile(*(char **)((byte *)sv_worldmodel + 0x180));
        SV_ActivateServer(1);
        if (!sv_active)
            return;
        if (cls_state) {
            cls_spawnparms[0] = 0;
            for (i = 2; i < Cmd_Argc(); i++) {
                strncat(cls_spawnparms, Cmd_Argv(i), sizeof cls_spawnparms - 1 - strlen(cls_spawnparms));
                strncat(cls_spawnparms, " ", sizeof cls_spawnparms - 1 - strlen(cls_spawnparms));
            }
        }
    }
    if (sv_gpNewUserMsgs) {
        if (!sv_gpUserMsgs)
            sv_gpUserMsgs = sv_gpNewUserMsgs;
        else {
            w32_usermsg_t *p = sv_gpUserMsgs;
            while (p->next)
                p = p->next;
            p->next = sv_gpNewUserMsgs;
        }
        sv_gpNewUserMsgs = NULL;
    }
    if (cls_state)
        Cmd_ExecuteString(1, "connect local");
}
