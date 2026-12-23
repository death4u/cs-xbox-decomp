/* detail_w50.c - DetailTexture.cpp (agent w50): binding the detail texture of a world texture on stage 2 */
#include "detail_w50.h"

/* the XDK's inline D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD2, s, t): one NV2A method into the push buffer.
 * The GXM layer replaces this (a per-vertex attribute of the immediate-mode vertex). */
void XGL_PushTexCoord2(float s, float t)
{
    DWORD *put = XGL_PushReserve();
    put[0] = NV097_SET_TEXCOORD2_2F;
    ((float *)put)[1] = s;
    ((float *)put)[2] = t;
    XGL_PushDone(put + 3);
}

/* 014340: DT_SetTextureCoordinates - the detail texture coordinate of the next vertex (R_RenderBrushPoly) */
void DT_SetTextureCoordinates(float s, float t)
{
    XGL_PushTexCoord2(s, t);
}

/* 014380: DT_EnableTextureStage - stage 2 modulates (2x) the detail texture over the result, wrapped, anisotropic,
 * its coordinates from set 2 through the texture matrix; once until DT_ClearRenderState */
void DT_EnableTextureStage(void)
{
    if (g_detailTextureBound) return;
    D3D__TextureState[2][D3DTSS_COLOROP] = D3DTOP_MODULATE2X;
    D3D__TextureState[2][D3DTSS_COLORARG1] = D3DTA_TEXTURE;
    D3D__TextureState[2][D3DTSS_COLORARG2] = D3DTA_CURRENT;
    D3D__TextureState[2][D3DTSS_ALPHAOP] = D3DTOP_SELECTARG1;
    D3D__TextureState[2][D3DTSS_ALPHAARG1] = D3DTA_CURRENT;
    D3D__TextureState[2][D3DTSS_ADDRESSU] = D3DTADDRESS_WRAP;
    D3D__TextureState[2][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    D3D__TextureState[2][D3DTSS_MAXMIPLEVEL] = 0;
    D3D__TextureState[2][D3DTSS_MAXANISOTROPY] = 4;
    D3D__TextureState[2][D3DTSS_MAGFILTER] = D3DTEXF_ANISOTROPIC;
    D3D__TextureState[2][D3DTSS_MINFILTER] = D3DTEXF_ANISOTROPIC;
    D3D__DirtyFlags |= 0x804;
    D3D__TextureState[2][D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
    D3DDevice_SetTextureState_TexCoordIndex(2, 2);
    D3D__TextureState[2][D3DTSS_TEXTURETRANSFORMFLAGS] = D3DTTFF_COUNT2;
    g_detailTextureBound = 1;
    D3D__DirtyFlags |= 0x400;
}

/* a texture matrix that scales s and t */
static void DT_SetTextureMatrix(float scaleS, float scaleT)
{
    float m[16] = { 0 };
    float *dst = D3DDEVICE_TRANSFORM(D3D__pDevice, D3DTS_TEXTURE2);
    int i;
    m[0] = scaleS;
    m[5] = scaleT;
    m[10] = 1.0f;
    m[15] = 1.0f;
    for (i = 0; i < 16; i++) ((DWORD *)dst)[i] = ((DWORD *)m)[i];
}

/* 014430: DT_ClearRenderState - stage 2 off, identity texture matrix, no texture */
void DT_ClearRenderState(void)
{
    if (!g_detailTextureBound) return;
    D3D__TextureState[2][D3DTSS_COLOROP] = D3DTOP_DISABLE;
    D3D__TextureState[2][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    D3D__DirtyFlags |= 0x800 | 0x400;
    DT_SetTextureMatrix(1.0f, 1.0f);
    D3D__TextureState[2][D3DTSS_TEXTURETRANSFORMFLAGS] = 0;
    D3DDevice_SetTexture(2, 0);
    g_detailTextureBound = 0;
    g_detailTextureLast = -1;
}

void DT_ResetTextureStage(void)
{
    DT_ClearRenderState();
}

/* the detail texture entry of a GL texture, NULL when it has none loaded */
static detailtex_t *DT_Lookup(int texnum, int *found)
{
    dtmap_node *it;
    detailtex_t *info;
    DTMap_Find(&g_detailTextureMap, &it, &texnum);
    *found = it != g_detailTextureMap.head;
    if (!*found) return 0;
    info = it->val;
    if (!info->detailTexnum || !info->texnum) info = 0;
    return info;
}

/* 014530: DT_BindDetailTexture - stage 2 with the detail texture of texnum (the grey default when its entry has no
 * texture loaded); 0 when texnum has no entry.  Nothing to do when it is still bound. */
int DT_BindDetailTexture(int texnum)
{
    detailtex_t *info;
    void *texture;
    int found;
    if (g_detailTextureLast == texnum) {
        /* D3DDevice_GetTexture(2) inline (AddRef), then Release */
        DWORD *t = D3DDEVICE_TEXTURE(D3D__pDevice, 2);
        if (t) {
            if (!(*t & 0xFFFF) && (*t & 0x70000) == 0x50000 && t[5]) D3DResource_AddRef((void *)t[5]);
            (*t)++;
        }
        t = D3DDEVICE_TEXTURE(D3D__pDevice, 2);
        if (t) {
            D3DResource_Release(t);
            return 1;
        }
    }
    info = DT_Lookup(texnum, &found);
    if (!found) return 0;
    DT_EnableTextureStage();
    texture = g_defaultDetailTexture;
    if (info) {
        DT_SetTextureMatrix(info->scaleS, info->scaleT);
        texture = xgl_textures[info->detailTexnum].d3dTexture;
    } else
        DT_SetTextureMatrix(1.0f, 1.0f);
    D3D__DirtyFlags |= 0x400;
    D3DDevice_SetTexture(2, texture);
    g_detailTextureLast = texnum;
    return 1;
}

/* 0146C0: DetailTexture_Find - the detail texture of a GL texture and its repeat rate (the world mesh draws it with
 * its own vertex shader); NULL when it has none */
void *DetailTexture_Find(int texture, float *scaleS, float *scaleT)
{
    detailtex_t *info;
    void *d3dtex;
    float s;
    int found;
    info = DT_Lookup(texture, &found);
    if (!found) return 0;
    s = 1.0f;
    d3dtex = g_defaultDetailTexture;
    *(DWORD *)scaleT = 0x3F800000;
    if (info) {
        *(DWORD *)scaleT = *(DWORD *)&info->scaleT;
        s = info->scaleS;
        d3dtex = xgl_textures[info->detailTexnum].d3dTexture;
    }
    *scaleS = s;
    g_detailTextureLast = texture;
    return d3dtex;
}

/* 014750: DT_SetRenderState - binds the detail texture of texnum when r_detailtextures is on; 0: none */
int DT_SetRenderState(int texnum)
{
    if (r_detailtextures.value == 0.0f) {
        DT_ClearRenderState();
        return 0;
    }
    return DT_BindDetailTexture(texnum);
}

/* 014780: DT_GetDetailTexture (edx = texnum, ecx = scaleS) - DetailTexture_Find when r_detailtextures is on */
void *DT_GetDetailTexture(int texnum, float *scaleS, float *scaleT)
{
    if (r_detailtextures.value != 0.0f) return DetailTexture_Find(texnum, scaleS, scaleT);
    if (g_detailTextureBound) {
        g_detailTextureBound = 0;
        g_detailTextureLast = -1;
    }
    return 0;
}

/* 0147F0: DTMap_Find (ecx = m, eax = result, ebx = key) - map<int, detailtex_t *>::find */
dtmap_node **DTMap_Find(dtmap *m, dtmap_node **result, const int *key)
{
    dtmap_node *head = m->head, *where = head, *n = head->parent;
    while (!n->isnil) {
        if (n->key < *key) n = n->right;
        else {
            where = n;
            n = n->left;
        }
    }
    if (where == m->head || *key < where->key) where = m->head;
    *result = where;
    return result;
}

/* 014EA0: Xbox_IsSinglePlayer - a local game against bots (or the training map) */
int Xbox_IsSinglePlayer(void)
{
    if (!g_fOnlineGame && !g_fLinkGame && (g_iGameMode == 3 || g_iGameMode == 2)) return 1;
    return 0;
}

/* 014ED0: Xbox_IsTraining - the training map */
int Xbox_IsTraining(void)
{
    if (!g_fOnlineGame && !g_fLinkGame && g_iGameMode == 2) return 1;
    return 0;
}
