/* xbox_save_c2.c - signed save games on the Xbox hard disk (decompiled from default.xbe; not in any public source).  U: is the title's
 * save area; every save game is a directory there with save.dat (the data and a signature of 20 bytes) and a picture. */
#include "cbase_c2.h"
#define XAPI __attribute__((stdcall))
#define INVALID_HANDLE ((void *)-1)
enum { GENERIC_READ_ = 0x80000000, GENERIC_WRITE_ = 0x40000000, CREATE_ALWAYS_ = 2, OPEN_EXISTING_ = 3, OPEN_ALWAYS_ = 4, FILE_ATTRIBUTE_NORMAL_ = 0x80, MAX_PATH_ = 260 };
typedef struct { unsigned int digest[5]; } XCALCSIG_SIGNATURE;
typedef struct { char wfd[0x140]; char szSaveGameDirectory[MAX_PATH_]; unsigned short szSaveGameName[128]; } XGAME_FIND_DATA;
XAPI unsigned XCreateSaveGame(const char *root, const unsigned short *name, unsigned disposition, unsigned flags, char *path, unsigned pathSize);
XAPI void *XFindFirstSaveGame(const char *root, XGAME_FIND_DATA *data);
XAPI int XFindNextSaveGame(void *find, XGAME_FIND_DATA *data);
XAPI int XFindClose(void *find);
XAPI void *XCalculateSignatureBegin(unsigned flags);
XAPI unsigned XCalculateSignatureUpdate(void *signature, const void *data, unsigned size);
XAPI unsigned XCalculateSignatureEnd(void *signature, XCALCSIG_SIGNATURE *result);
XAPI void *CreateFile_xb(const char *name, unsigned access, unsigned share, void *security, unsigned disposition, unsigned flags, void *templateFile);
XAPI int WriteFile_xb(void *file, const void *data, unsigned size, unsigned *written, void *overlapped);
XAPI int ReadFile_xb(void *file, void *data, unsigned size, unsigned *read, void *overlapped);
XAPI unsigned GetFileSize_xb(void *file, unsigned *high);
XAPI int SetEndOfFile_xb(void *file);
XAPI int CopyFile_xb(const char *from, const char *to, int failIfExists);
XAPI int CloseHandle_xb(void *handle);
const unsigned short *UI_Localize(const char *name);                    /* text of the user's language; the name itself if there is none */
int wcscmp_xb(const unsigned short *a, const unsigned short *b);
void *malloc(unsigned); void free(void *);
GLOBAL(const char *, g_saveFileName);             /* 37FDB8: "save.dat" */
GLOBAL(const char *, g_titleImage);               /* 37FDBC: "d:\TitleImage.xbx" */
GLOBAL(const char *, g_saveImageName);            /* 37FDC0: "SaveImage.xbx" */

/* 160F80: SaveGame_WriteFile */
int SaveGame_WriteFile(const unsigned short *name, const void *data, int size)
{
    char path[MAX_PATH_];
    XCALCSIG_SIGNATURE signature;
    unsigned written;
    if (XCreateSaveGame("U:\\", name, OPEN_ALWAYS_, 0, path, MAX_PATH_)) return 0;
    char *end = path + strlen_(path);
    strcpy_(end, g_saveFileName);
    void *file = CreateFile_xb(path, GENERIC_WRITE_, 0, NULL, CREATE_ALWAYS_, FILE_ATTRIBUTE_NORMAL_, NULL);
    if (file == INVALID_HANDLE) return 0;
    int ok = WriteFile_xb(file, data, size, &written, NULL);
    void *calc = XCalculateSignatureBegin(0);
    if (calc != INVALID_HANDLE) {
        XCalculateSignatureUpdate(calc, data, size);
        XCalculateSignatureEnd(calc, &signature);
        ok = WriteFile_xb(file, &signature, sizeof(signature), &written, NULL);
    } else ok = 0;
    SetEndOfFile_xb(file);
    CloseHandle_xb(file);
    strcpy_(end, g_saveImageName);
    CopyFile_xb(g_titleImage, path, 0);
    return ok;
}

/* 161200: SaveGame_FindDirectory - the directory of the save game with this name */
bool SaveGame_FindDirectory(const char *name, char *directory)
{
    XGAME_FIND_DATA data;
    bool found = 0;
    void *find = XFindFirstSaveGame("U:\\", &data);
    if (!find) return 0;
    const unsigned short *wideName = UI_Localize(name);
    do {
        if (wcscmp_xb(wideName, data.szSaveGameName) == 0) {
            strcpy_(directory, data.szSaveGameDirectory);
            found = 1;
            break;
        }
    } while (XFindNextSaveGame(find, &data));
    XFindClose(find);
    return found;
}

/* 161300: SaveGame_LoadData - save.dat without its signature in a malloc block; NULL if it is damaged */
void *SaveGame_LoadData(const char *directory)
{
    char path[MAX_PATH_];
    XCALCSIG_SIGNATURE stored, actual;
    unsigned read;
    _snprintf(path, MAX_PATH_, "%s%s", directory, g_saveFileName);
    void *file = CreateFile_xb(path, GENERIC_READ_, 0, NULL, OPEN_EXISTING_, 0, NULL);
    if (!file) return NULL;                                 /* (it is -1 if there is no such file; the size check catches that) */
    unsigned size = GetFileSize_xb(file, NULL);
    if (size < 30) {
        CloseHandle_xb(file);
        return NULL;
    }
    size -= sizeof(stored);
    void *data = malloc(size), *calc;
    int ok = ReadFile_xb(file, data, size, &read, NULL) && ReadFile_xb(file, &stored, sizeof(stored), &read, NULL) && (calc = XCalculateSignatureBegin(0)) != INVALID_HANDLE
          && !XCalculateSignatureUpdate(calc, data, size) && !XCalculateSignatureEnd(calc, &actual);
    for (int i = 0; ok && i < 5; i++) ok = stored.digest[i] == actual.digest[i];
    CloseHandle_xb(file);
    if (ok) return data;
    if (data) free(data);
    return NULL;
}

/* 161570: SaveGame_ReadFile */
char *SaveGame_ReadFile(const char *name)
{
    char directory[MAX_PATH_];
    return SaveGame_FindDirectory(name, directory) ? SaveGame_LoadData(directory) : NULL;
}
