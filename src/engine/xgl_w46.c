/* xgl_w46.c - the Xbox GL layer, part 2 (agent w46): the 2D quad helpers, the emulated texture environment
 * (XGL_ApplyTextureStages), glBegin / glEnd, glEnable / glDisable and the other state entry points, texture
 * parameters and uploads, and the qgl setup.  Every header names the GL call and the D3D calls / NV2A methods. */
#include "xgl_w46.h"

/* 06F080: Draw_TexturedQuad - a 2D quad (x0, y0) - (x1, y1) with texture coordinates (s0, t0) - (s1, t1), textured
 * with stage 0's bound texture and tinted with the current colour (xgl_color), alpha blended and alpha tested
 * (ALPHAREF 8, GREATEREQUAL).  D3D: SetPixelShader(xgl_pixelShader) (or DynamicGamma_BeginFrame's shader again when
 * cl_dynamicgamma's target is bound), SetTexture(0), stage 0 = texture MODULATE current / alpha = texture,
 * SetVertexShader(XYZRHW | DIFFUSE | TEX1), DrawVerticesUP(QUADLIST, 4 vertices of 28 bytes), SetStreamSource(0, NULL, 0).
 * The texture stage cache is not told about the SetTexture (xgl_textureStagesValid = 0 instead). */
void Draw_TexturedQuad(float x0, float y0, float x1, float y1, float s0, float t0, float s1, float t1)
{
    struct { float x, y, z, rhw; DWORD color; float s, t; } v[4];
    DWORD color;
    void *texture = xgl_textures[xgl_boundTexture[0]].d3dTexture;
    int r, a, g, b;

    if (!texture)
        return;
    xgl_textureStagesValid = 0;
    r = Q_ftol(xgl_color[0] * 255.0f);
    a = Q_ftol(xgl_color[3] * 255.0f);
    g = Q_ftol(xgl_color[1] * 255.0f);
    b = Q_ftol(xgl_color[2] * 255.0f);
    color = (DWORD)a << 24 | (DWORD)(r & 0xFF) << 16 | (DWORD)(g & 0xFF) << 8 | (DWORD)(b & 0xFF);
    memset(v, 0, sizeof(v));
    v[0].x = x0; v[0].y = y0; v[0].s = s0; v[0].t = t0;
    v[1].x = x1; v[1].y = y0; v[1].s = s1; v[1].t = t0;
    v[2].x = x1; v[2].y = y1; v[2].s = s1; v[2].t = t1;
    v[3].x = x0; v[3].y = y1; v[3].s = s0; v[3].t = t1;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].color = v[1].color = v[2].color = v[3].color = color;
    if (!DynamicGamma_active)
        D3DDevice_SetPixelShader(xgl_pixelShader);
    else
        DynamicGamma_BeginFrame();
    D3DDevice_SetTexture(0, texture);
    XGL_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    XGL_SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_CURRENT);
    XGL_SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    XGL_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    XGL_SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
    XGL_SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    XGL_SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    XGL_SetRenderState(D3DRS_ALPHATESTENABLE, 1);
    XGL_SetRenderState(D3DRS_ALPHAREF, 8);
    XGL_SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    D3DDevice_SetVertexShader(XGL_FVF_2D);
    D3DDevice_DrawVerticesUP(D3DPT_QUADLIST, 4, v, sizeof(v[0]));
    D3DDevice_SetStreamSource(0, NULL, 0);
}

/* 06F550: Draw_FilledQuad (edx = color) - an untextured 2D quad (x0, y0) - (x1, y1) in a D3DCOLOR, alpha blended and
 * tested as Draw_TexturedQuad.  D3D: SetPixelShader(NULL), SetTexture(0, NULL) (the cache not told:
 * xgl_textureStagesValid = 0), stage 0 COLOROP / ALPHAOP DISABLE, SetVertexShader(XYZRHW | DIFFUSE),
 * DrawVerticesUP(QUADLIST, 4 vertices of 20 bytes) */
void Draw_FilledQuad(DWORD color, float x0, float y0, float x1, float y1)
{
    struct { float x, y, z, rhw; DWORD color; } v[4];

    memset(v, 0, sizeof(v));
    v[0].x = x0; v[0].y = y0;
    v[0].color = v[1].color = v[2].color = v[3].color = color;
    v[1].y = y0;
    v[1].x = x1;
    v[2].y = y1;
    v[2].x = x1;
    v[3].x = x0;
    v[3].y = y1;
    xgl_textureStagesValid = 0;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    D3DDevice_SetPixelShader(0);
    D3DDevice_SetTexture(0, NULL);
    XGL_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    XGL_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
    XGL_SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    XGL_SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    XGL_SetRenderState(D3DRS_ALPHATESTENABLE, 1);
    XGL_SetRenderState(D3DRS_ALPHAREF, 8);
    XGL_SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    D3DDevice_SetVertexShader(XGL_FVF_2D_COLOR);
    D3DDevice_DrawVerticesUP(D3DPT_QUADLIST, 4, v, sizeof(v[0]));
}

/* the texture environment of one stage as texture stage states: GL_REPLACE / GL_MODULATE / GL_DECAL / GL_BLEND with
 * the texture's components (1, 3 or 4); arg2 is the previous stage (D3DTA_DIFFUSE on stage 0, D3DTA_CURRENT after) */
static void XGL_ApplyTexEnv(int stage, int mode, int components)
{
    int arg1 = D3DTA_TEXTURE, colorOp, alphaOp, arg2 = stage ? D3DTA_CURRENT : D3DTA_DIFFUSE;
    switch (mode) {
    case GL_REPLACE:
        if (components == 1 || components == 3) { colorOp = D3DTOP_SELECTARG1; alphaOp = D3DTOP_SELECTARG2; }
        else if (components == 4) { colorOp = D3DTOP_SELECTARG1; alphaOp = D3DTOP_SELECTARG1; }
        else return;
        break;
    case GL_BLEND:
        arg1 = D3DTA_TEXTURE | D3DTA_COMPLEMENT;
        /* fall through */
    case GL_MODULATE:
        if (components == 1 || components == 3) { colorOp = D3DTOP_MODULATE; alphaOp = D3DTOP_SELECTARG2; }
        else if (components == 4) { colorOp = D3DTOP_MODULATE; alphaOp = D3DTOP_MODULATE; }
        else return;
        break;
    case GL_DECAL:
        if (components == 3) { colorOp = D3DTOP_SELECTARG1; alphaOp = D3DTOP_SELECTARG2; }
        else if (components == 4) { colorOp = D3DTOP_BLENDTEXTUREALPHA; alphaOp = D3DTOP_SELECTARG2; }
        else return;
        break;
    default:
        return;
    }
    XGL_SetTextureStageState(stage, D3DTSS_COLORARG1, arg1);
    XGL_SetTextureStageState(stage, D3DTSS_COLORARG2, arg2);
    XGL_SetTextureStageState(stage, D3DTSS_COLOROP, colorOp);
    XGL_SetTextureStageState(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    XGL_SetTextureStageState(stage, D3DTSS_ALPHAARG2, arg2);
    XGL_SetTextureStageState(stage, D3DTSS_ALPHAOP, alphaOp);
}

/* 06F910: XGL_ApplyTextureStages - the emulated texture state into D3D texture stages (before a glBegin; only when
 * GL_TEXTURE_2D is on for stage 0 and something changed): stage 0 = the bound texture object's wrap modes (missing /
 * invalid ones become WRAP), anisotropic filtering (max 4) with linear mip filtering whatever its GL filters, its D3D
 * texture; stage 1 (when enabled) = its object's wrap modes and filters as set; then, with xgl_useTextureStages,
 * each stage's texture environment (XGL_ApplyTexEnv).  D3D: SetTextureStageState / SetTexture through the cache. */
void XGL_ApplyTextureStages(void)
{
    xgl_texture_t *t;
    void *texture;

    if (xgl_texture2DEnabled != 1 || xgl_textureStagesValid)
        return;
    t = &xgl_textures[xgl_boundTexture[0]];
    if (t->components == 0)
        t->components = 3;
    texture = t->d3dTexture;
    if (t->addressU == 0)
        t->addressU = D3DTADDRESS_WRAP;
    if (t->addressV == 0)
        t->addressV = D3DTADDRESS_WRAP;
    if (t->addressU > 5)
        t->addressU = D3DTADDRESS_WRAP;
    if (t->addressV > 5)
        t->addressV = D3DTADDRESS_WRAP;
    XGL_SetTextureStageState(0, D3DTSS_ADDRESSU, t->addressU);
    XGL_SetTextureStageState(0, D3DTSS_ADDRESSV, t->addressV);
    if (t->magFilter == 0)
        t->magFilter = D3DTEXF_POINT;
    XGL_SetTextureStageState(0, D3DTSS_MAXANISOTROPY, 4);
    XGL_SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_ANISOTROPIC);
    XGL_SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_ANISOTROPIC);
    XGL_SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
    XGL_SetTexture(0, texture);
    if (xgl_useTextureStages)
        XGL_ApplyTexEnv(0, xgl_texEnvMode[0], t->components);
    if (xgl_texture2DEnabled1) {
        t = &xgl_textures[xgl_boundTexture[1]];
        texture = t->d3dTexture;
        XGL_SetTextureStageState(1, D3DTSS_ADDRESSU, t->addressU);
        XGL_SetTextureStageState(1, D3DTSS_ADDRESSV, t->addressV);
        XGL_SetTextureStageState(1, D3DTSS_MAGFILTER, t->magFilter);
        XGL_SetTextureStageState(1, D3DTSS_MINFILTER, t->minFilter);
        XGL_SetTextureStageState(1, D3DTSS_MIPFILTER, t->mipFilter);
        XGL_SetTexture(1, texture);
        if (xgl_useTextureStages)
            XGL_ApplyTexEnv(1, xgl_texEnvMode[1], t->components);
    }
    xgl_textureStagesValid = 1;
}

/* 06FF60: glBegin - the texture stages (XGL_ApplyTextureStages), then D3DDevice_Begin inline: D3D_LazySetState,
 * NV097 SET_BEGIN_END = mode + 1 (GL_POINTS .. GL_POLYGON are D3DPT_POINTLIST .. D3DPT_POLYGON), the device's
 * in-Begin flag.  With xgl_setFVFOnBegin, SetVertexShader(XYZ | DIFFUSE | TEX2) first.  The vertices follow as
 * push-buffer writes (glColor*, glTexCoord2f, glVertex*) */
void XGLAPI glBegin(int mode)
{
    DWORD *put;
    int prim;

    xgl_beginMode = mode;
    xgl_beginCount = 0;
    if (xgl_setFVFOnBegin)
        D3DDevice_SetVertexShader(XGL_FVF_3D_TEX);
    XGL_ApplyTextureStages();
    prim = (unsigned)mode <= 9 ? mode + 1 : mode;
    D3D_LazySetState();
    put = XGL_PushReserve();
    put[0] = NV097_SET_BEGIN_END;
    put[1] = prim;
    XGL_PushDone(put + 2);
    D3DDEVICE_STATEFLAGS(D3D__pDevice) |= D3DSTATE_BEGIN;
}

/* 070ED0: glEnd - D3DDevice_End (NV097 SET_BEGIN_END 0) */
void XGLAPI glEnd(void)
{
    D3DDevice_End();
}

/* 070870: glDisable - GL_CULL_FACE: CULLMODE NONE; GL_FOG: FOGENABLE / RANGEFOGENABLE 0; GL_DEPTH_TEST: ZENABLE 0;
 * GL_STENCIL_TEST: STENCILENABLE 0; GL_ALPHA_TEST / GL_BLEND: ALPHATESTENABLE / ALPHABLENDENABLE 0 (not while
 * r_onlyClientDraws); GL_TEXTURE_2D: the active stage's COLOROP / ALPHAOP DISABLE (stage 1 for any active stage but 0);
 * GL_POLYGON_OFFSET_FILL: the viewport's MaxZ back to the one saved by glEnable.  Render states through the cache. */
void XGLAPI glDisable(int cap)
{
    w44_D3DVIEWPORT8 vp;

    switch (cap) {
    case GL_CULL_FACE:
        xgl_cullEnabled = 0;
        XGL_SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        break;
    case GL_FOG:
        XGL_SetRenderState(D3DRS_FOGENABLE, 0);
        XGL_SetRenderState(D3DRS_RANGEFOGENABLE, 0);
        break;
    case GL_DEPTH_TEST:
        XGL_SetRenderState(D3DRS_ZENABLE, 0);
        break;
    case GL_STENCIL_TEST:
        XGL_SetRenderState(D3DRS_STENCILENABLE, 0);
        break;
    case GL_ALPHA_TEST:
        if (!r_onlyClientDraws)
            XGL_SetRenderState(D3DRS_ALPHATESTENABLE, 0);
        break;
    case GL_BLEND:
        if (!r_onlyClientDraws)
            XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
        break;
    case GL_TEXTURE_2D:
        if (xgl_activeTexture == 0) {
            XGL_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
            XGL_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            xgl_texture2DEnabled = 0;
        } else {
            XGL_SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
            XGL_SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            xgl_texture2DEnabled1 = 0;
        }
        xgl_textureStagesValid = 0;
        break;
    case GL_POLYGON_OFFSET_FILL:
        vp = *D3DDEVICE_VIEWPORT(D3D__pDevice);
        vp.MaxZ = xgl_savedMaxZ;
        D3DDevice_SetViewport(&vp);
        break;
    }
}

/* 070C20: glEnable - GL_CULL_FACE: CULLMODE CW for glCullFace(GL_BACK), else CCW; GL_FOG: FOGENABLE /
 * RANGEFOGENABLE 1; GL_DEPTH_TEST / GL_STENCIL_TEST: ZENABLE / STENCILENABLE 1; GL_ALPHA_TEST / GL_BLEND (not while
 * r_onlyClientDraws): ALPHATESTENABLE / ALPHABLENDENABLE 1; GL_TEXTURE_2D: only the layer's flag (the stage ops come
 * from XGL_ApplyTextureStages at the next glBegin); GL_POLYGON_OFFSET_FILL: saves the viewport's MaxZ */
void XGLAPI glEnable(int cap)
{
    switch (cap) {
    case GL_CULL_FACE:
        xgl_cullEnabled = 1;
        if (xgl_cullFace == GL_BACK)
            XGL_SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
        else
            XGL_SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
        break;
    case GL_FOG:
        XGL_SetRenderState(D3DRS_FOGENABLE, 1);
        XGL_SetRenderState(D3DRS_RANGEFOGENABLE, 1);
        break;
    case GL_DEPTH_TEST:
        XGL_SetRenderState(D3DRS_ZENABLE, 1);
        break;
    case GL_STENCIL_TEST:
        XGL_SetRenderState(D3DRS_STENCILENABLE, 1);
        break;
    case GL_ALPHA_TEST:
        if (!r_onlyClientDraws)
            XGL_SetRenderState(D3DRS_ALPHATESTENABLE, 1);
        break;
    case GL_BLEND:
        if (!r_onlyClientDraws)
            XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
        break;
    case GL_TEXTURE_2D:
        if (xgl_activeTexture == 0)
            xgl_texture2DEnabled = 1;
        else
            xgl_texture2DEnabled1 = 1;
        xgl_textureStagesValid = 0;
        break;
    case GL_POLYGON_OFFSET_FILL:
        xgl_savedMaxZ = D3DDEVICE_VIEWPORT(D3D__pDevice)->MaxZ;
        break;
    }
}

/* 0713B0: glPolygonMode - FILLMODE = GL_POINT / GL_LINE / GL_FILL (the Xbox D3DFILL_ values are GL's); the face ignored */
void XGLAPI glPolygonMode(int face, int mode)
{
    int fill;
    switch (mode) {
    case GL_POINT: fill = GL_POINT; break;
    case GL_LINE: fill = GL_LINE; break;
    case GL_FILL: fill = GL_FILL; break;
    default: return;
    }
    XGL_SetRenderState(D3DRS_FILLMODE, fill);
}

/* 071840: glShadeModel - SHADEMODE = GL_SMOOTH or GL_FLAT (D3DSHADE_ values are GL's) */
void XGLAPI glShadeModel(int mode)
{
    XGL_SetRenderState(D3DRS_SHADEMODE, mode == GL_SMOOTH ? GL_SMOOTH : GL_FLAT);
}

/* 071950: glTexParameterf - into the bound texture object of the active stage (XGL_ApplyTextureStages passes them on):
 * GL_TEXTURE_MAG_FILTER: POINT for GL_NEAREST, else LINEAR; GL_TEXTURE_MIN_FILTER: min and mip filter (NONE without
 * mipmaps); GL_TEXTURE_WRAP_S / _T: CLAMP for GL_CLAMP, else WRAP.  The stages are marked stale in any case. */
void XGLAPI glTexParameterf(int target, int pname, float param)
{
    xgl_texture_t *t;
    switch (pname) {
    case GL_TEXTURE_MAG_FILTER:
        xgl_textures[xgl_boundTexture[xgl_activeTexture]].magFilter = param == (float)GL_NEAREST ? D3DTEXF_POINT : D3DTEXF_LINEAR;
        break;
    case GL_TEXTURE_MIN_FILTER:
        switch (Q_ftol(param)) {
        case GL_NEAREST:
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].minFilter = D3DTEXF_POINT;
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].mipFilter = D3DTEXF_NONE;
            break;
        case GL_LINEAR:
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].minFilter = D3DTEXF_LINEAR;
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].mipFilter = D3DTEXF_NONE;
            break;
        case GL_NEAREST_MIPMAP_NEAREST:
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].minFilter = D3DTEXF_POINT;
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].mipFilter = D3DTEXF_POINT;
            break;
        case GL_LINEAR_MIPMAP_NEAREST:
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].minFilter = D3DTEXF_LINEAR;
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].mipFilter = D3DTEXF_POINT;
            break;
        case GL_NEAREST_MIPMAP_LINEAR:
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].minFilter = D3DTEXF_POINT;
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].mipFilter = D3DTEXF_LINEAR;
            break;
        case GL_LINEAR_MIPMAP_LINEAR:
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].minFilter = D3DTEXF_LINEAR;
            xgl_textures[xgl_boundTexture[xgl_activeTexture]].mipFilter = D3DTEXF_LINEAR;
            break;
        }
        break;
    case GL_TEXTURE_WRAP_S:
        t = &xgl_textures[xgl_boundTexture[xgl_activeTexture]];
        t->addressU = param == (float)GL_CLAMP ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
        break;
    case GL_TEXTURE_WRAP_T:
        t = &xgl_textures[xgl_boundTexture[xgl_activeTexture]];
        t->addressV = param == (float)GL_CLAMP ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
        break;
    }
    xgl_textureStagesValid = 0;
}

/* 06F870: glAlphaFunc - ALPHAFUNC = func (GL_NEVER .. GL_ALWAYS are the Xbox D3DCMP_ values) and ALPHAREF = ref * 255
 * (truncated); nothing for another func */
void XGLAPI glAlphaFunc(int func, float ref)
{
    if ((unsigned)(func - 0x200) > 7)
        return;
    XGL_SetRenderState(D3DRS_ALPHAFUNC, func);
    XGL_SetRenderState(D3DRS_ALPHAREF, Q_ftol(ref * 255.0f));
}

/* 070050: glBindTexture - only the active stage's texture name (XGL_ApplyTextureStages binds it at the next glBegin) */
void XGLAPI glBindTexture(int target, int texture)
{
    xgl_boundTexture[xgl_activeTexture] = texture;
    xgl_textureStagesValid = 0;
}

/* 070070: glBlendFunc - SRCBLEND / DESTBLEND (the Xbox D3DBLEND_ values are GL's); a factor GL does not allow on that
 * side is left unset; nothing at all while r_onlyClientDraws */
void XGLAPI glBlendFunc(int sfactor, int dfactor)
{
    int src = -1, dst = -1;
    if (r_onlyClientDraws)
        return;
    if (sfactor == 0 || sfactor == 1 || (sfactor >= 0x302 && sfactor <= 0x308))
        src = sfactor;
    if (dfactor == 0 || dfactor == 1 || (dfactor >= 0x300 && dfactor <= 0x305))
        dst = dfactor;
    if (src >= 0)
        XGL_SetRenderState(D3DRS_SRCBLEND, src);
    if (dst >= 0)
        XGL_SetRenderState(D3DRS_DESTBLEND, dst);
}

/* 070190: glClear - D3DDevice_Clear(0, NULL, TARGET / ZBUFFER / STENCIL, xgl_clearColor, 1.0, 0) */
void XGLAPI glClear(unsigned mask)
{
    DWORD flags = 0;
    if (mask & GL_COLOR_BUFFER_BIT)
        flags = D3DCLEAR_TARGET;
    if (mask & GL_DEPTH_BUFFER_BIT)
        flags |= D3DCLEAR_ZBUFFER;
    if (mask & GL_STENCIL_BUFFER_BIT)
        flags |= D3DCLEAR_STENCIL;
    D3DDevice_Clear(0, NULL, flags, xgl_clearColor, 1.0f, 0);
}

/* 070660: glColorPointer - only the pointer is kept (glDrawArrays does not use colours) */
void XGLAPI glColorPointer(int size, int type, int stride, const void *pointer)
{
    xgl_colorPointer = pointer;
}

/* 070670: glCullFace - kept; with GL_CULL_FACE on, CULLMODE = CW for GL_BACK, else CCW */
void XGLAPI glCullFace(int mode)
{
    xgl_cullFace = mode;
    if (xgl_cullEnabled == 1)
        XGL_SetRenderState(D3DRS_CULLMODE, D3DCULL_CW + (mode != GL_BACK));
}

/* 0706C0: glDepthFunc - ZFUNC = func (GL_NEVER .. GL_ALWAYS) */
void XGLAPI glDepthFunc(int func)
{
    if ((unsigned)(func - 0x200) <= 7)
        XGL_SetRenderState(D3DRS_ZFUNC, func);
}

/* 0707B0: glDepthMask - ZWRITEENABLE (not while r_onlyClientDraws) */
void XGLAPI glDepthMask(unsigned char flag)
{
    if (r_onlyClientDraws)
        return;
    XGL_SetRenderState(D3DRS_ZWRITEENABLE, flag ? 1 : 0);
}

/* 070EE0: glFogf - GL_FOG_DENSITY / GL_FOG_START / GL_FOG_END: FOGDENSITY / FOGSTART / FOGEND (the float's bits) */
void XGLAPI glFogf(int pname, float param)
{
    union { float f; DWORD d; } u;
    u.f = param;
    switch (pname) {
    case GL_FOG_DENSITY: XGL_SetRenderState(D3DRS_FOGDENSITY, u.d); break;
    case GL_FOG_START: XGL_SetRenderState(D3DRS_FOGSTART, u.d); break;
    case GL_FOG_END: XGL_SetRenderState(D3DRS_FOGEND, u.d); break;
    }
}

/* 070FD0: glFogfv - whatever pname: the colour (r g b a, 0..1, truncated to bytes, not clamped) as FOGCOLOR; kept in
 * xgl_fogColor */
void XGLAPI glFogfv(int pname, const float *params)
{
    DWORD c = Q_ftol(params[3] * 255.0f);
    c = c << 8 | Q_ftol(params[0] * 255.0f);
    c = c << 8 | Q_ftol(params[1] * 255.0f);
    c = c << 8 | Q_ftol(params[2] * 255.0f);
    xgl_fogColor = c;
    XGL_SetRenderState(D3DRS_FOGCOLOR, c);
}

/* 071050: glFogi - GL_FOG_MODE: FOGTABLEMODE = EXP 1 / EXP2 2 / LINEAR 3 (NONE for others) */
void XGLAPI glFogi(int pname, int param)
{
    int mode;
    if (pname != GL_FOG_MODE)
        return;
    if (param == GL_EXP)
        mode = 1;
    else if (param == GL_EXP2)
        mode = 2;
    else if (param == GL_LINEAR)
        mode = 3;
    else
        mode = 0;
    XGL_SetRenderState(D3DRS_FOGTABLEMODE, mode);
}

/* 071230: glGetString - "GeForce", "6.0", "GL_SGIS_multitexture"; the vendor from xgl_vendorString; "" otherwise */
const char *XGLAPI glGetString(int name)
{
    switch (name) {
    case GL_VENDOR: return xgl_vendorString;
    case GL_RENDERER: return "GeForce";
    case GL_VERSION: return "6.0";
    case GL_EXTENSIONS: return "GL_SGIS_multitexture";
    }
    return "";
}

/* 071280: glLoadIdentity - D3DDevice_SetTransform(current matrix, identity) */
void XGLAPI glLoadIdentity(void)
{
    D3DDevice_SetTransform(xgl_matrixMode, xgl_identityMatrix);
}

/* 071290: glLoadMatrixf - D3DDevice_SetTransform(current matrix, m) (GL's column-major array is D3D's row-vector matrix) */
void XGLAPI glLoadMatrixf(const float *m)
{
    D3DDevice_SetTransform(xgl_matrixMode, m);
}

/* 0712B0: glMatrixMode - GL_MODELVIEW selects D3DTS_WORLD, anything else D3DTS_PROJECTION */
void XGLAPI glMatrixMode(int mode)
{
    xgl_matrixMode = mode == GL_MODELVIEW ? D3DTS_WORLD : D3DTS_PROJECTION;
}

/* 071400: glPolygonOffset - D3D: SetViewport with MaxZ = (units + 1) * the MaxZ saved by glEnable(GL_POLYGON_OFFSET_FILL);
 * factor ignored */
void XGLAPI glPolygonOffset(float factor, float units)
{
    w44_D3DVIEWPORT8 vp = *D3DDEVICE_VIEWPORT(D3D__pDevice);
    vp.MaxZ = (float)((units + (xreal)1.0f) * xgl_savedMaxZ);
    D3DDevice_SetViewport(&vp);
}

/* 071460: MatrixStack_Push (ebx = stack) - appends a copy of m, doubling the array when full */
void MatrixStack_Push(xgl_matrixStack_t *stack, const float *m)
{
    int i;
    if (stack->count + 1 > stack->capacity) {
        float (*data)[16] = malloc(stack->capacity * 2 * sizeof(data[0]));
        memcpy(data, stack->data, stack->capacity * sizeof(data[0]));
        if (stack->data)
            free(stack->data);
        stack->data = data;
        stack->capacity *= 2;
    }
    for (i = 0; i < 16; i++)
        stack->data[stack->count][i] = m[i];
    stack->count++;
}

/* 071550: glPopMatrix - the top of the current matrix's stack back into the device transform (D3DDevice_SetTransform);
 * an empty stack only warns (and sets an uninitialised matrix, as the original) */
void XGLAPI glPopMatrix(void)
{
    float m[16];
    xgl_matrixStack_t *stack = xgl_matrixMode == D3DTS_WORLD ? &xgl_modelviewStack : &xgl_projectionStack;
    int i;
    if (stack->count) {
        stack->count--;
        for (i = 0; i < 16; i++)
            m[i] = stack->data[stack->count][i];
    } else {
        Con_Printf("Warning - trying to pop() an empty MatrixStack!\n");
    }
    D3DDevice_SetTransform(xgl_matrixMode, m);
}

/* 0715C0: glPushMatrix - the device's current transform onto its stack */
void XGLAPI glPushMatrix(void)
{
    float m[16];
    xgl_matrixStack_t *stack = xgl_matrixMode == D3DTS_WORLD ? &xgl_modelviewStack : &xgl_projectionStack;
    const float *src = D3DDEVICE_TRANSFORM(D3D__pDevice, xgl_matrixMode);
    int i;
    for (i = 0; i < 16; i++)
        m[i] = src[i];
    MatrixStack_Push(stack, m);
}

/* 071610: glRotatef - only about a unit axis: the first of x, y, z that is exactly 1 picks the X, Y or Z rotation
 * matrix (row vectors) for D3DDevice_MultiplyTransform; any other axis does nothing */
void XGLAPI glRotatef(float angle, float x, float y, float z)
{
    float m[4][4];
    xreal a, s;
    float c;
    if (!(xgl_rotatePiInit & 1)) {
        xgl_rotatePiInit |= 1;
        xgl_rotatePi = (double)(XGL_atan(1.0) * 4.0);
    }
    a = angle * (xreal)xgl_rotatePi * (xreal)(double)(1.0 / 180);
    c = (float)XGL_fcos(a);
    s = XGL_fsin(a);
    if (x == 1.0f) {
        m[0][0] = 1.0f; m[0][1] = 0; m[0][2] = 0;
        m[1][0] = 0; m[1][1] = c; m[1][2] = (float)s;
        m[2][0] = 0; m[2][1] = (float)-s; m[2][2] = c;
    } else if (y == 1.0f) {
        m[0][0] = c; m[0][1] = 0; m[0][2] = (float)-s;
        m[1][0] = 0; m[1][1] = 1.0f; m[1][2] = 0;
        m[2][0] = (float)s; m[2][1] = 0; m[2][2] = c;
    } else if (z == 1.0f) {
        m[0][0] = c; m[0][1] = (float)s; m[0][2] = 0;
        m[1][0] = (float)-s; m[1][1] = c; m[1][2] = 0;
        m[2][0] = 0; m[2][1] = 0; m[2][2] = 1.0f;
    } else {
        return;
    }
    m[0][3] = m[1][3] = m[2][3] = 0;
    m[3][0] = m[3][1] = m[3][2] = 0;
    m[3][3] = 1.0f;
    D3DDevice_MultiplyTransform(xgl_matrixMode, &m[0][0]);
}

/* 071920: glTexEnvf - GL_TEXTURE_ENV_MODE of the active stage (truncated), for XGL_ApplyTextureStages */
void XGLAPI glTexEnvf(int target, int pname, float param)
{
    if (pname != GL_TEXTURE_ENV_MODE)
        return;
    xgl_texEnvMode[xgl_activeTexture] = Q_ftol(param);
    xgl_textureStagesValid = 0;
}

/* 071E80: glVertexPointer - pointer and stride kept for glDrawArrays */
void XGLAPI glVertexPointer(int size, int type, int stride, const void *pointer)
{
    xgl_vertexPointer = pointer;
    xgl_vertexStride = stride;
}

/* 071EA0: glTexCoordPointer - pointer and stride kept for glDrawArrays */
void XGLAPI glTexCoordPointer(int size, int type, int stride, const void *pointer)
{
    xgl_texCoordPointer = pointer;
    xgl_texCoordStride = stride;
}

/* 071EC0: glDrawArrays - whatever the mode: quads from 2D vertices, each its own glBegin(GL_QUADS) .. glEnd (D3D
 * QUADLIST begin / end in the push buffer, 4 x (glTexCoord2f, glVertex2f)).  As the original: `first` counts
 * quads-worth of texcoord strides into BOTH arrays (the vertex array is offset with the texcoord stride), and the
 * number of quads drawn is count / 4 - first */
void XGLAPI glDrawArrays(int mode, int first, int count)
{
    int tstride = xgl_texCoordStride / 4, vstride = xgl_vertexStride / 4, quads = count / 4, i;
    const float *tc = (const float *)xgl_texCoordPointer + first * tstride * 4;
    const float *v = (const float *)xgl_vertexPointer + first * tstride * 4;
    DWORD *put;

    if (first >= quads)
        return;
    for (quads -= first; quads; quads--) {
        xgl_beginMode = GL_QUADS;
        xgl_beginCount = 0;
        if (xgl_setFVFOnBegin)
            D3DDevice_SetVertexShader(XGL_FVF_3D_TEX);
        XGL_ApplyTextureStages();
        D3D_LazySetState();
        put = XGL_PushReserve();
        put[0] = NV097_SET_BEGIN_END;
        put[1] = D3DPT_QUADLIST;
        XGL_PushDone(put + 2);
        D3DDEVICE_STATEFLAGS(D3D__pDevice) |= D3DSTATE_BEGIN;
        for (i = 0; i < 4; i++) {
            glTexCoord2f(tc[0], tc[1]);
            glVertex2f(v[0], v[1]);
            tc += tstride;
            v += vstride;
        }
        D3DDevice_End();
    }
}

/* 0723C0: glDeleteTextures - D3D: SetTexture(0, NULL) (past the cache), then each named object's D3D texture
 * released (texture memory accounting first) and its sampler state back to the defaults (min POINT, mag / mip LINEAR,
 * WRAP) */
void XGLAPI glDeleteTextures(int n, const int *textures)
{
    int i;
    D3DDevice_SetTexture(0, NULL);
    for (i = 0; i < n; i++) {
        xgl_texture_t *t = &xgl_textures[textures[i]];
        if (t->d3dTexture) {
            TexMem_Untrack(t->d3dTexture, "\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\opengl32.cpp", 2935);
            D3DResource_Release(t->d3dTexture);
            t->d3dTexture = NULL;
        }
        t->magFilter = D3DTEXF_LINEAR;
        t->mipFilter = D3DTEXF_LINEAR;
        t->minFilter = D3DTEXF_POINT;
        t->addressU = D3DTADDRESS_WRAP;
        t->addressV = D3DTADDRESS_WRAP;
    }
}

/* 072F30: XGL_GetTexCoordScale (edx = width, ecx = height) - of the active stage's bound texture: its size in texels
 * when the D3D texture is linear (its Size field set: texel coordinates), else 1, 1 */
void XGL_GetTexCoordScale(int *width, int *height)
{
    xgl_texture_t *t = &xgl_textures[xgl_boundTexture[xgl_activeTexture]];
    if (((DWORD *)t->d3dTexture)[4]) {
        *width = t->width;
        *height = xgl_textures[xgl_boundTexture[xgl_activeTexture]].height;
    } else {
        *width = 1;
        *height = 1;
    }
}

/* 072F80: glMTexCoord2fSGIS - TEXTURE0_SGIS: NV097 texcoord 0 = s t; any other target: texcoord 1 (method from the
 * target) = s, t times the size of the ACTIVE stage's bound texture (linear textures on stage 1) */
void XGLAPI glMTexCoord2fSGIS(int target, float s, float t)
{
    DWORD *put;
    float ss, tt;
    xgl_texture_t *tex;
    if (target == TEXTURE0_SGIS) {
        put = XGL_PushReserve();
        put[0] = NV097_SET_TEXCOORD0_2F;
        ((float *)put)[1] = s;
        ((float *)put)[2] = t;
        XGL_PushDone(put + 3);
        return;
    }
    tex = &xgl_textures[xgl_boundTexture[xgl_activeTexture]];
    tt = tex->height * t;
    ss = tex->width * s;
    put = XGL_PushReserve();
    put[0] = target * 8 + 0x3FDD8;     /* TEXTURE1_SGIS: SET_VERTEX_DATA2F_M(10) */
    ((float *)put)[1] = ss;
    ((float *)put)[2] = tt;
    XGL_PushDone(put + 3);
}

/* 073030: glSelectTextureSGIS - the active stage: 0 for TEXTURE0_SGIS, 1 for anything else */
void XGLAPI glSelectTextureSGIS(int target)
{
    xgl_activeTexture = target != TEXTURE0_SGIS;
}

/* 073050: glStencilFunc - STENCILFUNC = func (GL_NEVER .. GL_ALWAYS), STENCILREF = ref, STENCILMASK = mask */
void XGLAPI glStencilFunc(int func, int ref, unsigned mask)
{
    XGL_SetRenderState(D3DRS_STENCILFUNC, func);
    XGL_SetRenderState(D3DRS_STENCILREF, ref);
    XGL_SetRenderState(D3DRS_STENCILMASK, mask);
}

/* 073180: XGL_StencilOp (eax = op) - GL stencil op -> D3DSTENCILOP_ (GL_INCR / GL_DECR -> the Xbox INCR / DECR
 * values; the others are GL's).  An unknown op returns garbage in the original (the caller's ecx); here the op */
int XGL_StencilOp(int op)
{
    switch (op) {
    case GL_KEEP: return GL_KEEP;
    case GL_INVERT: return GL_INVERT;
    case 0: return 0;
    case GL_REPLACE: return GL_REPLACE;
    case GL_INCR: return D3DSTENCILOP_INCR;
    case GL_DECR: return D3DSTENCILOP_DECR;
    }
    return op;
}

/* 0731D0: glStencilOp - STENCILFAIL, STENCILZFAIL, STENCILPASS */
void XGLAPI glStencilOp(int fail, int zfail, int zpass)
{
    XGL_SetRenderState(D3DRS_STENCILFAIL, XGL_StencilOp(fail));
    XGL_SetRenderState(D3DRS_STENCILZFAIL, XGL_StencilOp(zfail));
    XGL_SetRenderState(D3DRS_STENCILPASS, XGL_StencilOp(zpass));
}

/* 072480: glTexSubImage2D - not supported (no-op) */
void XGLAPI glTexSubImage2D(int target, int level, int xoffset, int yoffset, int width, int height, int format, int type,
                            const void *pixels)
{
}

/* 072490: GL_AttachBundleTexture (eax = bundle) - an .xpr bundle's entry (name first) loaded: every gltexture of that
 * name gets the bundle's texture as its D3D texture (NULL if missing); a texture not registered yet (reference count
 * 1) is registered first: its data offset becomes a GPU address in the bundle's memory, count 2 */
void GL_AttachBundleTexture(w46_xprBundle_t *bundle, const char **entry)
{
    int i;
    for (i = 0; i < numgltextures; i++) {
        DWORD *tex;
        if (strcmp(*entry, gltextures[i].identifier))
            continue;
        tex = XPRBundle_Find(bundle, *entry);
        if (tex && (tex[0] & 0xFFFF) == 1) {
            DWORD data = tex[1] + (DWORD)bundle->gpuBase;
            if ((tex[0] & 0x70000) != 0x20000)
                data &= 0x0FFFFFFF;
            tex[1] = data;
            tex[0]++;
        }
        xgl_textures[gltextures[i].texnum].d3dTexture = tex;
    }
}

/* 072560: GL_DetachBundleTexture - the first gltexture named name loses its D3D texture (bundle unloaded) */
void GL_DetachBundleTexture(const char *name)
{
    int i;
    for (i = 0; i < numgltextures; i++) {
        if (!strcmp(name, gltextures[i].identifier)) {
            xgl_textures[gltextures[i].texnum].d3dTexture = NULL;
            return;
        }
    }
}

/* 0725E0: GL_LoadXboxTexture - the texture of that name from the game's .xpr bundle (g_ExportPrecacheList) into
 * gltextures[slot] and GL texture name texnum, bound on the active stage: size from its top level, components 4 for
 * '{' / '}' names (alpha tested) and DXT3, else by type (0 / 4: 3, 1 - 3: 4, 5: 1), min / mag filter from
 * gl_texture_filter_min / gl_texture_filter (mipmapped) or GL_LINEAR.  Every "...hand" texture is the one
 * "shared/handfinal256.bmp" (loaded once: xgl_handTexture); de_prodigy's militiahead2 may be militiahead3.
 * Advances the loading screen.  Returns texnum, or -1 when the bundle has no such texture. */
int GL_LoadXboxTexture(const char *name, int mipmap, int type, int slot, int texnum)
{
    void *tex;
    w46_gltexture_t *glt;
    xgl_texture_t *t;
    w46_D3DSURFACE_DESC desc;
    char *d;
    const char *s;
    int len = strlen(name), n;

    if (len > 16 && *(const int *)(name + len - 16) == *(const int *)"hand") {
        if (xgl_handTexture != -1)
            return xgl_handTexture;
        tex = ExportPrecacheList_Find(g_ExportPrecacheList, "shared/handfinal256.bmp");
        xgl_handTexture = -2;
        if (tex)
            goto found;
    }
    if (xgl_prodigyHeadFix) {
        static const char head2[] = "prodigy/militia.mdlmilitiahead2.bmp";
        for (n = 0; n < 34 && name[0x11 + n] == head2[n]; n++)
            ;
        if (n == 34 && (tex = ExportPrecacheList_Find(g_ExportPrecacheList, "models/player/de_prodigy/militia.mdlmilitiahead3.bmp")))
            goto found;
    }
    tex = ExportPrecacheList_Find(g_ExportPrecacheList, name);
    if (!tex)
        return -1;
found:
    glt = &gltextures[slot];
    if (!loadscreen_off) {
        if (loadscreen_count < 0)
            loadscreen_count = 0;
        loadscreen_count++;
        if (loadscreen_count > loadscreen_max)
            loadscreen_max = loadscreen_count;
        LoadScreen_Progress(name, loadscreen_count, 0);
    }
    xgl_boundTexture[xgl_activeTexture] = texnum;
    glt->texnum = texnum;
    xgl_textureStagesValid = 0;
    d = glt->identifier;
    s = name;
    n = 63;
    if (*s) {
        do {
            if (n-- == 0)
                break;
            *d++ = *s;
        } while (*++s);
        if (n > 0)
            *d = 0;
    } else {
        *d = 0;
    }
    glt->mipmap = mipmap;
    glt->identifier[63] = 0;
    glt->servercount = type == 4 ? (short)gl_servercount : 0;
    glt->paletteslot = -1;
    t = &xgl_textures[glt->texnum];
    D3DTexture_GetLevelDesc(tex, 0, &desc);
    t->width = desc.Width;
    t->height = desc.Height;
    t->d3dTexture = tex;
    if (name[0] == '{' || name[0] == '}' || desc.Format == D3DFMT_DXT3) {
        t->components = 4;
    } else {
        switch (type) {
        case 0: case 4: t->components = 3; break;
        case 1: case 2: case 3: t->components = 4; break;
        case 5: t->components = 1; break;
        }
    }
    if (mipmap) {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (float)gl_texture_filter_min);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (float)gl_texture_filter);
    } else {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (float)GL_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (float)GL_LINEAR);
    }
    if (xgl_handTexture == -2)
        xgl_handTexture = glt->texnum;
    return glt->texnum;
}

/* 072840: GL_LoadPicture (edx = type) - GL_LoadXboxTexture into the next gltextures slot with the next texture name
 * (xpr_numtextures); -1 if missing or when the 1500 slots are full */
int GL_LoadPicture(int type, const char *name, int mipmap)
{
    int texnum = GL_LoadXboxTexture(name, mipmap, type, numgltextures, xpr_numtextures);
    if (texnum == -1)
        return -1;
    numgltextures++;
    xpr_numtextures++;
    if (numgltextures >= 1500) {
        numgltextures--;
        return -1;
    }
    return texnum;
}
