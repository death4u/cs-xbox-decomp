#ifndef VID_D3D_C2_H
#define VID_D3D_C2_H
/* vid_d3d_c2.h: what vid_d3d_c2.c needs of Direct3D and of the picture bundles (.xpr) */
enum { D3DTSS_COLOROP = 12, D3DTSS_COLORARG0, D3DTSS_COLORARG1, D3DTSS_COLORARG2, D3DTSS_ALPHAOP };
enum { D3DTOP_DISABLE = 1, D3DTOP_MODULATE = 4, D3DTA_DIFFUSE = 0, D3DTA_TEXTURE = 2 };
enum { D3DCLEAR_ALL = 0xF3, D3DFVF_XYZRHW = 4, D3DFVF_TEX1 = 0x100, D3DPT_QUADLIST = 8, D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40 };
enum { D3DDIRTYFLAG_TEXTURE_STATE_0 = 0x800 };
#ifndef D3D__DirtyFlags
GLOBAL(DWORD, D3D__DirtyFlags);                  /* 316FF0 */
#endif
GLOBAL(DWORD, D3D__TextureState[]);              /* 314930 */
GLOBAL(DWORD, D3D__PushBufferSize);              /* 3181A8 */
GLOBAL(int, g_iScreenWidth);                /* 553620: in the CGame object (5535E8), D3DPRESENT_PARAMETERS */
GLOBAL(void *, g_pD3D);                          /* 553614 */
GLOBAL(void *, g_pd3dDevice);                    /* 553618 */
GLOBAL(D3DVertexBuffer *, g_pLoadingQuad);       /* 55361C */
GLOBAL(int, g_ExportPrecacheList[]);                       /* 553E78: the loaded picture bundles */
GLOBAL(int, g_bLauncherUI);                      /* 551854 */
GLOBAL(int, g_371608);                           /* cleared after the first start: no black flash later */
GLOBAL(byte, g_bLaunchedFromDash);               /* 552088 */
GLOBAL(int, g_x5520A4);
GLOBAL(int, g_iProgressIcon);                    /* 37A5B0 */
GLOBAL(int, g_iWhiteTexture);                    /* 37A5B4 */
GLOBAL(int, g_37A5B8);                           /* the loading bar's position */
GLOBAL(int, loadscreen_off);                     /* 5520B4 */
GLOBAL(int, loadscreen_max);                     /* 5520A8 */
GLOBAL(int, g_LangNames);                        /* 553850: std::map<int, std::string> */
typedef struct cvar_s_vid { const char *name, *string; int flags; float value; struct cvar_s_vid *next; } vid_cvar_t;
GLOBAL(vid_cvar_t, gl_d3dflip);                  /* 37775C */
GLOBAL(int, g_x4527FC);
GLOBAL(int, g_379F90);
GLOBAL(int, g_nFenceDelay);                      /* 3A3FEC: frames until the fences are valid */
GLOBAL(DWORD, g_FrameFences[3]);                 /* 5BD978 */
GLOBAL(byte, g_VoiceManager[]);                  /* 553ED8 */

int GetLanguage_xb(void);
msvc_string *LanguageMap_Get(void *self, const int *language);
int D3D_CreateDevice(int behaviorFlags, void *params, void **ppDevice);
void D3DDevice_Clear(int count, const void *rects, int flags, int color, float z, int stencil);
void D3DDevice_Swap(int flags);
void D3DDevice_DrawVertices(int primitiveType, int startVertex, int vertexCount);
DWORD D3DDevice_InsertFence(int flags);
D3DVertexBuffer *D3DDevice_CreateVertexBuffer2(int length);
int D3DResource_Release(void *resource);
void *ExportPrecacheList_Load(void *self, const char *filename, void *buffer, unsigned bufferSize);
void ExportPrecacheList_Free(void *self, void *bundle);
void *XPR_GetTexture(void *bundle, const char *name);
void XPR_LoadByName(const char *name);
void XGL_Init(void);
int GL_LoadPicture(int type, const char *name, int flags);
void LoadScreen_Progress(const char *icon, int value, int redraw);
void LoadFonts(void);
void SoundMgr_Frame(void *self);
void Sleep_xb(DWORD milliseconds);
#endif
