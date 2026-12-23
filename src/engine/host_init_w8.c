/* host_init_w8.c - Host_Init (GoldSrc host.c) of the Xbox engine and the memory block lists (agent w8) */
#include "startup_w8.h"

/* 0C86F0: X_AddBlockToListTail (esi = block, edi = list) */
void X_AddBlockToListTail(xblock_t *block, xblocklist_t *list)
{
    if (!block) Sys_Error("X_AddBlockToListTail : <block> was NULL!\n");
    if (list != &g_xblocks[0] && list != &g_xblocks[1] && list != &g_xblocks[2] && list != &g_xblocks[3])
        Sys_Error("X_AddBlockToListTail : <list> was invalid!\n");
    if (!list->head) {
        list->head = block;
        list->tail = block;
        block->prev = 0;
        block->next = 0;
        return;
    }
    list->tail->next = block;
    block->prev = list->tail;
    block->next = 0;
    list->tail = block;
}

/* 05D9E0: Host_Init (eax = parms) */
int Host_Init(quakeparms_t *parms)
{
    byte *pal;
    short *dst;
    int i, level;
    xblock_t *blk;
    cvar_t_w8 *v;
    realtime = g_w8_zero_d;
    host_parms = *parms;
    com_argc = parms->argc;
    com_argv = parms->argv;
    Memory_Init();
    Host_Init_101DE0();
    Cvar_RegisterVariable(&console);
    if (COM_CheckParm("-lockscoreboard")) g_bLockScoreboard = 1;
    if (COM_CheckParm("-console") || COM_CheckParm("-toconsole") || COM_CheckParm("-dev")) Cvar_DirectSet(&console, "1.0");
    Host_InitLocal();
    if (COM_CheckParm("-dev")) Cvar_SetValue("developer", 1.0f);
    Cbuf_Init();
    Cmd_Init();
    /* Cvar_Init */
    cvar_count = 0;
    Cmd_AddCommand("cvarlist", Cvar_CvarList_f);
    V_Init();
    /* Chase_Init */
    Cvar_RegisterVariable(&chase_back);
    Cvar_RegisterVariable(&chase_up);
    Cvar_RegisterVariable(&chase_right);
    Cvar_RegisterVariable(&chase_active);
    Cvar_RegisterVariable(&com_filewarning);
    COM_Init();
    HPAK_Init();
    Key_Init();
    Con_Init();
    Decal_Init();
    memset(g_4253F0, 0xFF, sizeof(int) * 0x100);
    NET_Init();
    /* Netchan_Init */
    Cvar_RegisterVariable(&net_log);
    Cvar_RegisterVariable(&net_showpackets);
    Cvar_RegisterVariable(&net_showdrop);
    Cvar_RegisterVariable(&net_chokeloop);
    Cvar_RegisterVariable(&net_drawslider);
    DELTA_Init();
    SV_Init();
    Host_Version();
    R_InitTextures();
    for (i = 0; i < 5; i++) g_43EB9C[i] = 0;
    if (cls_state) {
        pal = COM_LoadFile("gfx/palette.lmp", 1, 0);
        if (!pal) Sys_Error("Host_Init: Couldn't load gfx/palette.lmp");
        host_basepal = Hunk_Alloc(0x800);
        dst = (short *)host_basepal;
        for (i = 0; i < 256; i++, dst += 4) {
            /* stored b, g, r, 0 (sign-extended bytes, as the original) */
            dst[0] = (signed char)pal[3 * i + 2];
            dst[1] = (signed char)pal[3 * i + 1];
            dst[2] = (signed char)pal[3 * i + 0];
            dst[3] = 0;
        }
        GL_Init();
        PM_Init(g_clmove);
        VGui_Startup();
        g_5518C0 = 0;
        ClientDLL_Init();
        Cvar_RegisterVariable(&gl_ztrick);
        Cvar_RegisterVariable(&vid_d3d);
        v = Cvar_FindVar("vid_d3d");
        if (v) Cvar_DirectSet(v, "1");
        Cvar_RegisterVariable(&gl_d3dflip);
        Cmd_AddCommand("gl_log", GL_Log_f);
        Draw_Init();
        SCR_Init();
        R_Init();
        if (g_37B0EC) {
            g_5526B4 = 1;
            g_5DD740 = Hunk_Alloc(0x9000);
            g_5DD744 = 0;
        }
        memset(g_5D8F40, 0, sizeof(int) * 0x1200);
        Host_Init_101AE0();
        g_438A20 = 0;
        CL_Init();
    } else {
        Cvar_RegisterVariable(&suitvolume);
    }
    Cbuf_InsertText("exec valve.rc\n");
    Host_ClearState_B6E40();
    /* Hunk_AllocName(0, "-HOST_HUNKLEVEL-"); host_hunklevel = Hunk_LowMark() on the Xbox's block lists */
    blk = malloc(sizeof(xblock_t));
    if (blk) { blk->prev = 0; blk->next = 0; blk->size = 0; blk->data = 0; }
    X_AddBlockToListTail(blk, &g_xblocks[1]);
    level = 0;
    for (blk = g_xblocks[1].head; blk; blk = blk->next) level += blk->size;
    host_hunklevel = level;
    giActive = 1;
    scr_skipupdate = 0;
    CheckGore();
    host_initialized = 1;
    return 1;
}

/* 0C8EE0: Hunk_Alloc (eax = size): zeroed memory in a block on the hunk list */
void *Hunk_Alloc(int size)
{
    xblock_t *blk = malloc(size + sizeof(xblock_t));
    byte *p;
    unsigned int i;
    if (blk) { blk->prev = 0; blk->next = 0; blk->size = size; blk->data = 0; }
    p = (byte *)(blk + 1);
    for (i = 0; i < ((unsigned int)size >> 2); i++) ((int *)p)[i] = 0;
    for (i = 0; i < ((unsigned int)size & 3); i++) p[(size & ~3) + i] = 0;
    X_AddBlockToListTail(blk, &g_xblocks[1]);
    return blk + 1;
}

/* 05D710: CheckGore (the Xbox build always allows violence) */
void CheckGore(void)
{
    char szSubKey[128];
    sprintf(szSubKey, "Software\\Valve\\%s\\Settings", gamename);
    Cvar_SetValue("violence_hblood", 1.0f);
    Cvar_SetValue("violence_hgibs", 1.0f);
    Cvar_SetValue("violence_ablood", 1.0f);
    Cvar_SetValue("violence_agibs", 1.0f);
}
