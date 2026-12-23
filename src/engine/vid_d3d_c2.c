/* vid_d3d_c2.c: the Direct3D device, the pictures of the loading screen and the frame flip (decompiled from default.xbe).
 * External on the Vita: the renderer there creates its own context and pictures. */
#include "d3d8_xbox_c2.h"
#include "stl_w12.h"
#include "vid_d3d_c2.h"
#define D3D__TextureState0 ((DWORD *)D3D__TextureState)

typedef struct { float x, y, z, rhw, u, v; } quadvertex_t;

/* "d:\media\textures\<language>" */
static void LanguageTextureDir(msvc_string *directory)
{
    int language = GetLanguage_xb();
    MStr_ConcatCS(directory, "d:\\media\\textures\\", LanguageMap_Get(&g_LangNames, &language));
}

/* shows a picture on the whole screen, in both buffers; false: out of memory */
static int ShowFullScreenPicture(D3DResource *texture)
{
    static const quadvertex_t quad[4] = { { 0, 0, 0.5f, 1, 0, 0 }, { 640, 0, 0.5f, 1, 1, 0 }, { 640, 480, 0.5f, 1, 1, 1 }, { 0, 480, 0.5f, 1, 0, 1 } };
    quadvertex_t *vertices;
    int i;
    g_pLoadingQuad = D3DDevice_CreateVertexBuffer2(sizeof(quad));
    if (!g_pLoadingQuad) return FALSE;
    vertices = VertexBuffer_Lock(g_pLoadingQuad);
    for (i = 0; i < 4; i++) vertices[i] = quad[i];
    D3DDevice_Clear(0, NULL, D3DCLEAR_ALL, 0xFF0000FF, 1.0f, 0);
    D3DDevice_SetTexture(0, texture);
    D3D__TextureState0[D3DTSS_COLOROP] = D3DTOP_MODULATE;
    D3D__TextureState0[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
    D3D__TextureState0[D3DTSS_COLORARG2] = D3DTA_DIFFUSE;
    D3D__TextureState0[D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0;
    D3DDevice_SetStreamSource(0, g_pLoadingQuad, sizeof(quadvertex_t));
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
    for (i = 0; i < 2; i++) {
        D3DDevice_DrawVertices(D3DPT_QUADLIST, 0, 4);
        D3DDevice_Swap(0);
    }
    D3DDevice_SetStreamSource(0, NULL, 0);
    D3DDevice_SetTexture(0, NULL);
    D3DResource_Release(texture);
    D3DResource_Release(g_pLoadingQuad);
    return TRUE;
}

/* one step of the loading bar (a macro of the original) */
static void LoadScreen_Step(void)
{
    if (loadscreen_off) return;
    if (g_37A5B8 < 0) g_37A5B8 = 0;
    g_37A5B8++;
    if (g_37A5B8 > loadscreen_max) loadscreen_max = g_37A5B8;
    LoadScreen_Progress("progressicon", g_37A5B8, 0);
}

/* 0AF1F0: VID_InitD3D (creates the device; the launcher then shows its loading picture and loads its textures) */
void VID_InitD3D(void)
{
    if (!g_pD3D) {
        g_pD3D = (void *)1;
        D3D__PushBufferSize = 512 * 1024;
        D3D__PushBufferSegmentSize = 64 * 1024;
        if (D3D_CreateDevice(D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_iScreenWidth, &g_pd3dDevice) < 0) return;
    }
    if (!g_bLauncherUI) {
        ExportPrecacheList_Load(&g_ExportPrecacheList, "d:\\media\\textures\\cstrike_common.xpr", 0, 0);
    } else {
        msvc_string directory, path, launcher;
        void *bundle;
        if (g_371608) {                          /* black in both buffers */
            for (int i = 0; i < 2; i++) {
                D3DDevice_Clear(0, NULL, D3DCLEAR_ALL, 0, 1.0f, 0);
                D3DDevice_Swap(0);
            }
        }
        LanguageTextureDir(&directory);
        MStr_ConcatSC(&path, &directory, "\\launcherloading.xpr");
        MStr_Destroy(&directory);
        bundle = ExportPrecacheList_Load(&g_ExportPrecacheList, MSTR(&path), 0, 0);
        if (g_bLaunchedFromDash) {
            if (!ShowFullScreenPicture(XPR_GetTexture(bundle, "loadscreen"))) {
                MStr_Destroy(&path);
                return;
            }
            ExportPrecacheList_Free(&g_ExportPrecacheList, bundle);
        }
        LanguageTextureDir(&directory);
        MStr_ConcatSC(&launcher, &directory, "\\launcher.xpr");
        MStr_AssignSub(&path, &launcher, 0, MSTR_NPOS);
        MStr_Destroy(&launcher);
        MStr_Destroy(&directory);
        ExportPrecacheList_Load(&g_ExportPrecacheList, MSTR(&path), 0, 0);
        MStr_Destroy(&path);
    }
    XGL_Init();
    if (!g_bLauncherUI || !g_371608) g_x5520A4 = TRUE;
    XPR_LoadByName("loading");
    g_iProgressIcon = GL_LoadPicture(5, "progressicon", 0);
    g_iWhiteTexture = GL_LoadPicture(5, "whitebox", 0);
    LoadScreen_Step();
    LoadFonts();
    LoadScreen_Step();
}

/* the GPU has not reached the fence yet */
static inline int FencePending(DWORD fence)
{
    D3DDevice *device = D3D__pDevice;
    DWORD gpuTime = *device->m_pGpuTime;
    return device->m_CpuTime - fence < device->m_CpuTime - gpuTime;
}

/* 0ACFE0: Sys_VID_FlipScreen (shows the frame; keeps the GPU at most two frames behind) */
void Sys_VID_FlipScreen(void)
{
    if (gl_d3dflip.value != 0) g_x4527FC = TRUE;
    D3DDevice_Swap(0);
    if (g_379F90) {
        g_FrameFences[0] = g_FrameFences[1];
        g_FrameFences[1] = g_FrameFences[2];
        g_FrameFences[2] = D3DDevice_InsertFence(0);
        if (g_nFenceDelay) g_nFenceDelay--;
    }
    if (g_nFenceDelay) return;
    if (FencePending(g_FrameFences[1])) SoundMgr_Frame(g_VoiceManager);
    if (!FencePending(g_FrameFences[1])) {
        g_379F90 = TRUE;
        return;
    }
    do Sleep_xb(2); while (FencePending(g_FrameFences[1]));
}
