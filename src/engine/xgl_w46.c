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
