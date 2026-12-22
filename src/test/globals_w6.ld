/* w6: engine server state */
gGlobalVariables = 0x63B000;
sv_edicts = 0x62B420;
sv_num_edicts = 0x62B418;
sv_max_edicts = 0x62B41C;
sv_models = 0x620110;
sv_model_precache = 0x61F910;
sv_sound_precache = 0x621B10;
sv_datagram = 0x62B430;
sv_signon = 0x62DBC0;
svs_clients = 0x636CE4;
svs_maxclients = 0x636CE8;
pr_strings = 0x3791EC;
gHullMins = 0x378950;
gHullMaxs = 0x378980;
/* w6: original functions (cdecl) */
PROVIDE(Con_Printf = 0x40790);
PROVIDE(Host_Error = 0x5BD30);
PROVIDE(SZ_GetSpace = 0x3ECE0);
sv_worldmodel = 0x5EF8F0;
sv_time = 0x5EF7D0;
sv_lastcheck = 0x5EF7E0;
sv_lastchecktime = 0x5EF7E8;
checkpvs = 0x6A8FE0;
c_invis = 0x6A93E0;
c_notvis = 0x6A8FC4;
