/* pvs_w16.c - the potentially visible sets of the world (GoldSrc model.c / cmodel.c: Mod_LeafPVS, CM_DecompressPVS,
 * the precomputed PVS/PAS rows), 0x03CF30-0x03D03F, agent w16. */
#include "model_w10.h"
#include "w16_test_redirect.h"

#define MAX_MAP_LEAFS 8192
GLOBAL(byte, g_4253F0[MAX_MAP_LEAFS / 8]);     /* 4253F0: mod_novis, all visible (w8's name; Host_Init fills it) */
#define mod_novis g_4253F0
GLOBAL(byte, mod_decompressed[MAX_MAP_LEAFS / 8]);   /* 4257F8 */
GLOBAL(int, gPVSRowBytes);                      /* 4257F0 */
GLOBAL(byte *, gPVS);                           /* 5518EC: all rows decompressed at map load (CM_CalcPAS), or NULL */
GLOBAL(byte *, gPAS);                           /* 5518E8 */
void Q_memcpy(void *dest, const void *src, int count);      /* 03DAA0 (eax, ecx, edx) */
void CM_DecompressPVS(const byte *in, byte *decompressed, int byteCount);
byte *Mod_LeafPVS(mleaf_t *leaf, model_t *model);
byte *CM_LeafPVS(int leafnum);
byte *CM_LeafPAS(int leafnum);

/* 03CF30: Mod_LeafPVS (eax = leaf, edx = model) */
byte *Mod_LeafPVS(mleaf_t *leaf, model_t *model)
{
    if (leaf == model->leafs) return mod_novis;
    if (gPVS) return gPVS + (leaf - model->leafs) * gPVSRowBytes;
    if (!leaf->compressed_vis) return mod_novis;
    CM_DecompressPVS(leaf->compressed_vis, mod_decompressed, (model->numleafs + 7) >> 3);
    return mod_decompressed;
}

/* 03CFA0: CM_DecompressPVS (ecx = in, edx = byteCount; decompressed on the stack): run-length coded zeros */
void CM_DecompressPVS(const byte *in, byte *decompressed, int byteCount)
{
    byte *out = decompressed;
    int c;
    if (!in) {
        Q_memcpy(decompressed, mod_novis, byteCount);
        return;
    }
    while (out < decompressed + byteCount) {
        if (*in) {
            *out++ = *in++;
            continue;
        }
        c = in[1];
        in += 2;
        if (c) {
            int i;
            for (i = 0; i < c; i++) out[i] = 0;
            out += c;
        }
    }
}

/* 03D000: CM_LeafPVS: a precomputed row, or all visible */
byte *CM_LeafPVS(int leafnum)
{
    if (!gPVS) return mod_novis;
    return gPVS + leafnum * gPVSRowBytes;
}

/* 03D020: CM_LeafPAS */
byte *CM_LeafPAS(int leafnum)
{
    if (!gPAS) return mod_novis;
    return gPAS + leafnum * gPVSRowBytes;
}
