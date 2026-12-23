/* host_cmdreg_w26.c - host_cmd.c's Host_InitCommands (agent w26).  In the test image HCMD() names the ORIGINAL handler
 * of each command (w26_cmdtab.h), so the registration test does not depend on which handlers are decompiled. */
#include "w26.h"
#include "w26_cmdtab.h"

/* 064D80: Host_InitCommands */
void Host_InitCommands(void)
{
    Cmd_AddCommand("getcertificate", HCMD(Host_GetCertificate_f));
    Cmd_AddCommand("bgetmod", HCMD(Host_BGetMod_f));
    Cmd_AddCommand("shutdownserver", HCMD(Host_ShutdownServer_f));
    Cmd_AddCommand("soundfade", HCMD(Host_SoundFade_f));
    Cmd_AddCommand("status", HCMD(Host_Status_f));
    Cmd_AddCommand("stat", HCMD(Host_Status_Formatted_f));
    Cmd_AddCommand("quit", HCMD(Host_Quit_f));
    Cmd_AddCommand("_restart", HCMD(Host_Quit_Restart_f));
    Cmd_AddCommand("_setrenderer", HCMD(Host_SetRenderer_f));
    Cmd_AddCommand("_setvideomode", HCMD(Host_SetVideoMode_f));
    Cmd_AddCommand("exit", HCMD(Host_Quit_f));
    Cmd_AddCommand("map", HCMD(Host_Map_f));
    Cmd_AddCommand("maps", HCMD(Host_Maps_f));
    Cmd_AddCommand("restart", HCMD(Host_Restart_f));
    Cmd_AddCommand("reload", HCMD(Host_Reload_f));
    Cmd_AddCommand("changelevel", HCMD(Host_Changelevel_f));
    Cmd_AddCommand("changelevel2", HCMD(Host_Changelevel2_f));
    Cmd_AddCommand("reconnect", HCMD(Host_Reconnect_f));
    Cmd_AddCommand("version", HCMD(Host_Version_f));
    Cmd_AddCommand("say", HCMD(Host_Say_f));
    Cmd_AddCommand("say_team", HCMD(Host_Say_f));
    Cmd_AddCommand("tell", HCMD(Host_Tell_f));
    Cmd_AddCommand("kill", HCMD(Host_Kill_f));
    Cmd_AddCommand("pause", HCMD(Host_TogglePause_f));
    Cmd_AddCommand("setpause", HCMD(Host_Pause_f));
    Cmd_AddCommand("unpause", HCMD(Host_Unpause_f));
    Cmd_AddCommand("kick", HCMD(Host_Kick_f));
    Cmd_AddCommand("botkick", HCMD(Host_BotKick_f));
    Cmd_AddCommand("ping", HCMD(Host_Ping_f));
    Cmd_AddCommand("motd", HCMD(Host_Motd_f));
    Cmd_AddCommand("motd_write", HCMD(Host_Motd_Write_f));
    Cmd_AddCommand("stats", HCMD(Host_Stats_f));
    Cmd_AddCommand("load", HCMD(Host_Loadgame_f));
    Cmd_AddCommand("save", HCMD(Host_Savegame_f));
    Cmd_AddCommand("autosave", HCMD(Host_AutoSave_f));
    Cmd_AddCommand("writecfg", HCMD(Host_WriteCustomConfig));
    Cmd_AddCommand("+voicerecord", HCMD(Host_VoiceRecordStart_f));
    Cmd_AddCommand("-voicerecord", HCMD(Host_VoiceRecordStop_f));
    Cmd_AddCommand("startdemos", HCMD(Host_Startdemos_f));
    Cmd_AddCommand("demos", HCMD(Host_Demos_f));
    Cmd_AddCommand("stopdemo", HCMD(Host_Stopdemo_f));
    Cmd_AddCommand("setinfo", HCMD(Host_SetInfo_f));
    Cmd_AddCommand("fullinfo", HCMD(Host_FullInfo_f));
    Cmd_AddCommand("god", HCMD(Host_God_f));
    Cmd_AddCommand("notarget", HCMD(Host_Notarget_f));
    Cmd_AddCommand("fly", HCMD(Host_Fly_f));
    Cmd_AddCommand("noclip", HCMD(Host_Noclip_f));
    Cmd_AddCommand("viewmodel", HCMD(Host_Viewmodel_f));
    Cmd_AddCommand("viewframe", HCMD(Host_Viewframe_f));
    Cmd_AddCommand("viewnext", HCMD(Host_Viewnext_f));
    Cmd_AddCommand("viewprev", HCMD(Host_Viewprev_f));
    Cmd_AddCommand("mcache", HCMD(Mod_Print));
    Cmd_AddCommand("interp", HCMD(Host_Interp_f));
    Cvar_RegisterVariable(&host_map);
    Cvar_RegisterVariable(&voice_recordtofile);
    Cvar_RegisterVariable(&voice_inputfromfile);
}
