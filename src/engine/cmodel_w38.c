/* cmodel_w38.c - cmodel.c leftovers (agent w38) */
#include "w38.h"

/* strcat, inlined */
static void strcat_w38(char *dst, const char *src)
{
    while (*dst)
        dst++;
    while ((*dst++ = *src++) != 0)
        ;
}

/* 03D040: CM_CalcPAS - gPVS: every leaf's decompressed PVS row; gPAS: each row or'ed with the rows of the leafs it
 * sees.  The Xbox build reads both from D:\cstrike\<map>.pas in the language archive when it is there */
void CM_CalcPAS(w38_model_t *pModel)
{
    char name[0x104] = "D:\\cstrike\\";
    sxwad_t *w;
    int num, rowbytes, rowwords, count, i, j, k, l, bitbyte, index;
    byte *scan, *src;
    unsigned int *dest;

    strcat_w38(name, pModel->name);
    strcat_w38(name, ".pas");
    COM_FixSlashes_hpk_w38(name);
    if (g_pLangFile && SXWad_EntrySize(*g_pLangFile, name) != (unsigned)-1 && SXWad_OpenEntry(*g_pLangFile, name)) {
        if (gPAS)
            free(gPAS);
        if (gPVS)
            free(gPVS);
        gPAS = NULL;
        gPVS = NULL;
        SXWad_Read(*g_pLangFile, &num, 4);
        SXWad_Read(*g_pLangFile, &gPVSRowBytes, 4);
        gPVS = malloc(num);
        memset(gPVS, 0, num);
        gPAS = malloc(num);
        memset(gPAS, 0, num);
        SXWad_Read(*g_pLangFile, gPVS, num);
        SXWad_Read(*g_pLangFile, gPAS, num);
        w = *g_pLangFile;               /* SXWad_CloseEntry, inlined */
        if (w->open) {
            inflateEnd(&w->zs);
            w->ent_offset = 0;
            w->ent_csize = 0;
            w->ent_size = 0;
            w->out_pos = 0;
            w->open = 0;
        }
        return;
    }
    if (gPAS)
        free(gPAS);
    if (gPVS)
        free(gPVS);
    gPAS = NULL;
    gPVS = NULL;
    num = pModel->numleafs;
    rowbytes = (num + 7) >> 3;
    gPVSRowBytes = (rowbytes + 3) & ~3;
    rowwords = gPVSRowBytes >> 2;
    count = num + 1;
    gPVS = malloc(gPVSRowBytes * count);
    memset(gPVS, 0, gPVSRowBytes * count);
    scan = gPVS;
    for (i = 0; i < count; i++, scan += gPVSRowBytes)
        CM_DecompressPVS(pModel->leafs[i].compressed_vis, scan, rowbytes);
    gPAS = malloc(gPVSRowBytes * count);
    memset(gPAS, 0, gPVSRowBytes * count);
    scan = gPVS;
    dest = (unsigned int *)gPAS;
    for (i = 0; i < count; i++, dest += rowwords, scan += gPVSRowBytes) {
        Q_memcpy_w14(dest, scan, gPVSRowBytes);
        for (j = 0; j < gPVSRowBytes; j++) {
            bitbyte = scan[j];
            if (!bitbyte)
                continue;
            for (k = 0; k < 8; k++) {
                if (!(bitbyte & (1 << k)))
                    continue;
                index = (j << 3) + k + 1;
                if (index >= count || index <= 0)
                    continue;
                src = gPVS + index * gPVSRowBytes;
                for (l = 0; l < rowwords; l++)
                    dest[l] |= ((unsigned int *)src)[l];
            }
        }
    }
}
