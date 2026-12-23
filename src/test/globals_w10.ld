/* w10: model loading globals */
loadmodel = 0x723224;
loadname = 0x723200;
mod_base = 0x723264;
mod_known = 0x6E88E0;
mod_numknown = 0x551984;
mod_known_info = 0x438C38;
wadpath = 0x551980;
com_token = 0x747DC0;
r_notexture_mip = 0x6E7FC0;
/* w10: original functions (cdecl) the w10 C calls in tests (tests/w10_thunks.py redirects to these names) */
w10o_Sys_Error = 0x0AC090;
w10o_Cache_Check = 0x0C9080;
w10o_Hunk_TempAlloc = 0x0C8FA0;
w10o_CRC32_ProcessBuffer = 0x040F20;
w10o_Mod_LoadStudioModel = 0x0668A0;
w10o_GL_SubdivideSurface = 0x057480;
PROVIDE(floor = 0x22CF46);
PROVIDE(ceil = 0x22CE73);
w10o_Mod_LoadSpriteModel = 0x04B2E0;
pspritepal = 0x723220;
gSpriteTextureFormat = 0x43A8E8;
gl_texture_filter = 0x3729B4;
w10o_GL_LoadTexture = 0x048880;
mem_cachelist = 0x55232C;
w10o_Cache_MakeRoom = 0x0C89E0;
w10o_R_StudioSetupViewModel = 0x1948C0;
