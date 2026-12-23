/* w26.h - host_cmd.c (agent w26): Host_InitCommands and the console commands it registers, the hash pak / save game /
 * info-string code of 0x058000-0x066000, the rest of cmd.c / cvar.c / common.c (MSG_* coord / usercmd helpers,
 * COM_ path helpers) and draw.c's wad cache.  Builds on w20's header (w8 / w14 / w20 types). */
#ifndef W26_H
#define W26_H
#include "w20.h"
#include "w26_test_redirect.h"   /* after w8/w14/w20: undoes their redirects of the functions w26 defines */

/* callees, declared again after the test redirect (which may have renamed them) */
void Cmd_AddCommand(const char *name, void (*fn)(void));   /* 03C760 */
void Cvar_RegisterVariable(w8_cvar_t *var);                /* 0422A0 */

/* ---- host_cmd.c: the console commands Host_InitCommands registers (Mod_Print is model.c's) */
void Host_GetCertificate_f(void);                   /* 064B90 (getcertificate) */
void Host_BGetMod_f(void);                          /* 064A50 (bgetmod) */
void Host_ShutdownServer_f(void);                   /* 064980 (shutdownserver) */
void Host_SoundFade_f(void);                        /* 0647F0 (soundfade) */
void Host_Status_f(void);                           /* 05E880 (status) */
void Host_Status_Formatted_f(void);                 /* 05ED30 (stat) */
void Host_Quit_f(void);                             /* 05E740 (quit) */
void Host_Quit_Restart_f(void);                     /* 05E7A0 (_restart) */
void Host_SetRenderer_f(void);                      /* 064BD0 (_setrenderer) */
void Host_SetVideoMode_f(void);                     /* 064D00 (_setvideomode) */
void Host_Map_f(void);                              /* 05FD50 (map) */
void Host_Maps_f(void);                             /* 060200 (maps) */
void Host_Restart_f(void);                          /* 0604E0 (restart) */
void Host_Reload_f(void);                           /* 0605D0 (reload) */
void Host_Changelevel_f(void);                      /* 060270 (changelevel) */
void Host_Changelevel2_f(void);                     /* 063290 (changelevel2) */
void Host_Reconnect_f(void);                        /* 060680 (reconnect) */
void Host_Version_f(void);                          /* 063500 (version) */
void Host_Say_f(void);                              /* 063990 (say) */
void Host_Tell_f(void);                             /* 0639A0 (tell) */
void Host_Kill_f(void);                             /* 063B20 (kill) */
void Host_TogglePause_f(void);                      /* 063B80 (pause) */
void Host_Pause_f(void);                            /* 063C30 (setpause) */
void Host_Unpause_f(void);                          /* 063CA0 (unpause) */
void Host_Kick_f(void);                             /* 063D10 (kick) */
void Host_BotKick_f(void);                          /* 063F70 (botkick) */
void Host_Ping_f(void);                             /* 05F4B0 (ping) */
void Host_Motd_f(void);                             /* 05E1E0 (motd) */
void Host_Motd_Write_f(void);                       /* 05E2D0 (motd_write) */
void Host_Stats_f(void);                            /* 05E530 (stats) */
void Host_Loadgame_f(void);                         /* 0613E0 (load) */
void Host_Savegame_f(void);                         /* 061140 (save) */
void Host_AutoSave_f(void);                         /* 0611E0 (autosave) */
void Host_WriteCustomConfig(void);                  /* 05C1D0 (writecfg) */
void Host_VoiceRecordStart_f(void);                 /* 0649D0 (+voicerecord) */
void Host_VoiceRecordStop_f(void);                  /* 064A20 (-voicerecord) */
void Host_Startdemos_f(void);                       /* 0645A0 (startdemos) */
void Host_Demos_f(void);                            /* 0646C0 (demos) */
void Host_Stopdemo_f(void);                         /* 064700 (stopdemo) */
void Host_SetInfo_f(void);                          /* 063700 (setinfo) */
void Host_FullInfo_f(void);                         /* 063530 (fullinfo) */
void Host_God_f(void);                              /* 05F120 (god) */
void Host_Notarget_f(void);                         /* 05F190 (notarget) */
void Host_Fly_f(void);                              /* 05F440 (fly) */
void Host_Noclip_f(void);                           /* 05F280 (noclip) */
void Host_Viewmodel_f(void);                        /* 064230 (viewmodel) */
void Host_Viewframe_f(void);                        /* 064300 (viewframe) */
void Host_Viewnext_f(void);                         /* 0643E0 (viewnext) */
void Host_Viewprev_f(void);                         /* 064450 (viewprev) */
void Mod_Print(void);                               /* 04B480 (mcache) */
void Host_Interp_f(void);                           /* 0644B0 (interp) */
GLOBAL(w8_cvar_t, host_map);                               /* 378028 ("HostMap") */
GLOBAL(w8_cvar_t, voice_recordtofile);                     /* 377E50 */
GLOBAL(w8_cvar_t, voice_inputfromfile);                    /* 377E64 */
void Host_InitCommands(void);                              /* 064D80 */
#endif
