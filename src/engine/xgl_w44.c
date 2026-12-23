/* xgl_w44.c - the Xbox GL layer (agent w44), part 1: the render / texture stage state cache over D3D, and the no-op
 * entry points of the GL functions the Xbox build does not support */
#include "xgl_w44.h"

/* 06EBC0: glAreTexturesResident (no-op: returns GL_FALSE) */
unsigned char XGLAPI glAreTexturesResident(int n, const unsigned int *textures, unsigned char *residences)
{
    return 0;
}

/* 06EBE0: XGL_Unsupported4 (shared no-op of 4-argument GL calls: glClearAccum, glColor4b/i/s/ui/us, glColorMask,
 * glDrawElements, glRasterPos*, glRect*, glScissor, glTexCoord4*, glVertex4* ...) */
void XGLAPI XGL_Unsupported4(int a, int b, int c, int d)
{
}

/* 06EBF0: XGL_Unsupported8 (shared no-op of 8-dword GL calls: glColor4d, glCopyTexImage2D, glCopyTexSubImage2D,
 * glMap1d, glRasterPos4d, glRectd, glRotated, glTexCoord4d, glTexImage1D, glVertex4d) */
void XGLAPI XGL_Unsupported8(int a, int b, int c, int d, int e, int f, int g, int h)
{
}

/* 06EC00: XGL_Unsupported5 (shared no-op of 5-dword GL calls: glCopyPixels, glDrawPixels, glEvalMesh2, glGetTexImage,
 * glMapGrid1d) */
void XGLAPI XGL_Unsupported5(int a, int b, int c, int d, int e)
{
}

/* 06EC40: XGL_Unsupported1 (shared no-op returning 0: glGenLists, glRenderMode) */
int XGLAPI XGL_Unsupported1(int a)
{
    return 0;
}

/* 06EC50: XGL_InvalidateState - forgets every cached render state, texture stage state and stage texture, so the next
 * XGL_SetRenderState / SetTextureStageState / SetTexture reaches D3D (after code that set D3D state directly) */
void XGL_InvalidateState(void)
{
    int i;
    for (i = 0; i < 8; i++)
        xgl_renderStateValid[i] = 0;
    for (i = 0; i < 4; i++)
        xgl_textureStateValid[i] = 0;
    xgl_textureValid = 0;
}

/* 06ECA0: XGL_SetRenderState (esi = state, edi = value) - D3DDevice_SetRenderState behind a cache: the XDK's inline
 * version (simple states go straight to the push buffer through D3DDevice_SetRenderState_Simple with their method from
 * D3D__RenderStateEncodings; deferred states only mark D3D__DirtyFlags; the others have their own setter) */
void XGL_SetRenderState(int state, DWORD value)
{
    if (xgl_renderStateCache[state] == value && (xgl_renderStateValid[state >> 5] & (1u << (state & 31))))
        return;
    xgl_renderStateCache[state] = value;
    if (state < D3DRS_SIMPLE_MAX) {
        D3DDevice_SetRenderState_Simple(D3D__RenderStateEncodings[state], value);
        D3D__RenderState[state] = value;
    } else if (state < D3DRS_DEFERRED_MAX) {
        D3D__DirtyFlags |= D3D__DirtyFlagsRenderState[state - D3DRS_SIMPLE_MAX];
        D3D__RenderState[state] = value;
    } else if (state == D3DRS_PSTEXTUREMODES) {
        D3DDEVICE_PSTEXTUREMODES(D3D__pDevice) = value;
        D3D__DirtyFlags |= D3DDIRTYFLAG_COMBINERS;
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
    xgl_renderStateValid[state >> 5] |= 1u << (state & 31);
}

/* 06EF60: XGL_SetTextureStageState (ecx = stage, edi = type, eax = value) - D3DDevice_SetTextureStageState behind a
 * cache (XDK inline: deferred states mark the stage / D3D__DirtyFlagsTextureState dirty) */
void XGL_SetTextureStageState(int stage, int type, DWORD value)
{
    if (xgl_textureStateCache[stage][type] == value && (xgl_textureStateValid[stage] & (1u << (type & 31))))
        return;
    xgl_textureStateCache[stage][type] = value;
    if (type < D3DTSS_DEFERRED_TEXTURE_STATE_MAX) {
        D3D__DirtyFlags |= 1u << stage;
        D3D__TextureState[stage][type] = value;
    } else if (type < D3DTSS_DEFERRED_MAX) {
        D3D__DirtyFlags |= D3D__DirtyFlagsTextureState[type - D3DTSS_DEFERRED_TEXTURE_STATE_MAX];
        D3D__TextureState[stage][type] = value;
    } else if (type == D3DTSS_TEXCOORDINDEX) {
        D3DDevice_SetTextureState_TexCoordIndex(stage, value);
    } else if (type == D3DTSS_BORDERCOLOR) {
        D3DDevice_SetTextureState_BorderColor(stage, value);
    } else if (type == D3DTSS_COLORKEYCOLOR) {
        D3DDevice_SetTextureState_ColorKeyColor(stage, value);
    } else if (type <= 0x1B) {   /* the bump environment states */
        D3DDevice_SetTextureState_BumpEnv(stage, type, value);
    }
    xgl_textureStateValid[stage] |= 1u << (type & 31);
}

/* 06F040: XGL_SetTexture (esi = stage, eax = texture) - D3DDevice_SetTexture behind a cache */
void XGL_SetTexture(int stage, void *texture)
{
    if (xgl_textureCache[stage] == texture && (xgl_textureValid & (1u << (stage & 31))))
        return;
    xgl_textureCache[stage] = texture;
    D3DDevice_SetTexture(stage, texture);
    xgl_textureValid |= 1u << (stage & 31);
}

/* 0701D0: glClearColor - only stored (as a D3DCOLOR, components rounded and clamped above at 255) for glClear */
void XGLAPI glClearColor(float red, float green, float blue, float alpha)
{
    int a = XGL_Rint(alpha * 255.0f), b = XGL_Rint(blue * 255.0f), g = XGL_Rint(green * 255.0f), r = XGL_Rint(red * 255.0f);
    if (a > 255) a = 255;
    if (b > 255) b = 255;
    if (g > 255) g = 255;
    if (r > 255) r = 255;
    xgl_clearColor = b | (g << 8) | ((r << 16) | (a << 24));
}

/* 070260: glColor3f - D3D: the diffuse vertex colour straight into the push buffer (NV097 SET_VERTEX_DATA4F diffuse,
 * alpha 1); remembered in xgl_color */
void XGLAPI glColor3f(float red, float green, float blue)
{
    DWORD *put = XGL_PushReserve();
    put[0] = NV097_SET_DIFFUSE_COLOR4F;
    ((float *)put)[1] = red;
    ((float *)put)[2] = green;
    ((float *)put)[3] = blue;
    ((float *)put)[4] = 1.0f;
    XGL_PushDone(put + 5);
    xgl_color[0] = red;
    xgl_color[1] = green;
    xgl_color[2] = blue;
    xgl_color[3] = 1.0f;
}

/* 0702D0: glColor3ub - D3D: NV097 SET_VERTEX_DATA4UB diffuse (alpha 255) in the push buffer */
void XGLAPI glColor3ub(unsigned char red, unsigned char green, unsigned char blue)
{
    DWORD *put = XGL_PushReserve();
    put[0] = NV097_SET_DIFFUSE_COLOR4UB;
    put[1] = 0xFF000000u | ((DWORD)blue << 16) | ((DWORD)green << 8) | red;
    XGL_PushDone(put + 2);
    xgl_color[3] = 1.0f;
    xgl_color[0] = red * XGL_INV255;
    xgl_color[1] = green * XGL_INV255;
    xgl_color[2] = blue * XGL_INV255;
}

/* 070370: glColor3ubv - as glColor3ub */
void XGLAPI glColor3ubv(const unsigned char *v)
{
    unsigned char r = v[0], g = v[1], b = v[2];
    DWORD *put = XGL_PushReserve();
    put[0] = NV097_SET_DIFFUSE_COLOR4UB;
    put[1] = 0xFF000000u | ((DWORD)b << 16) | ((DWORD)g << 8) | r;
    XGL_PushDone(put + 2);
    xgl_color[0] = v[0] * XGL_INV255;
    xgl_color[1] = v[1] * XGL_INV255;
    xgl_color[3] = 1.0f;
    xgl_color[2] = v[2] * XGL_INV255;
}

/* 070430: glColor4ub - D3D: D3DDevice_SetVertexData4ub(D3DVSDE_DIFFUSE, r, g, b, a) */
void XGLAPI glColor4ub(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
    D3DDevice_SetVertexData4ub(D3DVSDE_DIFFUSE, red, green, blue, alpha);
    xgl_color[0] = red * XGL_INV255;
    xgl_color[1] = green * XGL_INV255;
    xgl_color[2] = blue * XGL_INV255;
    xgl_color[3] = alpha * XGL_INV255;
}

/* 0704C0: glColor4ubv - D3D: D3DDevice_SetVertexData4ub(D3DVSDE_DIFFUSE, v[0..3]) */
void XGLAPI glColor4ubv(const unsigned char *v)
{
    D3DDevice_SetVertexData4ub(D3DVSDE_DIFFUSE, v[0], v[1], v[2], v[3]);
    xgl_color[0] = v[0] * XGL_INV255;
    xgl_color[1] = v[1] * XGL_INV255;
    xgl_color[2] = v[2] * XGL_INV255;
    xgl_color[3] = v[3] * XGL_INV255;
}

/* 070550: glColor4f - D3D: NV097 SET_VERTEX_DATA4F diffuse in the push buffer */
void XGLAPI glColor4f(float red, float green, float blue, float alpha)
{
    DWORD *put = XGL_PushReserve();
    put[0] = NV097_SET_DIFFUSE_COLOR4F;
    ((float *)put)[1] = red;
    ((float *)put)[2] = green;
    ((float *)put)[3] = blue;
    ((float *)put)[4] = alpha;
    XGL_PushDone(put + 5);
    xgl_color[0] = red;
    xgl_color[1] = green;
    xgl_color[2] = blue;
    xgl_color[3] = alpha;
}

/* 0705C0: glColor4fv - as glColor4f */
void XGLAPI glColor4fv(const float *v)
{
    float r = v[0], g = v[1], b = v[2], a = v[3];
    DWORD *put = XGL_PushReserve();
    put[0] = NV097_SET_DIFFUSE_COLOR4F;
    ((float *)put)[1] = r;
    ((float *)put)[2] = g;
    ((float *)put)[3] = b;
    ((float *)put)[4] = a;
    XGL_PushDone(put + 5);
    xgl_color[0] = v[0];
    xgl_color[1] = v[1];
    xgl_color[2] = v[2];
    xgl_color[3] = v[3];
}
