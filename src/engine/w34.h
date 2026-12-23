/* w34.h - host_cmd.c's save game code (agent w34): the save directory, SaveInit / SaveExit, SaveGameSlot, the
 * game state files (.HL1 entity data, .HL2 client state, .HL3 adjacency), the directory copy helpers.
 * Builds on w32's header (w8 / w14 / w20 / w26 / w32 types). */
#ifndef W34_H
#define W34_H
#include "w32.h"
#include "w34_test_redirect.h"   /* last: undoes earlier redirects of the functions w34 defines */

/* the engine's IFileSystem slots the save code calls (thiscall) */
#define W34_FSV(off) (((void **)*(void **)g_pFileSystem)[(off) / 4])
#define W34_FST(off, rt, ...) ((rt (W8_THISCALL *)(void *, __VA_ARGS__))W34_FSV(off))
#define FS34_RemoveFile(p) W34_FST(0x18, void, const char *, const char *)(g_pFileSystem, (p), NULL)
#define FS34_Open(p, m) W34_FST(0x2C, w20_FileHandle_t, const char *, const char *, const char *)(g_pFileSystem, (p), (m), NULL)
#define FS34_Close(f) W34_FST(0x30, void, w20_FileHandle_t)(g_pFileSystem, (f))
#define FS34_Seek(f, pos, t) W34_FST(0x34, void, w20_FileHandle_t, int, int)(g_pFileSystem, (f), (pos), (t))
#define FS34_Tell(f) W34_FST(0x38, int, w20_FileHandle_t)(g_pFileSystem, (f))
#define FS34_Size(f) W34_FST(0x3C, int, w20_FileHandle_t)(g_pFileSystem, (f))
#define FS34_GetFileTime(p) W34_FST(0x40, int, const char *)(g_pFileSystem, (p))
#define FS34_Read(b, n, f) W34_FST(0x54, int, void *, int, w20_FileHandle_t)(g_pFileSystem, (b), (n), (f))
#define FS34_Write(b, n, f) W34_FST(0x58, int, const void *, int, w20_FileHandle_t)(g_pFileSystem, (b), (n), (f))
#define FS34_FindFirst(p, h) W34_FST(0x6C, const char *, const char *, int *)(g_pFileSystem, (p), (h))
#define FS34_FindNext(h) W34_FST(0x70, const char *, int)(g_pFileSystem, (h))

/* SAVERESTOREDATA (0x574 bytes) and its entity table */
typedef struct { int id; w26_edict_t *pent; int location, size, flags, classname; } w34_entitytable_t;   /* 0x18 */
typedef struct { char mapName[32]; char landmarkName[32]; w26_edict_t *pentLandmark; vec3_t vecLandmarkOrigin; } w34_levellist_t;   /* 0x50 */
#define W34_MAX_LEVEL_CONNECTIONS 16
typedef struct {
    char *pBaseData;                /* +000 */
    char *pCurrentData;             /* +004 */
    int size;                       /* +008 */
    int bufferSize;                 /* +00C */
    int tokenSize;                  /* +010 */
    int tokenCount;                 /* +014 */
    char **pTokens;                 /* +018 */
    int currentIndex;               /* +01C */
    int tableCount;                 /* +020 */
    int connectionCount;            /* +024 */
    w34_entitytable_t *pTable;      /* +028 */
    w34_levellist_t levelList[W34_MAX_LEVEL_CONNECTIONS];   /* +02C */
    int fUseLandmark;               /* +52C */
    char szLandmarkName[20];        /* +530 */
    vec3_t vecLandmarkOffset;       /* +544 */
    float time;                     /* +550 */
    char szCurrentMapName[32];      /* +554 */
} w34_saverestore_t;
_Static_assert(sizeof(w34_saverestore_t) == 0x574 && __builtin_offsetof(w34_saverestore_t, fUseLandmark) == 0x52C, "w34 saverestore");
typedef struct { char mapName[32]; char comment[80]; int mapCount; } w34_gameheader_t;   /* GAME_HEADER */
#define W34_SAVEFILE_TAG 0x5641534A          /* 'JSAV' */
#define W34_SAVEGAME_VERSION 0x71
typedef struct { const char *pBSPName; const char *pTitleName; } w34_titlecomment_t;
GLOBAL(w34_titlecomment_t, gTitleComments[27]);            /* 378040 */
GLOBAL(void *, gSaveDataPtr);                              /* 63B09C gGlobalVariables.pSaveData */
#define gGlobalVariables_pSaveData (*(w34_saverestore_t **)&gSaveDataPtr)
GLOBAL(char, g_szSaveGameDirectory[0x104]);                /* 43E110 */
GLOBAL(int, g_hfind);                                      /* 379D40 (Sys_FindFirst's handle, -1 when closed) */
GLOBAL(byte, gGameHeaderDescription[1]);                   /* 377E78 (TYPEDESCRIPTION[3]) */
GLOBAL(int, cl_intermission);                              /* 74A27C */
typedef void (*w34_savewritefields_t)(void *pSaveData, const char *pname, void *pBaseData, void *pFields, int fieldCount);
#define gEntityInterface_SaveWriteFields ((w34_savewritefields_t)gEntityInterface.pfnSaveWriteFields)
#define gEntityInterface_SaveReadFields ((w34_savewritefields_t)gEntityInterface.pfnSaveReadFields)
#define gEntityInterface_RestoreGlobalState ((void (*)(void *))gEntityInterface.pfnRestoreGlobalState)
#define gEntityInterface_ResetGlobalState ((void (*)(void))gEntityInterface.pfnResetGlobalState)
#define gEntityInterface_SaveGlobalState ((void (*)(void *))gEntityInterface.pfnSaveGlobalState)
typedef struct { byte pad[0x28]; const char *pMessage; } w34_textmessage_t;   /* client_textmessage_t */
w34_textmessage_t *TextMessageGet(const char *pName);      /* 0B0E40 */
void CL_HudMessage(const char *name);                      /* 02B710 (ecx = name) */
double fmod(double x, double y);
int isdigit(int c);
void *Mem_Calloc(int num, int size);                       /* 0C91A0 */
void SCR_BeginLoadingPlaque(void);                         /* 055CB0 */
void Cvar_SetValue(const char *name, float value);         /* 0421F0 */
int rename(const char *from, const char *to);
int sprintf(char *b, const char *fmt, ...);

/* host_cmd.c: the save game code */
const char *Host_SaveGameDirectory(void);                  /* 0607A0 */
void Host_SavegameComment(char *pszBuffer);                /* 0607D0 */
void Host_SaveAgeList(const char *pName, int count);       /* 060930 (ebx = pName, ecx = count) */
int Host_ValidSave(void);                                  /* 060AF0 */
w34_saverestore_t *SaveInit(int size);                     /* 060BB0 */
int SaveGameSlot(const char *pSaveName, const char *pSaveComment);   /* 060D20 (ecx = pSaveComment) */
void Host_Savegame_f(void);                                /* 061140 */
void Host_AutoSave_f(void);                                /* 0611E0 */
void FileCopy(w20_FileHandle_t pOutput, w20_FileHandle_t pInput, int fileSize);   /* 062EA0 (ebx = pInput, ecx = fileSize) */
void DirectoryCopy(const char *pPath, w20_FileHandle_t pFile);   /* 062F20 */
void DirectoryExtract(w20_FileHandle_t pFile, int fileCount);   /* 063100 (ecx = pFile) */
int DirectoryCount(const char *pPath);                     /* 063220 */
int SaveReadHeader(w20_FileHandle_t pFile, w34_gameheader_t *pHeader, int readGlobalState);   /* 061220 (ebx = pFile) */
void Host_Loadgame_f(void);                                /* 0613E0 */
int Host_Load(const char *pName);                          /* 061450 (ecx = pName) */
#endif
