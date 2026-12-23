#ifndef COM_LOADFILE_C2_H
#define COM_LOADFILE_C2_H
/* com_loadfile_c2.h - COM_LoadFile of common.c as the compiler inlined it: usehunk says where the text goes */
enum { LOADFILE_ZONE, LOADFILE_HUNK, LOADFILE_TEMPHUNK, LOADFILE_CACHE, LOADFILE_STACK, LOADFILE_MALLOC };
typedef void (*LoadFileHook)(const char **path, int *usehunk, int **length);
GLOBAL(LoadFileHook, g_pfnLoadFileHook);        /* 3785FC */
GLOBAL(IFileSystem *, g_pFileSystem);           /* 438C28 */
GLOBAL(CacheUser *, loadcache);                 /* 747DA0 */
GLOBAL(byte *, loadbuf);                        /* 748520 */
GLOBAL(int, loadsize);                          /* 74852C */
void COM_FileBase(const char *in, char *out);
void *Z_Malloc(int size);
void *Hunk_Alloc(int size);
static inline byte *COM_LoadFile_inl(const char *path, int usehunk, int *length)
{
    char base[32];
    byte *text;
    void *file;
    int size;
    g_pfnLoadFileHook(&path, &usehunk, &length);
    if (length) *length = 0;
    file = V_IFileSystem_Open(g_pFileSystem, path, "rb", NULL);
    if (!file) return NULL;
    size = V_IFileSystem_Size(g_pFileSystem, file);
    COM_FileBase(path, base);
    switch (usehunk) {
    case LOADFILE_HUNK: text = Hunk_Alloc(size + 1); break;
    case LOADFILE_TEMPHUNK: text = Hunk_TempAlloc(size + 1); break;
    case LOADFILE_ZONE: text = Z_Malloc(size + 1); break;
    case LOADFILE_CACHE: text = Cache_Alloc(loadcache, size + 1); break;
    case LOADFILE_STACK: text = size + 1 > loadsize ? Hunk_TempAlloc(size + 1) : loadbuf; break;
    case LOADFILE_MALLOC: text = malloc(size + 1); break;
    default:
        Sys_Error("COM_LoadFile: bad usehunk");
        text = NULL;
    }
    if (!text) {
        Sys_Error("COM_LoadFile: not enough space for %s", path);
        V_IFileSystem_Close(g_pFileSystem, file);
        return NULL;
    }
    text[size] = 0;
    V_IFileSystem_Read(g_pFileSystem, text, size, file);
    V_IFileSystem_Close(g_pFileSystem, file);
    if (length) *length = size;
    return text;
}
#endif
