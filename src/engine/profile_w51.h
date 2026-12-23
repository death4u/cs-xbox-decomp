/* profile_w51.h - player profiles as Xbox save games: saving, deleting, listing (agent w51; loading is w13's
 * startup_w13.c).  A profile (0x152 bytes, its name the first 16 WCHARs) lives in the save game "Profile: <name>" as
 * data.bin = version, profile, signature; T:\CurrentProfile.dat holds the current profile's name and a signature. */
#ifndef PROFILE_W51_H
#define PROFILE_W51_H
#include "w51_test_redirect.h"
#include "mathlib.h"
#include "../platform/xapi/xapi.h"
#ifdef DECOMP_TEST   /* the XAPI calls again, under their redirected names (stdcall originals) */
HANDLE WINAPI CreateFileA(const char *name, DWORD access, DWORD share, void *sec, DWORD disposition, DWORD flags, HANDLE templ);
BOOL WINAPI WriteFile(HANDLE h, const void *buf, DWORD n, DWORD *put, void *ovl);
BOOL WINAPI CloseHandle(HANDLE h);
WCHAR *WINAPI lstrcpynW(WCHAR *dst, const WCHAR *src, int n);
DWORD WINAPI XCreateSaveGame(const char *root, const WCHAR *name, DWORD disposition, DWORD flags, char *path, unsigned pathsize);
HANDLE WINAPI XCalculateSignatureBegin(DWORD flags);
DWORD WINAPI XCalculateSignatureUpdate(HANDLE h, const void *data, DWORD size);
DWORD WINAPI XCalculateSignatureEnd(HANDLE h, XCALCSIG_SIGNATURE *sig);
DWORD WINAPI XDeleteSaveGame(const char *root, const WCHAR *name);
HANDLE WINAPI XFindFirstSaveGame(const char *root, XGAME_FIND_DATA *data);
BOOL WINAPI XFindNextSaveGame(HANDLE h, XGAME_FIND_DATA *data);
BOOL WINAPI XFindClose(HANDLE h);
#endif
#define W51_PROFILE_SIZE 0x152
#define W51_PROFILE_VERSION 13
GLOBAL(unsigned char, g_ProfileState[]);          /* 552F78 */
int Profile_SaveData(unsigned char *profile);       /* 019480 (ebx = profile) */
int Profile_Delete(const WCHAR *name);              /* 0196D0 */
int Profile_Enumerate(WCHAR (*names)[16], int max); /* 019760 (ecx = names) */
int Profile_SaveCurrent(void);                      /* 019950 */
#endif
