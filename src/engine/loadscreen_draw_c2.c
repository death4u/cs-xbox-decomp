/* loadscreen_draw_c2.c - draws the picture and the bar of the loading screen (decompiled from default.xbe).
 * External on the Vita: needs the emulated OpenGL of the Xbox version. */
#include "../cl_dll/world_mesh_c2.h"
#include "loadscreen_c2.h"
#include "../cl_dll/qgl_c2.h"
enum { GL_CULL_FACE = 0xB44, GL_DEPTH_TEST = 0xB71, GL_TRIANGLE_STRIP = 5, D3DPT_TRIANGLESTRIP = 6, D3DDEVICE_IN_BEGIN = 0x800 };
enum { NV_BEGIN_END = 0x417FC, NV_VERTEX2F = 0x81880 };     /* commands for the graphics chip, with the number of words that follow */
typedef struct { char m_x0[0x28]; void *resource; } GLXboxTexture;      /* a texture of the emulated OpenGL */
_Static_assert(sizeof(GLXboxTexture) == 0x2C, "GLXboxTexture");
GLOBAL(cvar_t, gl_d3dflip);                     /* 37775C */
GLOBAL(int, g_x4527FC);                         /* something of the flip */
GLOBAL(int, loadscreen_off); GLOBAL(byte, g_bXboxUILauncher);           /* 5520B4, 55230D */
GLOBAL(int, g_iProgressIcon); GLOBAL(int, g_iWhiteTexture);             /* 37A5B0, 37A5B4 */
/* the emulated OpenGL */
GLOBAL(int, xgl_stateFlags[13]);                /* 551E78: which cached states the chip has got */
GLOBAL(int, xgl_matrixMode);                    /* 4527D4: a D3DTS_ value */
GLOBAL(int, xgl_primitive); GLOBAL(int, xgl_vertexCount);               /* 4527D8, 45279C */
GLOBAL(int, xgl_stageEnabled0); GLOBAL(int, xgl_stageEnabled1);         /* 4527E8, 4527F0 */
GLOBAL(int, xgl_boundTexture[4]);               /* 45280C */
GLOBAL(GLXboxTexture, xgl_textures[]);          /* 452DFC */
GLOBAL(byte, xgl_useVertexShader);              /* 378877 */
GLOBAL(int, xgl_vertexFormat);                  /* 49EDFC */
GLOBAL(const float, g_matIdentity[16]);         /* 553120 */
GLOBAL(void, (APIENTRY *qglOrtho)(double l, double r, double b, double t, double n, double f));     /* 6A86C0 */
GLOBAL(byte, g_ExportPrecacheList[]);           /* 553E78 */
void xglColor4f(float r, float g, float b, float a);           /* 070550 */
void xglTexCoord2f(float s, float t);  /* 071890 */
void xglVertex2f(float x, float y);    /* 071D40 */
void D3DState_Push(void);                       /* 012AE0: all render and texture states on a stack */
void D3DState_Pop(void);                        /* 012B20 */
void D3DDevice_SetTransform(int state, const float *matrix);
void D3D_LazySetState(void);
void D3DDevice_End(void);
void D3DDevice_Swap(int flags);
int GL_LoadPicture(int type, const char *name, int flags);
void Draw_TexturedQuad(float x, float y, float w, float h, float s1, float t1, float s2, float t2);
void *ExportPrecacheList_Find(void *self, const char *name);

static void SwapWithFlag(void)
{
    if (gl_d3dflip.value != 0) g_x4527FC = TRUE;
    D3DDevice_Swap(0);
}

/* 0C2AC0: LoadScreen_Draw - the picture of the map, or the general one, with the bar */
void LoadScreen_Draw(void)
{
    if (g_iLevelPicture < 0) g_iLevelPicture = GL_LoadPicture(5, "levelloadscreen", 0);
    if (g_iLoadPicture < 0) g_iLoadPicture = GL_LoadPicture(5, "loadscreen", 0);
    xglColor4f(1, 1, 1, 1);
    D3DState_Push();
    GL_Bind(g_iLevelPicture < 0 ? g_iLoadPicture : g_iLevelPicture);
    Draw_TexturedQuad(0, 0, 640, 480, 0, 0, 1, 1);
    if (!g_bXboxUILauncher && !loadscreen_off) LoadScreen_DrawBar(g_iLoadBarX, g_iLoadBarParam);
    else SwapWithFlag();
    D3DState_Pop();
}

static void SetStageEnabled(void)
{
    if (xgl_activeTexture == 0) xgl_stageEnabled0 = TRUE; else xgl_stageEnabled1 = TRUE;
    xgl_textureStagesValid = FALSE;
}

static void LoadIdentity(int matrix)
{
    xgl_matrixMode = matrix;
    D3DDevice_SetTransform(matrix, g_matIdentity);
}

static DWORD *PushBuffer_Reserve(void)
{
    DWORD *put = D3D__pDevice->m_pPut;
    if (put >= D3D__pDevice->m_pThreshold) put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    return put;
}

static void Vertex2f(float x, float y)          /* xglVertex2f, inlined */
{
    DWORD *put;
    xgl_vertexFormat = 0x144;
    put = PushBuffer_Reserve();
    put[0] = NV_VERTEX2F;
    ((float *)put)[1] = x;
    ((float *)put)[2] = y;
    D3D__pDevice->m_pPut = put + 3;
}

/* 0C2BC0: LoadScreen_DrawBar - the bar from 74 to x (its frame is part of the picture), then shows everything */
void LoadScreen_DrawBar(int x, int param)
{
    void *whiteBox;
    GLXboxTexture *texture;
    DWORD *put;
    float right;
    memset(xgl_stateFlags, 0, sizeof xgl_stateFlags);
    g_iLoadBarX = x;
    g_iLoadBarParam = param;
    /* one texture stage, blending, no lighting */
    glDisable(GL_DEPTH_TEST);
    GL_SelectTexture(TEXTURE0_SGIS + 1);
    glDisable(GL_TEXTURE_2D);
    GL_SelectTexture(TEXTURE0_SGIS);
    SetStageEnabled();
    GL_DisableMultitexture();
    SetStageEnabled();
    if (!r_onlyClientDraws) {
        XGL_SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        XGL_SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    D3D__DirtyFlags |= 0x1200;
    /* 640 x 480 dots */
    LoadIdentity(D3DTS_PROJECTION);
    qglOrtho(0, 640, 480, 0, -1, 1);
    LoadIdentity(D3DTS_WORLD);
    glDisable(GL_CULL_FACE);
    qglEnable(GL_TEXTURE_2D);
    qglColor4f(0.71f, 0.63f, 0.57f, 1);
    GL_Bind(g_iWhiteTexture);
    xgl_boundTexture[xgl_activeTexture] = g_iProgressIcon;
    xgl_textureStagesValid = FALSE;
    texture = &xgl_textures[xgl_boundTexture[0]];
    whiteBox = ExportPrecacheList_Find(g_ExportPrecacheList, "whitebox");
    if (whiteBox) texture->resource = whiteBox;
    /* glBegin(GL_TRIANGLE_STRIP) */
    xgl_primitive = GL_TRIANGLE_STRIP;
    xgl_vertexCount = 0;
    if (xgl_useVertexShader) D3DDevice_SetVertexShader(D3DFVF_XYZ | 0x40 | D3DFVF_TEX2);
    XGL_ApplyTextureStages();
    D3D_LazySetState();
    put = PushBuffer_Reserve();
    put[0] = NV_BEGIN_END;
    put[1] = D3DPT_TRIANGLESTRIP;
    D3D__pDevice->m_pPut = put + 2;
    D3D__pDevice->m_Flags |= D3DDEVICE_IN_BEGIN;
    xglTexCoord2f(0.5f, 0.5f);
    Vertex2f(74, 429);
    Vertex2f(74, 431);
    right = x + 2;
    xglVertex2f(right, 429);
    xglVertex2f(right, 431);
    D3DDevice_End();
    xglColor4f(1, 1, 1, 1);
    SwapWithFlag();
}
