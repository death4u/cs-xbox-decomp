/* tri_api_c2.c: the triangle API that the engine gives to the client DLL and uses itself (0x093A00-0x093F6F), the fog and two
 * helpers of the Xbox renderer: the shaders and the matrix that turns world into screen coordinates */
#include "r_studio_c2.h"
#include "world_mesh_c2.h"

/* 093980: R_RenderFog: gives the fog to OpenGL */
void R_RenderFog(void)
{
    qglEnable(GL_FOG);
    qglFogi(GL_FOG_MODE, GL_EXP2);
    qglFogf(GL_FOG_DENSITY, flFogDensity);
    qglHint(GL_FOG_HINT, GL_NICEST);
    qglFogfv(GL_FOG_COLOR, g_flFogColor);
    qglFogf(GL_FOG_START, flFogStart);
    qglFogf(GL_FOG_END, flFogEnd);
}

/* 093A00: tri_GL_FogParams */
void tri_GL_FogParams(float density, int fogSkybox)
{
    flFogDensity = density;
    bFogSkybox = fogSkybox;
}

/* 093A20: tri_GL_Fog: color 0 .. 255 */
void tri_GL_Fog(float *color, float start, float end, int on)
{
    r_fogOn = on;
    if (!on) return;
    g_flFogColor[0] = color[0] * 0.003921568859368563f;     /* 1 / 255 */
    g_flFogColor[1] = color[1] * 0.003921568859368563f;
    g_flFogColor[2] = color[2] * 0.003921568859368563f;
    g_flFogColor[3] = 1.0f;
    flFogStart = start;
    flFogEnd = end;
}

/* 093A80: tri_GL_Begin */
void tri_GL_Begin(int primitive) { qglBegin(g_glPrimitives[primitive]); }

/* 093AA0: tri_GL_End */
void tri_GL_End(void) { qglEnd(); }

/* 093AB0: tri_GL_TexCoord2f */
void tri_GL_TexCoord2f(float u, float v) { qglTexCoord2f(u, v); }

/* 093AD0: tri_GL_Vertex3fv */
void tri_GL_Vertex3fv(float *v) { qglVertex3fv(v); }

/* 093AE0: tri_GL_Vertex3f */
void tri_GL_Vertex3f(float x, float y, float z) { qglVertex3f(x, y, z); }

/* 093B00: tri_GL_Color4f: premultiplied by the alpha value except for kRenderTransAlpha; remembered for tri_GL_Brightness */
void tri_GL_Color4f(float r, float g, float b, float a)
{
    if (tri_rendermode == RM_TRANS_ALPHA) {
        int ia = (int)((xreal)a * 255.0f), ib = (int)((xreal)b * 255.9f), ig = (int)((xreal)g * 255.9f), ir = (int)((xreal)r * 255.9f);
        qglColor4ub(ir, ig, ib, ia);
    } else
        qglColor4f(r * a, g * a, b * a, 1.0f);
    tri_r = r;
    tri_g = g;
    tri_b = b;
    tri_a = a;
}

/* 093BB0: tri_GL_Color4fRendermode */
void tri_GL_Color4fRendermode(float r, float g, float b, float a, int rendermode)
{
    if (rendermode == RM_TRANS_ALPHA) {
        tri_a = (xreal)a * (1.0 / 255.0);        /* sic: a is 0 .. 1 already */
        qglColor4f(r, g, b, a);
    } else
        qglColor4f(r * a, g * a, b * a, 1.0f);
}

/* 093C20: tri_GL_Color4ub */
void tri_GL_Color4ub(byte r, byte g, byte b, byte a)
{
    tri_r = r * (1.0 / 255.0);
    tri_g = g * (1.0 / 255.0);
    tri_b = b * (1.0 / 255.0);
    tri_a = a * (1.0 / 255.0);
    qglColor4f(tri_r, tri_g, tri_b, 1.0f);
}

/* 093CB0: tri_GL_Brightness: repeats the color with another brightness */
void tri_GL_Brightness(float x)
{
    qglColor4f((xreal)tri_r * tri_a * x, (xreal)tri_g * tri_a * x, (xreal)tri_a * tri_b * x, 1.0f);
}

/* 093D00: tri_GL_RenderMode */
void tri_GL_RenderMode(int mode)
{
    switch (mode) {
    case RM_NORMAL:
        qglDisable(GL_BLEND);
        qglDepthMask(1);
        qglShadeModel(GL_FLAT);
        break;
    case RM_TRANS_COLOR:
    case RM_TRANS_TEXTURE:
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglEnable(GL_BLEND);
        qglShadeModel(GL_SMOOTH);
        break;
    case RM_TRANS_ALPHA:
        qglEnable(GL_BLEND);
        GL_TexEnvMode(GL_MODULATE);
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglShadeModel(GL_SMOOTH);
        qglDepthMask(0);
        break;
    case RM_TRANS_ADD:
        qglBlendFunc(GL_ONE, GL_ONE);
        qglEnable(GL_BLEND);
        qglDepthMask(0);
        qglShadeModel(GL_SMOOTH);
        break;
    }
    tri_rendermode = mode;
}

/* 093E00: tri_GL_CullFace: TRI_FRONT, TRI_NONE */
void tri_GL_CullFace(int style)
{
    if (style == 0) {
        qglEnable(GL_CULL_FACE);
        qglCullFace(GL_FRONT);
    } else if (style == 1)
        qglDisable(GL_CULL_FACE);
}

/* 093E30: tri_SpriteTexture: binds a frame of a sprite; 0: it has none */
int tri_SpriteTexture(model_t *model, int frame)
{
    msprite_t *psprite = MODEL_EXTRADATA(model);
    if (!psprite) {
        Con_Printf("Sprite:  no pSprite!!!\n");
        return 0;
    }
    if (frame >= psprite->numframes || frame < 0) {
        Con_Printf("Sprite: no such frame %d\n", frame);
        frame = 0;
    }
    if (psprite->frames[frame].type != 0 /* SPR_SINGLE */ || !psprite->frames[frame].frameptr) return 0;
    GL_Bind(psprite->frames[frame].frameptr->gl_texturenum);
    return 1;
}

/* 093E90: tri_GetMatrix */
void tri_GetMatrix(int pname, float *matrix) { qglGetFloatv(pname, matrix); }

/* 093EB0: tri_WorldToScreen: TRUE: the point is behind the viewer */
int tri_WorldToScreen(float *world, float *screen) { return ScreenTransform(world, screen); }

/* 093EC0: tri_ScreenToWorld */
void tri_ScreenToWorld(float *screen, float *world) { WorldTransform(screen, world); }

/* 093ED0: tri_BoxInPVS */
int tri_BoxInPVS(float *mins, float *maxs) { return PVSNode(MODEL_NODES(cl_worldmodel), mins, maxs) != 0; }

/* 093F00: tri_LightAtPoint: 0 .. 255 */
void tri_LightAtPoint(float *pos, float *value)
{
    colorVec buffer, color = *R_LightPoint(pos, &buffer);
    value[0] = color.r;
    value[1] = color.g;
    value[2] = color.b;
}

GLOBAL(const DWORD *, g_vsDeclarations[2]); GLOBAL(const DWORD *, g_vsFunctions[2]);   /* 3791A4, 37919C */
GLOBAL(const D3DPIXELSHADERDEF *, g_psDefinitions[3]);     /* 3791AC */
GLOBAL(int, xgl_vertexShaders[2]); GLOBAL(int, water_vertexShaderSet);     /* 4DF16C, 4DF174 (w50 names the selection water_vertexShaderSet; the name xgl_pixelShader is the GL layer's 49EE0C): handles; 3: none selected (1: the first) */
typedef struct { D3DPixelShader shader; D3DPIXELSHADERDEF def; } ownpixelshader_t;
GLOBAL(ownpixelshader_t *, xgl_pixelShaders[3]); GLOBAL(int, water_pixelShaderSet);     /* 4DF178, 4DF184: 4: none selected */
/* 093F70: GL_CreateShaders: the shaders of the OpenGL emulation */
void GL_CreateShaders(void)
{
    int i;
    water_vertexShaderSet = 3;
    for (i = 0; i < 2; i++)
        if (D3DDevice_CreateVertexShader(g_vsDeclarations[i], g_vsFunctions[i], &xgl_vertexShaders[i], 0) < 0) Sys_Error("Create vertex shader failed\n");
    water_pixelShaderSet = 4;
    for (i = 0; i < 3; i++) {                /* D3DDevice_CreatePixelShader */
        ownpixelshader_t *own = XMemAlloc(sizeof(*own), XALLOC_D3D);
        if (!own) continue;
        own->shader.refCount = 1;
        own->shader._x4 = 1;
        own->shader.def = &own->def;
        own->def = *g_psDefinitions[i];
        xgl_pixelShaders[i] = own;
    }
}

GLOBAL(D3DMATRIX, g_worldToClip);            /* 553160 */
/* 094020: GL_SaveViewProjection: world * projection, transposed for a vertex shader */
void GL_SaveViewProjection(void)
{
    D3DMATRIX world, projection, product;
    memcpy(world, D3D__pDevice->m_Transform[D3DTS_WORLD], sizeof(world));
    memcpy(projection, D3D__pDevice->m_Transform[D3DTS_PROJECTION], sizeof(projection));
    D3DXMatrixMultiply(product, world, projection);
    D3DXMatrixTranspose(g_worldToClip, product);
}
