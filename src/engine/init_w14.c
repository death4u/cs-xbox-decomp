/* init_w14.c - the subsystem start-up functions Host_Init calls (agent w14): host.c's Host_InitLocal, view.c's V_Init,
 * common.c's COM_Init, hashpak.c's HPAK_Init, keys.c's Key_Init, console.c's Con_Init, delta.c's DELTA_Init,
 * r_misc's R_InitTextures */
#include "w14.h"

/* 05BE30: Host_InitLocal */
void Host_InitLocal(void)
{
    Host_InitCommands();
    Cvar_RegisterVariable(&host_killtime);
    Cvar_RegisterVariable(&sys_ticrate);
    Cvar_RegisterVariable(&fps_max);
    Cvar_RegisterVariable(&fps_modem);
    Cvar_RegisterVariable(&hostname);
    Cvar_RegisterVariable(&host_limitlocal);
    sys_timescale.value = 1.0f;
    Cvar_RegisterVariable(&host_framerate);
    Cvar_RegisterVariable(&host_speeds);
    Cvar_RegisterVariable(&host_profile);
    Cvar_RegisterVariable(&mp_logfile);
    Cvar_RegisterVariable(&mp_logecho);
    Cvar_RegisterVariable(&sv_stats);
    Cvar_RegisterVariable(&developer);
    Cvar_RegisterVariable(&deathmatch);
    Cvar_RegisterVariable(&coop);
    Cvar_RegisterVariable(&pausable);
    Cvar_RegisterVariable(&fs_preload);
    Cvar_RegisterVariable(&skill);
    SV_SetMaxclients();
}

/* 0B6710: V_Init */
void V_Init(void)
{
    Cvar_RegisterVariable(&v_dark);
    Cvar_RegisterVariable(&crosshair);
    Cvar_RegisterVariable(&v_gamma);
    Cvar_RegisterVariable(&v_lightgamma);
    Cvar_RegisterVariable(&v_texgamma);
    Cvar_RegisterVariable(&v_brightness);
    Cvar_RegisterVariable(&v_lambert);
    Cvar_RegisterVariable(&v_direct);
    BuildGammaTable(2.5f);
}

/* 03E0D0: COM_Init (clears the bit reader / writer states) */
void COM_Init(void)
{
    memset(bfwrite, 0, sizeof bfwrite);
    memset(&bfread, 0, sizeof bfread);
}

/* 05BA60: HPAK_Init */
void HPAK_Init(void)
{
    Cmd_AddCommand("hpklist", HPAK_List_f);
    Cmd_AddCommand("hpkremove", HPAK_Remove_f);
    Cmd_AddCommand("hpkval", HPAK_Validate_f);
    Cmd_AddCommand("hpkextract", HPAK_Extract_f);
    hash_pak_queue = 0;
}

/* 0662B0: Key_Init */
void Key_Init(void)
{
    static const byte console_ok[] = { 13, 169, 9, 130, 163, 131, 165, 128, 161, 129, 167, 127, 150, 162, 149, 168, 151, 160,
                                       152, 166, 134, 132, 32, 133, 172, 174, 173, 164 };
    static const char shifted[][2] = { { '1', '!' }, { '2', '@' }, { '3', '#' }, { '4', '$' }, { '5', '%' }, { '6', '^' },
                                       { '7', '&' }, { '8', '*' }, { '9', '(' }, { '0', ')' }, { '-', '_' }, { '=', '+' },
                                       { ',', '<' }, { '.', '>' }, { '/', '?' }, { ';', ':' }, { '\'', '"' }, { '[', '{' },
                                       { ']', '}' }, { '`', '~' }, { '\\', '|' } };
    unsigned int i;
    for (i = 0; i < 32; i++) {
        key_lines[i][0] = ']';
        key_lines[i][1] = 0;
    }
    for (i = 32; i < 128; i++) consolekeys[i] = 1;
    key_linepos = 1;
    for (i = 0; i < sizeof console_ok; i++) consolekeys[console_ok[i]] = 1;
    consolekeys['`'] = 0;
    consolekeys['~'] = 0;
    for (i = 0; i < 256; i++) keyshift[i] = i;
    for (i = 'a'; i <= 'z'; i++) keyshift[i] = i - 'a' + 'A';
    menubound[27] = 1;   /* K_ESCAPE */
    for (i = 0; i < 12; i++) menubound[135 + i] = 1;   /* K_F1 .. K_F12 */
    for (i = 0; i < sizeof shifted / sizeof shifted[0]; i++) keyshift[(byte)shifted[i][0]] = shifted[i][1];
    Cmd_AddCommand("bind", Key_Bind_f);
    Cmd_AddCommand("unbind", Key_Unbind_f);
    Cmd_AddCommand("unbindall", Key_Unbindall_f);
    Cmd_AddCommand("escape", Key_Escape_f);
}

/* 040650: Con_Init (messagemode / messagemode2 / condebug point at Con_DPrintf: removed from the Xbox build) */
void Con_Init(void)
{
    int i;
    for (i = 0; i < 200; i++) con_lines[i][0] = 0;
    con_current = 0;
    con_x = 0;
    Cvar_RegisterVariable(&con_fastmode);
    Cvar_RegisterVariable(&con_notifytime);
    Cvar_RegisterVariable(&con_color);
    Cmd_AddCommand("toggleconsole", Con_ToggleConsole_f);
    Cmd_AddCommand("consoleup", Con_ConsoleUp_f);
    Cmd_AddCommand("consoledown", Con_ConsoleDown_f);
    Cmd_AddCommand("consoleexecute", Con_ConsoleExecute_f);
    Cmd_AddCommand("messagemode", (void (*)(void))Con_DPrintf);
    Cmd_AddCommand("messagemode2", (void (*)(void))Con_DPrintf);
    Cmd_AddCommand("condump", Con_Dump_f);
    Cmd_AddCommand("condebug", (void (*)(void))Con_DPrintf);
    con_initialized = 1;
}

/* 0461F0: DELTA_Init */
void DELTA_Init(void)
{
    Cmd_AddCommand("delta_stats", DELTA_DumpStats_f);
    Cmd_AddCommand("delta_clear", DELTA_ClearStats_f);
    DELTA_AddDefinition("clientdata_t", g_DeltaClientData, 0x35);
    DELTA_AddDefinition("weapon_data_t", g_DeltaWeaponData, 0x11);
    DELTA_AddDefinition("usercmd_t", g_DeltaUsercmd, 0x10);
    DELTA_AddDefinition("entity_state_t", g_DeltaEntityState, 0x4C);
    DELTA_AddDefinition("entity_state_player_t", g_DeltaEntityState, 0x4C);
    DELTA_AddDefinition("custom_entity_state_t", g_DeltaEntityState, 0x4C);
    DELTA_AddDefinition("event_t", g_DeltaEvent, 0xE);
}

/* 04F0C0: R_InitTextures (the checkerboard texture for missing ones, on the hunk) */
void R_InitTextures(void)
{
    xblock_t *blk = malloc(sizeof(xblock_t) + 0x19C);
    w14_texture_t *tx;
    int m, x, y;
    if (blk) { blk->prev = 0; blk->next = 0; blk->size = 0x19C; blk->data = 0; }
    memset(blk + 1, 0, 0x19C);
    X_AddBlockToListTail(blk, &g_xblocks[1]);
    tx = (w14_texture_t *)(blk + 1);
    tx->height = 16;
    tx->width = 16;
    r_notexture_mip = tx;
    tx->offsets[0] = sizeof(w14_texture_t);
    tx->offsets[1] = sizeof(w14_texture_t) + 16 * 16;
    tx->offsets[2] = sizeof(w14_texture_t) + 16 * 16 + 8 * 8;
    tx->offsets[3] = sizeof(w14_texture_t) + 16 * 16 + 8 * 8 + 4 * 4;
    for (m = 0; m < 4; m++) {
        byte *dest = (byte *)tx + tx->offsets[m];
        for (y = 0; y < (16 >> m); y++)
            for (x = 0; x < (16 >> m); x++)
                *dest++ = ((y < (8 >> m)) ^ (x < (8 >> m))) ? 0 : 0xFF;
    }
}

/* 0B6E40: Host_ClearState_B6E40 (clears two tables at start-up) */
void Host_ClearState_B6E40(void)
{
    memset(auth_clients, 0, sizeof auth_clients);
    memset(auth_client, 0, sizeof auth_client);
}
