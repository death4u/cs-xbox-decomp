/* profile_w51.c - saving, deleting and listing player profiles (Xbox save games) (agent w51) */
#include "profile_w51.h"

/* "Profile: " + the name: the save game's title */
static void w51_profile_title(WCHAR title[128], const WCHAR *name)
{
    static const WCHAR prefix[10] = { 'P', 'r', 'o', 'f', 'i', 'l', 'e', ':', ' ', 0 };
    int i;
    for (i = 0; i < 10; i++) title[i] = prefix[i];
    for (; i < 128; i++) title[i] = 0;
    lstrcpynW(title + 9, name, 0x77);
}

/* 019480: Profile_SaveData (ebx = profile): write data.bin = version, profile, signature of both into the save game
 * "Profile: <name>"; on failure the save game is deleted.  0 = saved, 1 = no name, 2 = failed */
int Profile_SaveData(unsigned char *profile)
{
    XCALCSIG_SIGNATURE sig;
    DWORD put, version;
    HANDLE h, calc;
    WCHAR title[128];
    char dir[0x104], path[0x104], *e;
    int i;
    if (*(const WCHAR *)profile == 0) return 1;
    w51_profile_title(title, (const WCHAR *)profile);
    if (XCreateSaveGame("U:\\", title, OPEN_ALWAYS, 0, dir, 0x104)) return 2;
    for (i = 0; (path[i] = dir[i]); i++) ;
    for (e = path; *e; e++) ;
    for (i = 0; i < 9; i++) e[i] = "data.bin"[i];
    h = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0x8000080, 0);
    if (h == INVALID_HANDLE_VALUE) goto remove;
    version = W51_PROFILE_VERSION;
    if (!WriteFile(h, &version, 4, &put, 0) || put != 4) goto close;
    if (!WriteFile(h, profile, W51_PROFILE_SIZE, &put, 0) || put != W51_PROFILE_SIZE) goto close;
    calc = XCalculateSignatureBegin(0);
    if (calc == INVALID_HANDLE_VALUE) goto close;
    if (XCalculateSignatureUpdate(calc, &version, 4)) { XCalculateSignatureEnd(calc, &sig); goto close; }
    if (XCalculateSignatureUpdate(calc, profile, W51_PROFILE_SIZE)) { XCalculateSignatureEnd(calc, &sig); goto close; }
    if (XCalculateSignatureEnd(calc, &sig)) goto close;
    if (!WriteFile(h, &sig, sizeof sig, &put, 0) || put != sizeof sig) goto close;
    if (CloseHandle(h)) return 0;
    goto remove;
close:
    CloseHandle(h);
remove:
    XDeleteSaveGame("U:\\", title);
    return 2;
}

/* 0196D0: Profile_Delete (the save game "Profile: <name>"): 0 = deleted, 2 = failed */
int Profile_Delete(const WCHAR *name)
{
    WCHAR title[128];
    w51_profile_title(title, name);
    return XDeleteSaveGame("U:\\", title) ? 2 : 0;
}

static int w51_wcsncmp(const WCHAR *a, const WCHAR *b, int n)   /* the CRT's wcsncmp (22C776) on 2-byte characters */
{
    for (; n > 0; n--, a++, b++) {
        if (*a != *b) return *a < *b ? -1 : 1;
        if (!*a) break;
    }
    return 0;
}

/* 019760: Profile_Enumerate (ecx = names): the names of up to max profile save games; returns their number */
int Profile_Enumerate(WCHAR (*names)[16], int max)
{
    static const WCHAR prefix[9] = { 'P', 'r', 'o', 'f', 'i', 'l', 'e', ':', ' ' };
    XGAME_FIND_DATA fd;
    HANDLE h;
    int n = 0;
    h = XFindFirstSaveGame("U:\\", &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (n == max) break;
        if (!w51_wcsncmp(fd.szSaveGameName, prefix, 9)) {
            lstrcpynW(names[0], fd.szSaveGameName + 9, 16);
            n++;
            names++;
        }
    } while (XFindNextSaveGame(h, &fd));
    XFindClose(h);
    return n;
}

/* 019950: Profile_SaveCurrent: the current profile's name and its signature into T:\CurrentProfile.dat.
 * 0 = saved, 1 = no current profile, 2 = failed */
int Profile_SaveCurrent(void)
{
    XCALCSIG_SIGNATURE sig;
    DWORD put;
    HANDLE h, calc;
    if (*(const WCHAR *)g_ProfileState == 0) return 1;
    h = CreateFileA("T:\\CurrentProfile.dat", GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0x8000080, 0);
    if (h == INVALID_HANDLE_VALUE) return 2;
    if (WriteFile(h, g_ProfileState, 0x20, &put, 0) && put == 0x20) {
        calc = XCalculateSignatureBegin(0);
        if (calc != INVALID_HANDLE_VALUE) {
            if (XCalculateSignatureUpdate(calc, g_ProfileState, 0x20)) XCalculateSignatureEnd(calc, &sig);
            else if (!XCalculateSignatureEnd(calc, &sig) && WriteFile(h, &sig, sizeof sig, &put, 0) && put == sizeof sig)
                return CloseHandle(h) ? 0 : 2;
        }
    }
    CloseHandle(h);
    return 2;
}
