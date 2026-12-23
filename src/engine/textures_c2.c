/* textures_c2.c - textures from .wad files (GoldSrc textures.c; the Xbox maps ship with .xpr textures, this path is only for others) */
#include "textures_c2.h"
void eng_Con_SafePrintf(const char *format, const char *arg);                 /* 0408A0 (note: Con_Printf without a screen update) */
void *bsearch(const void *key, const void *base, size_t count, size_t width, int (*compare)(const texlumpinfo_t *, const texlumpinfo_t *));

/* 0B00C0: TEX_CleanupWadInfo */
void TEX_CleanupWadInfo(void)
{
    if (lumpinfo) {
        free(lumpinfo);
        lumpinfo = NULL;
    }
    for (int i = 0; i < nTexFiles; i++) {
        FS_Close(texfiles[i]);
        texfiles[i] = NULL;
    }
    nTexLumps = 0;
    nTexFiles = 0;
}

/* 0B0130: TEX_LoadLump - returns the size of the lump, 0 if no .wad has it */
int TEX_LoadLump(const char *name, byte *dest)
{
    texlumpinfo_t key, *found;
    CleanupName(name, key.lump.name);
    found = bsearch(&key, lumpinfo, nTexLumps, sizeof(texlumpinfo_t), lump_sorter_by_name);
    if (!found) {
        eng_Con_SafePrintf("WARNING: texture lump \"%s\" not found\n", name);
        return 0;
    }
    FS_Seek(texfiles[found->iTexFile], found->lump.filepos, 0);
    if (FS_Read(dest, found->lump.disksize, texfiles[found->iTexFile]) != found->lump.disksize) Sys_Error("File read failure");
    return found->lump.disksize;
}

/* 0B01F0: FindMiptex - index of a texture name, a new one if it is not there yet */
int FindMiptex(const char *name)
{
    int i;
    for (i = 0; i < tex_nummiptex; i++)
        if (Q_strncasecmp(name, tex_miptex[i], 99999) == 0) return i;
    if (tex_nummiptex == MAX_MAP_TEXTURES) Sys_Error("Exceeded MAX_MAP_TEXTURES");
    eng_Q_strncpy(tex_miptex[i], name, 63);
    tex_miptex[i][63] = 0;
    tex_nummiptex++;
    return i;
}

/* 0B02F0: TEX_AddAnimatingTextures - all frames (+0 - +9, +A - +J) of the animated and random textures the map names */
void TEX_AddAnimatingTextures(void)
{
    int base = tex_nummiptex;
    char name[32];
    for (int i = 0; i < base; i++) {
        if (tex_miptex[i][0] != '+' && tex_miptex[i][0] != '-') continue;
        eng_Q_strncpy(name, tex_miptex[i], 31);
        name[31] = 0;
        for (int j = 0; j < 20; j++) {
            name[1] = j < 10 ? '0' + j : 'A' + j - 10;
            for (int k = 0; k < nTexLumps; k++)
                if (strcmp(name, lumpinfo[k].lump.name) == 0) {
                    FindMiptex(name);
                    break;
                }
        }
    }
}
