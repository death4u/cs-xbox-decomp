/* water_w50.c - NewWater.cpp (agent w50): the shaded water surfaces and the XDK state-block code around them */
#include "water_w50.h"

/* the XDK's inline D3DDevice_SetRenderState */
void D3D_ApplyRenderState(int state, DWORD value)
{
    if (state < D3DRS_SIMPLE_MAX) {
        D3DDevice_SetRenderState_Simple(D3D__RenderStateEncodings[state], value);
        D3D__RenderState[state] = value;
    } else if (state < D3DRS_DEFERRED_MAX) {
        D3D__DirtyFlags |= D3D__DirtyFlagsRenderState[state - D3DRS_SIMPLE_MAX];
        D3D__RenderState[state] = value;
    } else if (state == D3DRS_PSTEXTUREMODES) {
        D3D__DirtyFlags |= D3DDIRTYFLAG_COMBINERS;
        D3DDEVICE_PSTEXTUREMODES(D3D__pDevice) = value;
        D3D__RenderState[state] = value;
    } else {
        switch (state) {
        case 0x89: D3DDevice_SetRenderState_VertexBlend(value); break;
        case 0x8A: D3DDevice_SetRenderState_FogColor(value); break;
        case 0x8B: D3DDevice_SetRenderState_FillMode(value); break;
        case 0x8C: D3DDevice_SetRenderState_BackFillMode(value); break;
        case 0x8D: D3DDevice_SetRenderState_TwoSidedLighting(value); break;
        case 0x8E: D3DDevice_SetRenderState_NormalizeNormals(value); break;
        case 0x8F: D3DDevice_SetRenderState_ZEnable(value); break;
        case 0x90: D3DDevice_SetRenderState_StencilEnable(value); break;
        case 0x91: D3DDevice_SetRenderState_StencilFail(value); break;
        case 0x93: D3DDevice_SetRenderState_CullMode(value); break;
        case 0x92: D3DDevice_SetRenderState_FrontFace(value); break;
        case 0x94: D3DDevice_SetRenderState_TextureFactor(value); break;
        case 0x95: D3DDevice_SetRenderState_ZBias(value); break;
        case 0x96: D3DDevice_SetRenderState_LogicOp(value); break;
        case 0x97: D3DDevice_SetRenderState_EdgeAntiAlias(value); break;
        case 0x98: D3DDevice_SetRenderState_MultiSampleAntiAlias(value); break;
        case 0x99: D3DDevice_SetRenderState_MultiSampleMask(value); break;
        case 0x9A: D3DDevice_SetRenderState_MultiSampleType(value); break;
        case 0x9B: D3DDevice_SetRenderState_MultiSampleMode(value); break;
        case 0x9C: D3DDevice_SetRenderState_ShadowFunc(value); break;
        case 0x9D: D3DDevice_SetRenderState_LineWidth(value); break;
        case 0x9E: D3DDevice_SetRenderState_SampleAlpha(value); break;
        case 0x9F: D3DDevice_SetRenderState_Dxt1NoiseEnable(value); break;
        case 0xA0: D3DDevice_SetRenderState_YuvEnable(value); break;
        case 0xA1: D3DDevice_SetRenderState_OcclusionCullEnable(value); break;
        case 0xA2: D3DDevice_SetRenderState_StencilCullEnable(value); break;
        case 0xA3: D3DDevice_SetRenderState_RopZCmpAlwaysRead(value); break;
        case 0xA4: D3DDevice_SetRenderState_RopZRead(value); break;
        case 0xA5: D3DDevice_SetRenderState_DoNotCullUncompressed(value); break;
        }
    }
}

/* one NV2A method with one argument into the push buffer */
static void D3D_PushMethod1(DWORD method, DWORD value)
{
    DWORD *put = XGL_PushReserve();
    put[0] = method;
    put[1] = value;
    XGL_PushDone(put + 2);
}

/* the XDK's inline D3DDevice_SetTextureStageState (border and colour-key colours written straight to the GPU) */
void D3D_ApplyTextureState(int stage, int type, DWORD value)
{
    if (type < D3DTSS_DEFERRED_TEXTURE_STATE_MAX) {
        D3D__DirtyFlags |= 1u << stage;
        D3D__TextureState[stage][type] = value;
    } else if (type < D3DTSS_DEFERRED_MAX) {
        D3D__DirtyFlags |= D3D__DirtyFlagsTextureState[type - D3DTSS_DEFERRED_TEXTURE_STATE_MAX];
        D3D__TextureState[stage][type] = value;
    } else if (type == D3DTSS_TEXCOORDINDEX) {
        D3DDevice_SetTextureState_TexCoordIndex(stage, value);
    } else if (type == D3DTSS_BORDERCOLOR) {
        D3D_PushMethod1(NV097_SET_TEXTURE_BORDER_COLOR(stage), value);
        D3D__TextureState[stage][D3DTSS_BORDERCOLOR] = value;
    } else if (type == D3DTSS_COLORKEYCOLOR) {
        D3D_PushMethod1(NV097_SET_COLOR_KEY_COLOR(stage), value);
        D3D__TextureState[stage][D3DTSS_COLORKEYCOLOR] = value;
    } else if (type <= 0x1B)
        D3DDevice_SetTextureState_BumpEnv(stage, type, value);
}

/* the XDK's inline D3DDevice_GetTexture followed by Release: the texture of a stage without keeping a reference */
void *D3D_GetTextureNoRef(int stage)
{
    DWORD *t = D3DDEVICE_TEXTURE(D3D__pDevice, stage), c;
    if (t) {
        if (!(*t & 0xFFFF) && (*t & 0x70000) == 0x50000 && t[5]) D3DResource_AddRef((void *)t[5]);
        (*t)++;
    }
    t = D3DDEVICE_TEXTURE(D3D__pDevice, stage);
    if (t) {
        c = *t;
        if ((c & 0xFFFF) == 1) {
            if ((c & 0x70000) == 0x50000 && t[5]) D3DResource_Release((void *)t[5]);
            c = *t;
            if (!(c & 0x780000)) {
                D3D_DestroyResource(t);
                return t;
            }
        }
        *t = c - 1;
    }
    return t;
}

/* 015400: Water_SaveState - the shaders, the listed render / texture states and the four textures */
void Water_SaveState(void)
{
    void *dev = D3D__pDevice;
    unsigned i, s;
    water_savedVertexShader = D3DDEVICE_VERTEXSHADER(dev);
    water_vertexShaderSet = 3;
    water_savedPixelShader = D3DDEVICE_PIXELSHADER(dev);
    water_pixelShaderSet = 4;
    for (i = 0; i < water_numRenderStates; i++)
        water_savedRenderStates[i] = D3D__RenderState[water_renderStates[i]];
    for (i = 0; i < water_numTextureStates; i++)
        for (s = 0; s < 4; s++)
            water_savedTextureStates[i][s] = D3D__TextureState[s][water_textureStates[i]];
    for (s = 0; s < 4; s++)
        water_savedTextures[s] = D3D_GetTextureNoRef(s);
}

/* 015540: Water_RestoreState - back to what Water_SaveState saw (-1: a state not saved) */
void Water_RestoreState(void)
{
    unsigned i, s;
    if (water_savedVertexShader != (DWORD)-1) {
        D3DDevice_SetVertexShader(water_savedVertexShader);
        water_vertexShaderSet = 3;
        water_savedVertexShader = (DWORD)-1;
    }
    if (water_savedPixelShader != (DWORD)-1) {
        D3DDevice_SetPixelShader(water_savedPixelShader);
        water_pixelShaderSet = 4;
        water_savedPixelShader = (DWORD)-1;
    }
    for (i = 0; i < water_numRenderStates; i++)
        if (water_savedRenderStates[i] != (DWORD)-1)
            D3D_ApplyRenderState(water_renderStates[i], water_savedRenderStates[i]);
    for (i = 0; i < water_numTextureStates; i++)
        for (s = 0; s < 4; s++)
            if (water_savedTextureStates[i][s] != (DWORD)-1)
                D3D_ApplyTextureState(s, water_textureStates[i], water_savedTextureStates[i][s]);
    for (s = 0; s < 4; s++)
        D3DDevice_SetTexture(s, water_savedTextures[s]);
}

/* 0159F0: Water_SetTextureStages - stage 0 the water (clamped), 1 the normal map frame, 2 bump environment (identity
 * matrix), 3 the environment; then the water shaders */
void Water_SetTextureStages(void)
{
    DWORD (*ts)[32] = D3D__TextureState;
    ts[0][D3DTSS_ADDRESSU] = D3DTADDRESS_CLAMP;
    ts[0][D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
    ts[0][D3DTSS_ADDRESSW] = D3DTADDRESS_CLAMP;
    ts[0][D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
    ts[0][D3DTSS_MAGFILTER] = D3DTEXF_LINEAR;
    D3D__DirtyFlags |= 1;
    ts[0][D3DTSS_MIPFILTER] = 0;
    D3DDevice_SetTexture(0, water_baseTexture);
    D3D__DirtyFlags |= 2;
    ts[1][D3DTSS_COLORSIGN] = 0xE0000000;
    ts[1][D3DTSS_ADDRESSU] = D3DTADDRESS_WRAP;
    ts[1][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    ts[1][D3DTSS_MINFILTER] = D3DTEXF_ANISOTROPIC;
    ts[1][D3DTSS_MAGFILTER] = D3DTEXF_ANISOTROPIC;
    ts[1][D3DTSS_MAXANISOTROPY] = 4;
    ts[1][D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
    D3DDevice_SetTexture(1, water_normalMaps[r_frameSeq17]);
    ts[2][D3DTSS_ADDRESSU] = D3DTADDRESS_WRAP;
    ts[2][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    ts[2][D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
    ts[2][D3DTSS_MAGFILTER] = D3DTEXF_LINEAR;
    D3D__DirtyFlags |= 4;
    ts[2][D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
    D3DDevice_SetTextureState_BumpEnv(2, D3DTSS_BUMPENVMAT00, 0x3F800000);
    D3DDevice_SetTextureState_BumpEnv(2, D3DTSS_BUMPENVMAT01, 0);
    D3DDevice_SetTextureState_BumpEnv(2, D3DTSS_BUMPENVMAT10, 0);
    D3DDevice_SetTextureState_BumpEnv(2, D3DTSS_BUMPENVMAT11, 0x3F800000);
    D3D__DirtyFlags |= 4;
    ts[2][D3DTSS_MINFILTER] = D3DTEXF_ANISOTROPIC;
    ts[2][D3DTSS_MAGFILTER] = D3DTEXF_ANISOTROPIC;
    ts[2][D3DTSS_MAXANISOTROPY] = 4;
    ts[2][D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
    D3DDevice_SetTexture(2, water_bumpTexture);
    ts[3][D3DTSS_ADDRESSU] = D3DTADDRESS_WRAP;
    ts[3][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    D3D__DirtyFlags |= 8;
    ts[3][D3DTSS_MINFILTER] = D3DTEXF_ANISOTROPIC;
    ts[3][D3DTSS_MAGFILTER] = D3DTEXF_ANISOTROPIC;
    ts[3][D3DTSS_MAXANISOTROPY] = 4;
    ts[3][D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
    D3DDevice_SetTexture(3, water_envTexture);
    if (water_vertexShaderSet != 1) {
        D3DDevice_SetVertexShader(water_vertexShader);
        water_vertexShaderSet = 1;
    }
    if (water_pixelShaderSet != 2) {
        D3DDevice_SetPixelShader(water_pixelShader);
        water_pixelShaderSet = 2;
    }
}

/* 1 / an unsigned size (fild, + 2^32 when the top bit is set) */
static float W_InvSize(unsigned n)
{
    return (float)(1.0f / (xreal)n);
}

/* 015BC0: R_DrawSurfaceVerticesUP (eax = fa, edi = direction) - a turbulent (water) surface with the water shaders:
 * vertex shader constants c96 world-to-clip, c100 the plane normal (from the first three vertices, flipped with
 * direction), c101 the eye, c102..c106 texture scales; pixel shader constants 0, 1; each polygon as a triangle fan
 * of x y z s t (reversed with direction).  Device state saved before and restored after. */
void R_DrawSurfaceVerticesUP(w50_msurface_t *fa, int direction)
{
    float normal[4], eye[4], c[4];
    float b0, b1;
    xreal a0, a1, a2, b2;
    float *v;
    w50_glpoly_t *p;
    int i;
    normal[0] = normal[1] = normal[2] = normal[3] = 0;
    eye[0] = eye[1] = eye[2] = 0;
    eye[3] = 1.0f;
    Water_SaveState();
    Water_SetTextureStages();
    v = (float *)fa->polys->verts;
    a0 = (xreal)v[0] - v[7];
    a1 = (xreal)v[1] - v[8];
    a2 = (xreal)v[2] - v[9];
    b0 = (float)((xreal)v[14] - v[7]);
    b1 = (float)((xreal)v[15] - v[8]);
    b2 = (xreal)v[16] - v[9];
    if (direction) {
        normal[0] = (float)(b1 * a2 - b2 * a1);
        normal[1] = (float)(b2 * a0 - b0 * a2);
        normal[2] = (float)(b0 * a1 - b1 * a0);
    } else {
        normal[0] = (float)(b2 * a1 - b1 * a2);
        normal[1] = (float)(b0 * a2 - b2 * a0);
        normal[2] = (float)(b1 * a0 - b0 * a1);
    }
    VectorNormalize(normal);
    D3DDevice_SetVertexShaderConstant4(0x60, g_worldToClip);
    D3DDevice_SetVertexShaderConstant1(0x64, normal);
    eye[0] = r_refdef_vieworg[0];
    eye[1] = r_refdef_vieworg[1];
    eye[2] = r_refdef_vieworg[2];
    D3DDevice_SetVertexShaderConstant1(0x65, eye);
    D3DDevice_SetVertexShaderConstant1(0x66, water_const102);
    c[0] = c[1] = (float)(1.0f / (xreal)water_texScale);
    c[2] = 0;
    c[3] = 1.0f;
    D3DDevice_SetVertexShaderConstant1(0x67, c);
    c[0] = W_InvSize(water_size1[0]);
    c[1] = W_InvSize(water_size1[1]);
    D3DDevice_SetVertexShaderConstant1(0x68, c);
    c[0] = W_InvSize(water_size2[0]);
    c[1] = W_InvSize(water_size2[1]);
    D3DDevice_SetVertexShaderConstant1(0x69, c);
    D3DDevice_SetVertexShaderConstant1(0x69, water_const105);
    D3DDevice_SetVertexShaderConstant1(0x6A, water_const106);
    D3DDevice_SetPixelShaderConstant(0, water_psConst0, 1);
    D3DDevice_SetPixelShaderConstant(1, water_psConst1, 1);
    for (p = fa->polys; p; p = p->next) {
        v = direction ? p->verts[p->numverts - 1] : p->verts[0];
        for (i = 0; i < p->numverts; i++) {
            ((DWORD *)water_verts[i])[0] = ((DWORD *)v)[0];
            ((DWORD *)water_verts[i])[1] = ((DWORD *)v)[1];
            ((DWORD *)water_verts[i])[2] = ((DWORD *)v)[2];
            ((DWORD *)water_verts[i])[3] = ((DWORD *)v)[3];
            ((DWORD *)water_verts[i])[4] = ((DWORD *)v)[4];
            v += direction ? -VERTEXSIZE : VERTEXSIZE;
        }
        D3DDevice_DrawVerticesUP(D3DPT_TRIANGLEFAN, p->numverts, water_verts, sizeof(water_verts[0]));
    }
    Water_RestoreState();
}

/* 015290: XPR_GetTexture (ecx = bundle, eax = name) - a texture of a packed resource, registered on first use (its
 * data offset made a GPU address) */
DWORD *XPR_GetTexture(w50_xprbundle *bundle, const char *name)
{
    DWORD *r = CXBPackedResource_GetData(bundle, name), common, data;
    if (r && ((common = r[0]) & 0xFFFF) == 1) {
        data = bundle->baseAddress + r[1];
        if ((common & 0x70000) != 0x20000) data &= 0x0FFFFFFF;
        r[1] = data;
        r[0] = common + 1;
    }
    return r;
}

/* 0152D0: Water_Init - once: the water clock and cvars, the normalization cube map, waterplain.xpr's two textures
 * and the bump map */
void Water_Init(void)
{
    long long now;
    w50_xprbundle *bundle;
    if (water_initialized) return;
    water_time[0] = 0;
    water_time[1] = 0;
    water_initialized = 1;
    QueryPerformanceCounter(&now);
    water_startTime = now;
    water_timeValid = 1;
    Cvar_RegisterVariable(&r_watertime);
    Cvar_RegisterVariable(&r_waterscale);
    XBUtil_CreateNormalizationCubeMap(&water_baseTexture, 32);
    bundle = ExportPrecacheList_Load(g_ExportPrecacheList, "d:\\media\\textures\\waterplain.xpr", 0, 0);
    if (!bundle) {
        Sys_Error("Water XPR load failed");
        return;
    }
    water_envTexture = XPR_GetTexture(bundle, water_envTextureName);
    if (!water_envTexture) {
        Sys_Error("Water diffuse texture load failed");
        return;
    }
    D3DTexture_GetLevelDesc(water_envTexture, 0, (void *)&water_envDesc);
    water_bumpTexture = XPR_GetTexture(bundle, water_bumpTextureName);
    if (!water_bumpTexture) {
        Sys_Error("Water environment texture load failed");
        return;
    }
    D3DTexture_GetLevelDesc(water_bumpTexture, 0, (void *)&water_bumpDesc);
    if (Water_LoadBumpMap() < 0) Sys_Error("Bump map texture load failed");
}
