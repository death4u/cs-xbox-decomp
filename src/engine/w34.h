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
#define FS34_CreateDirHierarchy(p) W34_FST(0x1C, void, const char *, const char *)(g_pFileSystem, (p), NULL)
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
#define W34_SAVEGAME_TAG 0x564C4156          /* 'VALV' */
#define W34_FENTTABLE_PLAYER 0x80000000
#define W34_FENTTABLE_REMOVED 0x40000000
typedef struct {                    /* SAVE_HEADER */
    int saveId;                     /* never set */
    int version, skillLevel, entityCount, connectionCount, lightStyleCount;
    float time;                     /* +18 */
    char mapName[32];               /* +1C */
    char skyName[32];               /* +3C */
    int skyColor_r, skyColor_g, skyColor_b;
    float skyVec_x, skyVec_y, skyVec_z;
} w34_saveheader_t;
_Static_assert(sizeof(w34_saveheader_t) == 0x74, "w34 save header");
typedef struct { int index; char style[64]; } w34_savelightstyle_t;
typedef struct { char *name; short entityIndex; byte depth, flags; vec3_t position; } w34_decallist_t;   /* DECALLIST */
#define W34_MAX_DECALLIST 300
int DecalListCreate(w34_decallist_t *pList);               /* 0536D0 */
GLOBAL(byte, gSaveHeaderDescription[1]);                   /* 377EA8 (TYPEDESCRIPTION[13]) */
GLOBAL(byte, gAdjacencyDescription[1]);                    /* 377F78 [4] */
GLOBAL(byte, gEntityTableDescription[1]);                  /* 377FB8 [5] */
GLOBAL(byte, gLightstyleDescription[1]);                   /* 378008 [2] */
GLOBAL(w8_cvar_t, sv_skyname);                             /* 379AE8 */
GLOBAL(w8_cvar_t, sv_skycolor_r);                          /* 3798E4 */
GLOBAL(w8_cvar_t, sv_skycolor_g);                          /* 3798F8 */
GLOBAL(w8_cvar_t, sv_skycolor_b);                          /* 37990C */
GLOBAL(w8_cvar_t, sv_skyvec_x);                            /* 379920 */
GLOBAL(w8_cvar_t, sv_skyvec_y);                            /* 379934 */
GLOBAL(w8_cvar_t, sv_skyvec_z);                            /* 379948 */
GLOBAL(const char *, sv_lightstyles[64]);                  /* 62B318 */
typedef void (*w34_freeprivfn_t)(void *pEdict);
GLOBAL(w34_freeprivfn_t, gNewDLLFunctions);                /* 5EF4C0 (first member: pfnOnFreeEntPrivateData) */
#define gEntityInterface_ParmsChangeLevel (*(void (**)(void))((byte *)&gEntityInterface + 0x6C))
#define W34_FENTTABLE_GLOBAL 0x10000000
typedef struct w34_hunkblock_s { int size, unk; struct w34_hunkblock_s *next, *prev; } w34_hunkblock_t;   /* 0x10 */
typedef struct { w34_hunkblock_t *head, *tail; } w34_hunklist_t;
#define g_HunkList (*(w34_hunklist_t *)g_HunkList552324)    /* 552324 */
GLOBAL(int, sv_groupmask);                                 /* 551EC8 */
GLOBAL(byte, sv_areanodes[1]);                             /* 5E0F80 */
#define MOVETYPE_FOLLOW 12
#define FL_CLIENT 8
int SV_HullPointContents(void *hull, int num, const float *p);   /* 0B7B80 (edi = hull, eax = num, ebx = p) */
int SV_LinkContents(void *node, const float *pos);         /* 0B7C00 */
w26_edict_t *CreateNamedEntity(int className);             /* 077F20 */
void ED_Free(w26_edict_t *ed);                             /* 07B4D0 (esi = ed) */
void SV_LinkEdict(w26_edict_t *ent, int touch_triggers);   /* 0B79C0 (esi = ent) */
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

/* draw.c */
typedef struct { int filepos, disksize, size; char type, compression, pad1, pad2; char name[16]; } w34_lumpinfo_t;   /* lumpinfo_t */
typedef struct { char name[64]; struct { void *data; } cache; } w34_cachepic_t;   /* cachepic_t */
void *Hunk_TempAlloc(int size);                            /* 0C8FA0 */
void Cache_MakeRoom(int size);                             /* 0C89E0 */
int Draw_CacheReload(w20_cachewad_t *wad, w34_lumpinfo_t *pLump, w20_FileHandle_t hFile, w34_cachepic_t *pic, const char *name);
                                                           /* 043970 (ebx = pLump) */

/* hashpak.c */
typedef struct w34_resource_s {     /* resource_t (0x88) */
    char szFileName[64];
    int type, nIndex, nDownloadSize;   /* +40, +44, +48 */
    byte ucFlags;                   /* +4C */
    byte rgucMD5_hash[16];          /* +4D */
    byte playernum;                 /* +5D */
    byte rguc_reserved[32];         /* +5E */
    struct w34_resource_s *pNext, *pPrev;   /* +80, +84 */
} w34_resource_t;
_Static_assert(sizeof(w34_resource_t) == 0x88, "w34 resource");
typedef struct { w34_resource_t resource; int nOffset, nFileLength; } w34_hpakentry_t;   /* hash_pack_entry_t (0x90) */
typedef struct { int nEntries; w34_hpakentry_t *p_rgEntries; } w34_hpakdir_t;          /* hash_pack_directory_t */
typedef struct w34_hpakqueue_s {    /* hash_pack_queue_t (0x98) */
    char *pakname;                  /* +00 */
    w34_resource_t resource;        /* +04 */
    int datasize;                   /* +8C */
    void *data;                     /* +90 */
    struct w34_hpakqueue_s *next;   /* +94 */
} w34_hpakqueue_t;
_Static_assert(sizeof(w34_hpakqueue_t) == 0x98, "w34 hpak queue");
GLOBAL(void *, hash_pak_queue);                            /* 551D70 */
typedef struct { char szFileStamp[4]; int version; int nDirectoryOffset; } w34_hpakheader_t;   /* hash_pack_header_t */
GLOBAL(w34_hpakheader_t, hash_pack_header);                /* 6CE0F0 */
typedef struct { unsigned int buf[4]; unsigned int bits[2]; byte in[64]; } w34_md5ctx_t;   /* MD5Context_t */
void MD5Update(w34_md5ctx_t *ctx, const byte *data, unsigned int len);   /* 041220 (eax = data) */
void MD5Final(byte digest[16], w34_md5ctx_t *ctx);         /* 041320 (eax = digest, ebx = ctx) */
char *MD5_Print(const byte *hash);                         /* 041E30 (ebx = hash) */
void Q_memset(void *dest, int fill, int count);            /* 03DA50 (edx, eax, ecx) */
void COM_FixSlashes(char *pname);                          /* 03F430 (eax = pname) */
void COM_CopyFileChunk(w20_FileHandle_t dst, w20_FileHandle_t src, int nSize);   /* 03F6F0 (ebx = dst, edi = src) */
void COM_StripExtension(const char *in, char *out);        /* 03EE10 (esi = in) */
void HPAK_CreatePak(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource);   /* 05ABA0 */
void HPAK_FlushHostQueue(void);                            /* 0596E0 */
void HPAK_CheckSize(const char *pakname);                  /* 05BAB0 (ecx = pakname) */
GLOBAL(w8_cvar_t, hpk_maxsize);                            /* 3798D0 */
int HPAK_FindResource(w34_hpakdir_t *pDir, const byte *hash, w34_resource_t *pResourceEntry);   /* 059490 (eax = pDir, edx = hash) */
void HPAK_AddToQueue(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource);   /* 059500 (eax = pakname) */

/* host_cmd.c: the save game code (w32.h declared some of these under its test redirect) */
void *SaveGamestate(void);                                 /* 061680 */
void SaveExit(void *pSaveData);                            /* 060CE0 (esi = pSaveData) */
char *Host_FindRecentSave(char *pNameBuf);                 /* 060290 */
int LoadGamestate(const char *level, int createPlayers);   /* 0625A0 (ecx = level) */
void LoadAdjacentEntities(const char *pOldLevel, const char *pLandmarkName);   /* 062C30 */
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
void EntityPatchWrite(void *pSaveData, const char *level);   /* 062340 (ebx = pSaveData) */
void EntityPatchRead(void *pSaveData, const char *level);  /* 062490 */
void CL_Save(const char *name);                            /* 061CA0 */
void EntityInit(w26_edict_t *pEdict, int className);       /* 061DC0 (ecx = pEdict, eax = className) */
void *LoadSaveData(const char *level);                     /* 061E50 */
void ParseSaveTables(void *pSaveData, w34_saveheader_t *pHeader, int updateGlobals);   /* 062110 (esi = pSaveData) */
int EntryInTable(void *pSaveData, const char *pMapName, int index);   /* 062870 (eax, ebx, ecx) */
void LandmarkOrigin(void *pSaveData, float *output, const char *pLandmarkName);   /* 0628D0 (edx = pLandmarkName) */
int EntityInSolid(w26_edict_t *pent);                      /* 062960 (eax = pent) */
int CreateEntityList(void *pSaveData, int levelMask);      /* 062A30 (edi = pSaveData) */
void Host_EndSection(const char *pszSection);              /* 064720 */
void Host_Loadgame_f(void);                                /* 0613E0 */
int Host_Load(const char *pName);                          /* 061450 (ecx = pName) */
#endif
