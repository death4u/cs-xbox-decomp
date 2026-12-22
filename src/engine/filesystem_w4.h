/* filesystem_w4.h - the engine's IFileSystem interface (C++ object, thiscall methods), as the original calls it */
#ifndef FILESYSTEM_W4_H
#define FILESYSTEM_W4_H
#ifdef DECOMP_TEST
#define FS_THISCALL __attribute__((thiscall))
#else
#define FS_THISCALL
#endif
typedef void *FileHandle_t;
typedef struct IFileSystem_s IFileSystem;
typedef struct {
    void *pad0[12];
    void (FS_THISCALL *Close)(IFileSystem *fs, FileHandle_t file);                          /* +30 */
    void *pad1[1];
    unsigned int (FS_THISCALL *Tell)(IFileSystem *fs, FileHandle_t file);                  /* +38 */
    void *pad2[6];
    int (FS_THISCALL *Read)(IFileSystem *fs, void *output, int size, FileHandle_t file);    /* +54 */
    int (FS_THISCALL *Write)(IFileSystem *fs, const void *input, int size, FileHandle_t file); /* +58 */
} IFileSystemVtbl;
struct IFileSystem_s { const IFileSystemVtbl *vtbl; };
extern IFileSystem *g_pFileSystem;       /* 438C28 */
#define FS_Read(buf, size, f) g_pFileSystem->vtbl->Read(g_pFileSystem, (buf), (size), (f))
#define FS_Write(buf, size, f) g_pFileSystem->vtbl->Write(g_pFileSystem, (buf), (size), (f))
#endif
