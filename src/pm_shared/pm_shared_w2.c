/* pm_shared_w2.c - the game's shared player movement (hlsdk pm_shared.c; decompiled from default.xbe) */
#include "pm_defs_w2.h"

extern playermove_t *pmove;   /* 552C34, defined in pm_trace_w2.c */

/* 1A1D90: PM_AddToTouched (eax = impactvelocity): adds the trace to the touch list unless its entity is there */
int PM_AddToTouched(pmtrace_t tr, float *impactvelocity)
{
    int i;
    for (i = 0; i < pmove->numtouch; i++)
        if (pmove->touchindex[i].ent == tr.ent) break;
    if (i != pmove->numtouch) return 0;
    tr.deltavelocity[0] = impactvelocity[0];
    tr.deltavelocity[1] = impactvelocity[1];
    tr.deltavelocity[2] = impactvelocity[2];
    if (pmove->numtouch >= MAX_PHYSENTS) pmove->Con_DPrintf("Too many entities were touched!\n");
    pmove->touchindex[pmove->numtouch++] = tr;
    return 1;
}

#define MAX_TEXTURES 512
#define CBTEXTURENAMEMAX 13
#define CHAR_TEX_CONCRETE 'C'
GLOBAL(int, pm_gcTextures);                                          /* 552C38 */
GLOBAL(char, pm_grgszTextureName[MAX_TEXTURES][CBTEXTURENAMEMAX]);   /* 543AD0 */
GLOBAL(char, pm_grgchTextureType[MAX_TEXTURES]);                     /* 5454D0 */
GLOBAL(int, pm_bTextureTypeInit);                                    /* 552C40 */
int stricmp(const char *a, const char *b);
int strnicmp(const char *a, const char *b, unsigned n);
int isspace(int c);
int isalpha(int c);
int toupper(int c);

static void pm_strcpy(char *d, const char *s) { while ((*d++ = *s++)) ; }

/* 1A1040: PM_SwapTextures (edi = i) */
void PM_SwapTextures(int j, int i)
{
    char szTemp[16];
    pm_strcpy(szTemp, pm_grgszTextureName[i]);
    char chTemp = pm_grgchTextureType[i];
    pm_strcpy(pm_grgszTextureName[i], pm_grgszTextureName[j]);
    pm_grgchTextureType[i] = pm_grgchTextureType[j];
    pm_strcpy(pm_grgszTextureName[j], szTemp);
    pm_grgchTextureType[j] = chTemp;
}

/* 1A10D0: PM_SortTextures (bubble sort by name) */
void PM_SortTextures(void)
{
    for (int i = 0; i < pm_gcTextures; i++)
        for (int j = i + 1; j < pm_gcTextures; j++)
            if (stricmp(pm_grgszTextureName[i], pm_grgszTextureName[j]) > 0) PM_SwapTextures(j, i);
}

/* 1A1140: PM_InitTextureTypes: reads sound/materials.txt ("<type letter> <texture name>" per line) once */
void PM_InitTextureTypes(void)
{
    char buffer[512];
    int filePos;
    if (pm_bTextureTypeInit) return;
    for (int k = 0; k < MAX_TEXTURES * CBTEXTURENAMEMAX; k++) (&pm_grgszTextureName[0][0])[k] = 0;
    for (int k = 0; k < MAX_TEXTURES; k++) pm_grgchTextureType[k] = 0;
    for (int k = 0; k < 512; k++) buffer[k] = 0;
    pm_gcTextures = 0;
    int fileSize = pmove->COM_FileSize("sound/materials.txt");
    byte *pMemFile = pmove->COM_LoadFile("sound/materials.txt", 5, 0);
    if (!pMemFile) return;
    filePos = 0;
    while (pmove->memfgets(pMemFile, fileSize, &filePos, buffer, 511) && pm_gcTextures < MAX_TEXTURES) {
        int i = 0;
        while (buffer[i] && isspace(buffer[i])) i++;
        if (!buffer[i] || buffer[i] == '/' || !isalpha(buffer[i])) continue;
        pm_grgchTextureType[pm_gcTextures] = toupper(buffer[i++]);
        while (buffer[i] && isspace(buffer[i])) i++;
        if (!buffer[i]) continue;
        int j = i;
        while (buffer[j] && !isspace(buffer[j])) j++;
        if (!buffer[j]) continue;
        if (j > CBTEXTURENAMEMAX - 1 + i) j = CBTEXTURENAMEMAX - 1 + i;
        buffer[j] = 0;
        pm_strcpy(pm_grgszTextureName[pm_gcTextures++], &buffer[i]);
    }
    pmove->COM_FreeFile(pMemFile);
    PM_SortTextures();
    pm_bTextureTypeInit = 1;
}

/* 1A1380: PM_FindTextureType: binary search of the sorted table, concrete when unknown */
char PM_FindTextureType(char *name)
{
    int left = 0, right = pm_gcTextures - 1;
    while (left <= right) {
        int pivot = (left + right) / 2;
        int val = strnicmp(name, pm_grgszTextureName[pivot], CBTEXTURENAMEMAX - 1);
        if (val == 0) return pm_grgchTextureType[pivot];
        if (val > 0) left = pivot + 1;
        else if (val < 0) right = pivot - 1;
    }
    return CHAR_TEX_CONCRETE;
}
