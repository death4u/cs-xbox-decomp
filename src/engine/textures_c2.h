/* textures_c2.h - the texture lumps of the .wad files a map names (GoldSrc textures.c) */
#ifndef TEXTURES_C2_H
#define TEXTURES_C2_H
#include "model_w10.h"
#ifndef NULL
#define NULL ((void *)0)
#endif
/* the module's own functions, not the originals the model loader's tests call */
#undef TEX_CleanupWadInfo
#undef TEX_LoadLump
#undef TEX_AddAnimatingTextures
#undef TEX_InitFromWad
typedef struct { int filepos, disksize, size; char type, compression, pad1, pad2; char name[16]; } lumpinfo_t;
typedef struct { lumpinfo_t lump; int iTexFile; } texlumpinfo_t;        /* iTexFile: index in texfiles */
_Static_assert(sizeof(texlumpinfo_t) == 0x24, "texlumpinfo_t");
#define MAX_TEXFILES 128
#define MAX_MAP_TEXTURES 512
GLOBAL(int, nTexFiles);                              /* 551FEC */
GLOBAL(texlumpinfo_t *, lumpinfo);                   /* 551FF0: sorted by name */
GLOBAL(int, nTexLumps);                              /* 551FF4 */
GLOBAL(FileHandle_t, texfiles[MAX_TEXFILES]);        /* 5EECA0 */
GLOBAL(int, tex_nummiptex);                          /* 5E6C8C */
GLOBAL(char, tex_miptex[MAX_MAP_TEXTURES][64]);      /* 5E6CA0: names */
#define FS_Seek(f, pos, type) ((void (FSW10_THISCALL *)(IFileSystem *, FileHandle_t, int, int))g_pFileSystem->vtbl->pad1[0])(g_pFileSystem, (f), (pos), (type))
void eng_Q_strncpy(char *dest, const char *src, int count);                       /* 03DB40 */
int FindMiptex(const char *name);
void CleanupName(const char *in, char *out);                                  /* 0AFCB0: upper case, padded to 16 bytes */
int lump_sorter_by_name(const texlumpinfo_t *lump1, const texlumpinfo_t *lump2);   /* 0AFD10 */
#endif
