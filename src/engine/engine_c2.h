/* engine_c2.h - what the engine modules of chat2 share: cvars, commands, console, common.c, the file system.  sv_game_w6.h or another
 * header that declares cvar_t, qboolean and byte must come first (server_c2.h does that). */
#ifndef ENGINE_C2_H
#define ENGINE_C2_H
#define ARRAYSIZE(a) ((int)(sizeof(a) / sizeof((a)[0])))
/* inlined by the original's compiler */
static inline int strlen_(const char *s) { int n = 0; while (s[n]) n++; return n; }
static inline int strcmp_(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *(const byte *)a - *(const byte *)b; }
static inline void strcpy_(char *d, const char *s) { while ((*d++ = *s++)) ; }
static inline void COM_FixSlashes(char *s) { while (*s) { if (*s == '/') *s = '\\'; s++; } }
static inline void Q_strncpy(char *dest, const char *src, int size)     /* Q_strncpy(dest, src, size - 1) and the terminator */
{
    Q_strncpy_inl(dest, src, size - 1);
    dest[size - 1] = 0;
}
int Q_strlen(const char *s);                                /* 03DB70 (ecx) */
void Q_strcpy(char *dest, const char *src);                 /* 03DB20 (ecx, edx) */
void COM_StripExtension(const char *in, char *out);         /* 03EE10 (esi) */
void COM_FileBase(const char *in, char *out);               /* 03EED0 (edi, ebx) */
void COM_DefaultExtension(char *path, const char *ext);     /* 03EF20 (edx) */
char *eng_COM_Parse(char *data);                            /* 03EF80 (eax) */
byte *COM_LoadFile(const char *path, int usehunk, int *pLength);    /* 03F540 */
void TrimSpace(const char *source, char *dest);             /* 0B0740 (edx, ebx) */
int COM_CheckParm(const char *parm);                        /* 03F160 (edi) */
void COM_CreatePath(char *path);                            /* 03F450 (edi) */
byte *COM_LoadFileForMe(const char *filename, int *length); /* 03FD30 */
char *Info_ValueForKey(const char *s, const char *key);     /* 065290 */
void Info_Print(const char *s);                             /* 0659E0 (ecx) */
void Info_RemovePrefixedKeys(char *s, char prefix);         /* 0654B0 (esi, bl) */
int build_number(void);                                     /* 01BDE0 */
GLOBAL(char, eng_com_token[1024]);                          /* 747DC0 */
GLOBAL(char, com_gamedir[]);                                /* 7481E0 */
GLOBAL(char, gpszVersionString[]);                          /* 7481C0 */

/* Info_SetValueForKey as the compiler inlines it */
static inline void Info_SetValueForKey_inl(char *s, const char *key, const char *value, int maxsize)
{
    if (key[0] == '*') Con_Printf("Can't set * keys\n");
    else Info_SetValueForStarKey(s, key, value, maxsize);
}

/* md5.c */
typedef struct { unsigned int buf[4], bits[2]; byte in[64]; } MD5Context_t;
MD5Context_t *MD5Init(MD5Context_t *context);               /* 0411F0 (eax) */
void MD5Update(MD5Context_t *context, const byte *buf, unsigned int len);   /* 041220 */
void MD5Final(byte digest[16], MD5Context_t *context);      /* 041320 (eax, ebx) */
char *MD5_Print(const byte hash[16]);                       /* 041E30 (ebx) */

/* the C library */
int time(int *t);
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };
struct tm *localtime(const int *t);                         /* 22D9D3 */
int atol(const char *s);
int _snprintf(char *buf, size_t n, const char *fmt, ...);

/* cvars */
#define FCVAR_SERVER 4
#define FCVAR_PROTECTED 0x20
#define FCVAR_UNLOGGED 0x100
GLOBAL(cvar_t *, cvar_vars);                                /* 551924 */
static inline const char *Cvar_VariableString_inl(const char *name) { cvar_t *var = Cvar_FindVar(name); return var ? var->string : g_pszCvarNull; }
static inline void Cvar_Set_inl(const char *name, const char *value) { cvar_t *var = Cvar_FindVar(name); if (var) Cvar_DirectSet(var, value); }

/* commands: Cmd_Argc / Cmd_Argv as the compiler inlines them (each calls an empty debug hook first) */
typedef void (*cmdargchook_t)(void);
typedef void (*cmdargvhook_t)(int *arg);
GLOBAL(cmdargchook_t, g_pfnCmdArgcHook);                    /* 378558 */
GLOBAL(cmdargvhook_t, g_pfnCmdArgvHook);                    /* 37855C */
GLOBAL(int, cmd_argc);                                      /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);                               /* 4251A8 */
GLOBAL(char *, cmd_null_string);                            /* 3720A8 */
GLOBAL(int, g_demoCommandsAllowed);                         /* 748648: cmd_source */
#define cmd_source g_demoCommandsAllowed
enum { src_client, src_command };                           /* cmd_source */
static inline int Cmd_Argc_inl(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline char *Cmd_Argv_inl(int arg) { g_pfnCmdArgvHook(&arg); return (unsigned int)arg < (unsigned int)cmd_argc ? cmd_argv[arg] : cmd_null_string; }
char *Engine_CmdArgv(int arg);                              /* 03C5E0 */
void Cmd_TokenizeString(char *text);                        /* 03C620 (eax) */
void Cmd_ExecuteString(const char *text, int src);          /* 03CA10 (eax = src) */

/* memory */
void *Mem_ZeroMalloc(int size);                             /* 0C9170 (eax) */
void Z_Free(void *p);                                       /* 0C8E60 */
char *CopyString(const char *in);                           /* 03C1E0 */

/* the file system (IFileSystem, slots that the engine uses) */
#ifdef DECOMP_TEST
#define ENG_THISCALL __attribute__((thiscall))
#else
#define ENG_THISCALL
#endif
typedef struct IFileSystem_s IFileSystem;
typedef struct {
    void *pad0[7];
    void (ENG_THISCALL *CreateDirHierarchy)(IFileSystem *self, const char *path, const char *pathID);           /* 1C */
    byte (ENG_THISCALL *FileExists)(IFileSystem *self, const char *name);                                       /* 20 */
    int (ENG_THISCALL *FileSize)(IFileSystem *self, const char *name);                                          /* 24 */
    void *pad1;
    void *(ENG_THISCALL *Open)(IFileSystem *self, const char *name, const char *options, const char *pathID);   /* 2C */
    void (ENG_THISCALL *Close)(IFileSystem *self, void *file);
    void (ENG_THISCALL *Seek)(IFileSystem *self, void *file, int pos, int seekType);
    int (ENG_THISCALL *Tell)(IFileSystem *self, void *file);
    int (ENG_THISCALL *Size)(IFileSystem *self, void *file);                                                    /* 3C */
    void *pad2[4];
    byte (ENG_THISCALL *EndOfFile)(IFileSystem *self, void *file);
    int (ENG_THISCALL *Read)(IFileSystem *self, void *out, int size, void *file);                               /* 54 */
    int (ENG_THISCALL *Write)(IFileSystem *self, const void *in, int size, void *file);
} IFileSystemVtbl;
struct IFileSystem_s { const IFileSystemVtbl *vtbl; };
CHECKOFF(IFileSystemVtbl, Open, 0x2C); CHECKOFF(IFileSystemVtbl, Size, 0x3C); CHECKOFF(IFileSystemVtbl, Read, 0x54);
GLOBAL(IFileSystem *, g_pFileSystem);                       /* 438C28 */
#define FS_Open(name, options) g_pFileSystem->vtbl->Open(g_pFileSystem, name, options, 0)
#define FS_Close(file) g_pFileSystem->vtbl->Close(g_pFileSystem, file)
#define FS_FileExists(name) g_pFileSystem->vtbl->FileExists(g_pFileSystem, name)
#define FS_FileSize(name) g_pFileSystem->vtbl->FileSize(g_pFileSystem, name)
void FS_FPrintf(void *file, const char *fmt, ...);          /* 0468A0 */
#endif
