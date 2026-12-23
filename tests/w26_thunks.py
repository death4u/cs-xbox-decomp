#!/usr/bin/env python3
"""Generate src/test/thunks_w26.c (cdecl entry points for register-argument originals w26's code calls),
src/test/funcs_w26.ld (w26o_NAME = address for plain cdecl originals and for the command handlers),
src/engine/w26_test_redirect.h and src/engine/w26_cmdtab.h.
In the test image w26's C calls the ORIGINAL of every function below (the tests stub them at their original
address).  Functions w26 defines itself are #undef'd (w8's / w14's / w20's headers redirect some of them).
H: the command handlers Host_InitCommands registers.  Host_InitCommands (host_cmdreg_w26.c) always registers the
ORIGINAL handler addresses in the test image (HCMD), so its test keeps passing as handlers get decompiled."""
import os, sys, re, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from w3_thunks import thunk
# name, address, argument locations, callee pops
T = [
    ('Cmd_ForwardToServerInternal', 0x03CB30, ['ebx'], False),
    ('MSG_WriteString', 0x03E030, ['ecx', 'esi'], False),
    ('SV_TestEntityPosition', 0x0B7E10, ['eax'], False),
    ('FindPassableSpace', 0x05F200, ['esi', 'edi', 's'], False),
    ('PrintFrameName', 0x064380, ['edi', 'ebx'], False),
    ('Mod_FindName', 0x048E40, ['eax', 's'], False),
    ('Mod_LoadModel', 0x048F30, ['eax', 's', 's'], False),
    ('CL_GetModelByIndex', 0x02C200, ['edi'], False),
    ('Q_atoi', 0x03DC80, ['edx'], False),
    ('Cbuf_InsertText', 0x03B9D0, ['eax'], False),
    ('NET_Config', 0x06D380, ['edi'], False),
    ('Info_RemovePrefixedKeys', 0x0654B0, ['esi', 'ebx'], False),
    ('Info_IsKeyImportant', 0x065540, ['edi'], False),
    ('Info_FindLargestKey', 0x065630, ['ecx'], False),
    ('Info_SetValueForKey', 0x0659B0, ['s', 'eax', 's', 's'], False),
    ('Info_Print', 0x0659E0, ['ecx'], False),
    ('Cbuf_AddText', 0x03B970, ['edi'], False),
    ('COM_ParseLine', 0x03F0A0, ['eax'], False),
    ('Cvar_PrintCvar', 0x042700, ['esi', 'edi'], False),
    ('Draw_AllocateCacheSpace', 0x042BF0, ['ebx', 'eax', 's'], False),
    ('Draw_FreeWad', 0x043050, ['esi'], False),
    ('Draw_CacheWadInitFromFile', 0x042C50, ['s', 'edx', 's', 'ecx', 's'], False),
    ('W_CleanupName', 0x0B6860, ['s', 'eax'], False),
    ('Cache_Free', 0x0C9020, ['eax'], False),
    ('DELTA_LookupRegistration', 0x046070, ['ecx'], False),
    ('DELTA_WriteDelta', 0x044840, ['s', 's', 's', 'esi', 'eax'], False),
    ('NormalizeAngles', 0x067600, ['ecx'], False),
    ('COM_HexConvert', 0x03DE60, ['ebx', 'edi', 'eax'], False),
    ('COM_BinPrintf', 0x03DEE0, ['s', 'ebx'], False),
    ('Q_strncasecmp', 0x03DC30, ['ecx', 'edx', 'eax'], False),
    ('Q_memcpy', 0x03DAA0, ['eax', 'ecx', 'edx'], False),
    ('SV_KickUserID', 0x05C5C0, ['ebx'], False),
    ('MSG_WriteUsercmd', 0x03E080, ['eax', 's', 's'], False),
    ('MSG_ReadUsercmd', 0x03EC30, ['edi', 's'], False),
    ('MSG_ReadBits', 0x03E560, ['eax'], False),
    ('MSG_WriteBits', 0x03E220, ['eax', 'ecx'], False),
    ('COM_FileExtension', 0x03EE80, ['eax'], False),
    ('COM_SkipPath', 0x03EDF0, ['edx'], False),
    ('COM_StripExtension', 0x03EE10, ['esi', 's'], False),
    ('COM_DefaultExtension', 0x03EF20, ['edx', 's'], False),
    ('Key_Message', 0x065B90, ['eax'], False),
    ('Key_StringToKeynum', 0x065C70, ['edi'], False),
    ('Key_KeynumToString', 0x065CD0, ['ecx'], False),
    ('Voice_RecordStart', 0x102250, ['s', 's', 'eax'], False),
]
# plain cdecl originals
C = [
    ('Cmd_AddCommand', 0x03C760), ('Cvar_RegisterVariable', 0x0422A0), ('SZ_GetSpace', 0x03ECE0), ('AngleVectors', 0x067330),
    ('Host_ShutdownServer', 0x05C9D0), ('CL_Disconnect', 0x028F20), ('SV_ClientPrintf', 0x05C3E0),
    ('Cache_Check', 0x0C9080), ('Sys_Error', 0x0AC090), ('Con_Printf', 0x040790), ('FindViewthing', 0x0641C0),
    ('SCR_BeginLoadingPlaque', 0x055CB0), ('CL_StopPlayback', 0x020C70), ('CL_AddVoiceToDatagram', 0x05D120), ('Voice_RecordStop', 0x102350),
    ('Host_NextDemo', 0x0644E0), ('build_number', 0x01BDE0), ('SV_CalcPing', 0x09C900),
    ('Info_ValueForKey', 0x065290), ('Info_RemoveKey', 0x065390), ('Info_SetValueForStarKey', 0x065760),
    ('Cbuf_Execute', 0x03BB50), ('Cbuf_InsertTextLines', 0x03BA80), ('COM_LoadFileForMe', 0x03FD30),
    ('CopyString', 0x03C1E0), ('FS_FPrintf', 0x0468A0),
    ('SV_LookupDelta', 0x094D50), ('SV_DropClient', 0x05C600), ('SV_BroadcastPrintf', 0x05C460), ('Host_ClientCommands', 0x05C540), ('DELTA_ParseDelta', 0x0448F0), ('MSG_ReadOneBit', 0x03E4D0), ('MSG_WriteOneBit', 0x03E160),
    ('MSG_EndBitWriting', 0x03E1D0), ('MSG_WriteBitCoord', 0x03E760),
]
H = [
    ('Host_GetCertificate_f', 0x064B90),
    ('Host_BGetMod_f', 0x064A50),
    ('Host_ShutdownServer_f', 0x064980),
    ('Host_SoundFade_f', 0x0647F0),
    ('Host_Status_f', 0x05E880),
    ('Host_Status_Formatted_f', 0x05ED30),
    ('Host_Quit_f', 0x05E740),
    ('Host_Quit_Restart_f', 0x05E7A0),
    ('Host_SetRenderer_f', 0x064BD0),
    ('Host_SetVideoMode_f', 0x064D00),
    ('Host_Map_f', 0x05FD50),
    ('Host_Maps_f', 0x060200),
    ('Host_Restart_f', 0x0604E0),
    ('Host_Reload_f', 0x0605D0),
    ('Host_Changelevel_f', 0x060270),
    ('Host_Changelevel2_f', 0x063290),
    ('Host_Reconnect_f', 0x060680),
    ('Host_Version_f', 0x063500),
    ('Host_Say_f', 0x063990),
    ('Host_Tell_f', 0x0639A0),
    ('Host_Kill_f', 0x063B20),
    ('Host_TogglePause_f', 0x063B80),
    ('Host_Pause_f', 0x063C30),
    ('Host_Unpause_f', 0x063CA0),
    ('Host_Kick_f', 0x063D10),
    ('Host_BotKick_f', 0x063F70),
    ('Host_Ping_f', 0x05F4B0),
    ('Host_Motd_f', 0x05E1E0),
    ('Host_Motd_Write_f', 0x05E2D0),
    ('Host_Stats_f', 0x05E530),
    ('Host_Loadgame_f', 0x0613E0),
    ('Host_Savegame_f', 0x061140),
    ('Host_AutoSave_f', 0x0611E0),
    ('Host_WriteCustomConfig', 0x05C1D0),
    ('Host_VoiceRecordStart_f', 0x0649D0),
    ('Host_VoiceRecordStop_f', 0x064A20),
    ('Host_Startdemos_f', 0x0645A0),
    ('Host_Demos_f', 0x0646C0),
    ('Host_Stopdemo_f', 0x064700),
    ('Host_SetInfo_f', 0x063700),
    ('Host_FullInfo_f', 0x063530),
    ('Host_God_f', 0x05F120),
    ('Host_Notarget_f', 0x05F190),
    ('Host_Fly_f', 0x05F440),
    ('Host_Noclip_f', 0x05F280),
    ('Host_Viewmodel_f', 0x064230),
    ('Host_Viewframe_f', 0x064300),
    ('Host_Viewnext_f', 0x0643E0),
    ('Host_Viewprev_f', 0x064450),
    ('Mod_Print', 0x04B480),
    ('Host_Interp_f', 0x0644B0)
]
if __name__ == '__main__':
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    own = set()
    for c in glob.glob(root + '/src/*/*_w26.c'):
        own |= set(re.findall(r'^[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;]*?\)\s*\{', open(c).read(), re.M))
    prev = set()
    for h in ('w8', 'w14', 'w20'):
        prev |= set(re.findall(r'#define (\w+) \w+o_', open(root + '/src/engine/%s_test_redirect.h' % h).read()))
    with open(root + '/src/test/thunks_w26.c', 'w') as f:
        f.write('/* thunks_w26.c: generated by tests/w26_thunks.py: C entry points for original functions (test image) */\n')
        f.write('#ifdef DECOMP_TEST\n__asm__(""\n')
        for t in T: f.write(''.join('"%s\\n"\n' % l for l in thunk(*t).split('\n')).replace('w3o_', 'w26o_'))
        f.write(');\n#endif\n')
    with open(root + '/src/test/funcs_w26.ld', 'w') as f:
        f.write('/* generated by tests/w26_thunks.py: originals w26 calls (cdecl) and the command handlers */\n')
        for n, a in C + H: f.write('w26o_%s = 0x%06X;\n' % (n, a))
    with open(root + '/src/engine/w26_test_redirect.h', 'w') as f:
        f.write('/* generated by tests/w26_thunks.py */\n#ifdef DECOMP_TEST\n')
        for n in sorted(own & prev): f.write('#undef %s\n' % n)
        for n in [t[0] for t in T] + [c[0] for c in C]:
            if n not in own:
                f.write('#undef %s\n#define %s w26o_%s\n' % (n, n, n))
        f.write('#endif\n')
    with open(root + '/src/engine/w26_cmdtab.h', 'w') as f:
        f.write('/* generated by tests/w26_thunks.py: the command handlers as Host_InitCommands registers them */\n')
        f.write('#ifdef DECOMP_TEST\n#define HCMD(n) w26o_##n\n')
        for n, a in H: f.write('void w26o_%s(void);\n' % n)
        f.write('#else\n#define HCMD(n) n\n#endif\n')
