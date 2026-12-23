/* relaunch_c2.c - leaving the program for the launcher or for another map */
#include "net_session_c2.h"
#include "mstring_w12.h"
#ifndef MSTR
#define MSTR(s) ((s)->res >= 16 ? (s)->bx.ptr : (s)->bx.buf)
#endif
enum { LAUNCH_MODE_MENU = 1 };
void VoiceManager_Update(void *self);
void VoiceManager_Shutdown(void *self);
void LoadScreen_FreeBundles(void);
void LoadScreen_LoadBundle(const char *map, int number);
void LoadScreen_Draw(void);
void D3D_ResetGammaRamp(void);
void D3DDevice_PersistDisplay(void);
int GetLanguage_xb(void);
msvc_string *LanguageMap_Get(void *self, const int *language);
void *ExportPrecacheList_Load(void *self, const char *fileName, void *buffer, unsigned bufferSize);
int XOnlineGetLogonState(void *state);
void Live_Shutdown(void *self);
int GetFileAttributes_xb(const char *name);
int XLaunchNewImageA(const char *image, void *launchData);
int sprintf(char *out, const char *format, ...);
unsigned strlen(const char *s);
GLOBAL(int, loadscreen_off);                 /* 5520B4 */
GLOBAL(byte, g_VoiceManager[]);              /* 553ED8 */
GLOBAL(int, g_iActiveGamepad);
GLOBAL(int, g_fLinkGame);
GLOBAL(int, g_LangNames);
GLOBAL(int, g_ExportPrecacheList[]);
GLOBAL(int, g_bLiveAwareActive);
GLOBAL(byte, g_XOnline5616D0[]);
GLOBAL(int, g_bRunningFromDVD);

/* 0BF0E0: Sys_RelaunchGame - does not return; launchData: becomes the launch data of the next program (sic: checked for NULL only at first) */
void Sys_RelaunchGame(void *launchData)
{
    LaunchData *data = launchData;
    char name[256];
    msvc_string *folder;
    int language;
    loadscreen_off = TRUE;
    VoiceManager_Update(g_VoiceManager);
    if (data) {
        data->pad = g_iActiveGamepad;
        data->nonce = g_fOnlineGame || g_fLinkGame ? g_GameSession.m_nonce : g_LaunchInfo.nonce;
        data->hasReservation = g_GameSession.m_hasReservation;
        if (data->mode == LAUNCH_MODE_MENU) data->hasHost = FALSE;
    }
    D3D_ResetGammaRamp();
    LoadScreen_FreeBundles();
    language = GetLanguage_xb();
    folder = LanguageMap_Get(&g_LangNames, &language);
    sprintf(name, "D:\\media\\textures\\%s\\launcherloading.xpr", MSTR(folder));
    ExportPrecacheList_Load(g_ExportPrecacheList, name, NULL, 0);
    if (data->mode != LAUNCH_MODE_MENU && strlen(g_szLaunchMap)) LoadScreen_LoadBundle(g_szLaunchMap, 1);
    LoadScreen_Draw();
    D3DDevice_PersistDisplay();                          /* the picture stays until the next program draws */
    if (g_bLiveAwareActive) {
        data->signedOn = TRUE;
        XOnlineGetLogonState(data->logonState);
    }
    VoiceManager_Shutdown(g_VoiceManager);
    Live_Shutdown(g_XOnline5616D0);
    if ((g_bRunningFromDVD && GetFileAttributes_xb("d:\\default.xbe") != -1) || GetFileAttributes_xb("d:\\-xbox_cs-f.xbe") == -1)
        XLaunchNewImageA("d:\\default.xbe", data);
    else
        XLaunchNewImageA("d:\\-xbox_cs-f.xbe", data);
}
