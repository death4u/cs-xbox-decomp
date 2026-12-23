/* d3dstate_w50.c - a stack of saved Direct3D device states (agent w50): D3DState_Push / D3DState_Pop around the
 * loading screen and other overlays.  Each entry is an XDK-style state block of the listed render and texture states,
 * the four textures, the vertex shader with its 96 constants and the pixel shader with its 8 constants. */
#include "water_w50.h"
#include "stl_w12.h"
void *malloc(unsigned n);
void free(void *p);

typedef struct {
    msvc_vec textureStates;        /* 000: DWORD[4] (one per stage) per listed texture state */
    msvc_vec renderStates;         /* 010: DWORD per listed render state */
    void *textures[4];             /* 020 */
    DWORD vertexShader;            /* 030 */
    float vsConstants[96][4];      /* 034: c0..c95 as the device keeps them (D3D__VertexShaderConstants[96..]) */
    unsigned char hasVSConstants;  /* 634 */
    DWORD pixelShader;             /* 638 */
    float psConstants[8][4];       /* 63C */
    unsigned char hasPSConstants;  /* 6BC */
} d3dstateblock_t;
_Static_assert(sizeof(d3dstateblock_t) == 0x6C0, "d3dstateblock_t");

GLOBAL(unsigned, d3dsb_numTextureStates);     /* 370FE8 */
GLOBAL(int, d3dsb_textureStates[]);           /* 370F70 */
GLOBAL(unsigned, d3dsb_numRenderStates);      /* 371164 */
GLOBAL(int, d3dsb_renderStates[]);            /* 370FF0 */
GLOBAL(msvc_ptrdeque, g_d3dStateStack);       /* 552F3C */
GLOBAL(float, D3D__VertexShaderConstants[192][4]);   /* 317298 */
GLOBAL(DWORD, D3D__DeviceFlags);              /* 314B48: D3D__Device.m_Flags */
#define D3DFLAG_PUREDEVICE 0x10
#ifdef DECOMP_TEST
#define D3DDevice_SetVertexShaderConstantNotInline c2o_D3DDevice_SetVertexShaderConstantNotInline
#endif
void D3DDevice_SetVertexShaderConstantNotInline(int hwRegister, const void *data, int dwords);   /* 307D50 (ecx, edx, stack) */
void D3DDevice_GetPixelShaderConstant(int reg, void *data, int count);        /* 305450 (stack reg, eax data, ecx count) */

d3dstateblock_t *D3DStateBlock_Construct(d3dstateblock_t *b);                 /* 0123E0 */
void D3DStateBlock_Capture(d3dstateblock_t *b);                                /* 0124A0 */
void D3DStateBlock_Apply(d3dstateblock_t *b);                                  /* 012630 */
void D3DState_Push(void);                                                      /* 012AE0 */
void D3DState_Pop(void);                                                       /* 012B20 */

/* 0123E0: D3DStateBlock_Construct (stdcall) - the two state vectors, zero filled */
d3dstateblock_t *D3DStateBlock_Construct(d3dstateblock_t *b)
{
    DWORD zero4[4] = { 0, 0, 0, 0 };
    void *zero = 0;
    Vec16_ConstructN(&b->textureStates, d3dsb_numTextureStates, zero4);
    VecPtr_ConstructN(&b->renderStates, d3dsb_numRenderStates, &zero);
    return b;
}

/* 0124A0: D3DStateBlock_Capture (stdcall) - the device's current state into b */
void D3DStateBlock_Capture(d3dstateblock_t *b)
{
    DWORD *rs = b->renderStates.first;
    unsigned i, s;
    void *dev;
    for (i = 0; i < d3dsb_numRenderStates; i++)
        rs[i] = D3D__RenderState[d3dsb_renderStates[i]];
    for (i = 0; i < d3dsb_numTextureStates; i++)
        for (s = 0; s < 4; s++)
            ((DWORD (*)[4])b->textureStates.first)[i][s] = D3D__TextureState[s][d3dsb_textureStates[i]];
    for (s = 0; s < 4; s++)
        b->textures[s] = D3D_GetTextureNoRef(s);
    dev = D3D__pDevice;
    b->vertexShader = D3DDEVICE_VERTEXSHADER(dev);
    if (b->vertexShader) {
        for (i = 0; i < 96 * 4; i++) ((DWORD *)b->vsConstants)[i] = ((DWORD *)D3D__VertexShaderConstants[96])[i];
        b->hasVSConstants = 1;
    } else
        b->hasVSConstants = 0;
    b->pixelShader = D3DDEVICE_PIXELSHADER(dev);
    if (b->pixelShader) {
        D3DDevice_GetPixelShaderConstant(0, b->psConstants, 8);
        b->hasPSConstants = 1;
    } else
        b->hasPSConstants = 0;
}

/* 012630: D3DStateBlock_Apply (stdcall) - b back onto the device (-1: a state not captured; textures only when set) */
void D3DStateBlock_Apply(d3dstateblock_t *b)
{
    DWORD *rs = b->renderStates.first;
    unsigned i, s;
    for (i = 0; i < d3dsb_numRenderStates; i++)
        if (rs[i] != (DWORD)-1)
            D3D_ApplyRenderState(d3dsb_renderStates[i], rs[i]);
    for (i = 0; i < d3dsb_numTextureStates; i++)
        for (s = 0; s < 4; s++) {
            DWORD v = ((DWORD (*)[4])b->textureStates.first)[i][s];
            if (v != (DWORD)-1)
                D3D_ApplyTextureState(s, d3dsb_textureStates[i], v);
        }
    for (s = 0; s < 4; s++)
        if (b->textures[s])
            D3DDevice_SetTexture(s, b->textures[s]);
    if (b->vertexShader != (DWORD)-1) {
        D3DDevice_SetVertexShader(b->vertexShader);
        if (b->hasVSConstants) {
            if (!(D3D__DeviceFlags & D3DFLAG_PUREDEVICE))
                for (i = 0; i < 96 * 4; i++) ((DWORD *)D3D__VertexShaderConstants[96])[i] = ((DWORD *)b->vsConstants)[i];
            D3DDevice_SetVertexShaderConstantNotInline(0x60, b->vsConstants, 0x180);
        }
    }
    if (b->pixelShader != (DWORD)-1) {
        D3DDevice_SetPixelShader(b->pixelShader);
        if (b->hasPSConstants)
            D3DDevice_SetPixelShaderConstant(0, b->psConstants, 8);
    }
}

/* 012AE0: D3DState_Push - the device state onto g_d3dStateStack */
void D3DState_Push(void)
{
    d3dstateblock_t *b = malloc(sizeof(d3dstateblock_t));
    if (b) b = D3DStateBlock_Construct(b);
    D3DStateBlock_Capture(b);
    DequePtr_PushBack(&g_d3dStateStack, (void *const *)&b);
}

/* 012B20: D3DState_Pop - the last pushed state back onto the device, then freed */
void D3DState_Pop(void)
{
    d3dstateblock_t *b;
    unsigned idx, blk;
    if (!g_d3dStateStack.size) return;
    idx = g_d3dStateStack.off + g_d3dStateStack.size - 1;
    blk = idx / DEQUE_PTR_BLOCK;
    if (g_d3dStateStack.mapsize <= blk) blk -= g_d3dStateStack.mapsize;
    b = g_d3dStateStack.map[blk][idx % DEQUE_PTR_BLOCK];
    if (--g_d3dStateStack.size == 0) g_d3dStateStack.off = 0;
    D3DStateBlock_Apply(b);
    if (b) {
        VecPair_Tidy(&b->textureStates);
        free(b);
    }
}
