/* vgui_int_c2.c - the calls from the engine into VGUI (GoldSrc vgui_int.cpp) */
#include "vgui_surface_c2.h"
#include "d3d8_xbox_c2.h"
GLOBAL(Panel *, staticPanel);                        /* 552028: the root of all panels */
GLOBAL(EngineSurfaceWrap *, staticEngineSurfaceWrap);      /* 55202C */
GLOBAL(EngineSurface *, staticEngineSurface);        /* 55200C */
typedef struct { const char *name, *string; int flags; float value; void *next; } engcvar_t;
GLOBAL(engcvar_t, vgui_emulatemouse);                /* 37A108 */
GLOBAL(void *, g_pFullFileSystem);                   /* 438C28 */
GLOBAL(void, (*g_pfnVGuiWrapGetPanelHook)(void));                                   /* 3785F4 */
GLOBAL(void, (*g_pfnVGuiViewportPaintBackgroundHook)(int **extents));               /* 3785F8 */
void *Sys_CreateInterface(const char *name, int *returnCode);       /* 065B10 */
engcvar_t *Cvar_FindVar(const char *name);
void Cvar_RegisterVariable(engcvar_t *var);
#define FS_CALL(slot, ret, ...) ((ret (THISCALL *)(void *, ##__VA_ARGS__))(*(void ***)g_pFullFileSystem)[slot])
void *GlobalAlloc_xb(unsigned flags, unsigned size);
void *GlobalLock_xb(void *handle);
int GlobalUnlock_xb(void *handle);
void *GlobalFree_xb(void *handle);
/* the picture */
GLOBAL(int, glx); GLOBAL(int, gly); GLOBAL(int, glwidth); GLOBAL(int, glheight);       /* 6CE528, 6CE27C, 6CE3C8, 6CE274 */
GLOBAL(float, mp_dedicated_server_value);            /* 37772C */
GLOBAL(int, g_bNoWorldDrawn);                        /* 5520A4 */
GLOBAL(int, cls_state);                              /* 7812E0 */
GLOBAL(double, cl_time);                             /* 74A290 */
GLOBAL(int, cl_intermission);                        /* 74A27C */
GLOBAL(int, key_dest);                               /* 551DF0 */
GLOBAL(int, host_6CE288);                            /* the game is paused */
GLOBAL(int, g_bClientDllCall);
GLOBAL(void, (*cl_funcs_pHudRedraw)(float time, int intermission));          /* 7D6CAC */
#define ca_active 5
void V_RenderView(void);                             /* 0B5E90 */
void SCR_CalcRefdef(void);                           /* 055850 */
void GL_Set2D(void);                                 /* 058F70 */
void Con_DrawConsole(void);                          /* 040B20 */
void SCR_DrawPause(void);                            /* 047940 */
void SCR_DrawCrosshair(void);                        /* 065130 */
void R_DrawPostEffects(void);                        /* 0C2160 */

/* 0B4560: VGui_ViewportPaintBackground - the world and the 2D drawing over it, in the rectangle extents (x0, y0, x1, y1) */
void VGui_ViewportPaintBackground(int *extents)
{
    int x, y, width, height;
    g_pfnVGuiViewportPaintBackgroundHook(&extents);
    qglMatrixMode(GL_PROJECTION);
    qglPopMatrix();
    qglMatrixMode(GL_MODELVIEW);
    qglPopMatrix();
    qglEnable(GL_DEPTH_TEST);
    qglEnable(GL_CULL_FACE);
    qglEnable(GL_BLEND);
    x = glx;
    y = gly;
    width = glwidth;
    height = glheight;
    glx = extents[0];
    gly = glheight - extents[3];
    glwidth = extents[2] - extents[0];
    glheight = extents[3] - extents[1];
    SCR_CalcRefdef();
    g_bNoWorldDrawn = TRUE;
    if (mp_dedicated_server_value == 0) {
        V_RenderView();
        if (cls_state == ca_active) {
            g_bNoWorldDrawn = FALSE;
            R_DrawPostEffects();
        }
    }
    GL_Set2D();
    if (!host_6CE288 && (cl_intermission != 1 || key_dest)) Con_DrawConsole();
    if (cls_state == ca_active && mp_dedicated_server_value == 0) {
        int intermission = cl_intermission == 1;
        g_bClientDllCall = TRUE;
        if (cl_funcs_pHudRedraw) cl_funcs_pHudRedraw(cl_time, intermission);
        g_bClientDllCall = FALSE;
    }
    if (host_6CE288) SCR_DrawPause();
    SCR_DrawCrosshair();
    qglMatrixMode(GL_PROJECTION);
    qglPopMatrix();
    qglMatrixMode(GL_MODELVIEW);
    qglPopMatrix();
    qglEnable(GL_DEPTH_TEST);
    qglEnable(GL_CULL_FACE);
    qglEnable(GL_BLEND);
    glx = x;
    gly = y;
    glwidth = width;
    glheight = height;
    SCR_CalcRefdef();
    GL_Set2D();
}

/* 0B5340: VGui_Shutdown */
void VGui_Shutdown(void)
{
    EngineSurfaceWrap *wrap = staticEngineSurfaceWrap;
    if (staticPanel) free(staticPanel);
    staticPanel = NULL;
    if (wrap) {
        EngineSurfaceWrap_Destruct(wrap);
        free(wrap);
    }
    staticEngineSurfaceWrap = NULL;
    if (staticEngineSurface) {
        V_EngineSurface_DeletingDestructor(staticEngineSurface, 1);
        staticEngineSurface = NULL;
    }
}

/* 0B53A0: VGui_LoadBMP - reads a picture of 256 colours and closes the file; false if it is no .bmp */
int VGui_LoadBMP(void *file, byte *rgba, int *wide, int *tall)
{
    struct { unsigned short type, words[6]; } fileHeader;                 /* BITMAPFILEHEADER */
    typedef struct { int size, width, height, more[7]; byte colors[256][4]; byte pixels[1]; } bitmapinfo_t;
    int size = FS_CALL(15, int, void *)(g_pFullFileSystem, file), loaded = FALSE;
    FS_CALL(21, int, void *, int, void *)(g_pFullFileSystem, &fileHeader, 14, file);
    if (fileHeader.type == 0x4D42) {                                      /* "BM" */
        void *memory = GlobalAlloc_xb(0x42, size - 14);                   /* GMEM_MOVEABLE | GMEM_ZEROINIT */
        bitmapinfo_t *bitmap = GlobalLock_xb(memory);
        FS_CALL(21, int, void *, int, void *)(g_pFullFileSystem, bitmap, size - 14, file);
        *wide = bitmap->width;
        *tall = bitmap->height;
        for (int y = 0; y < *tall; y++)                                   /* the last line comes first */
            for (int x = 0; x < *wide; x++) {
                const byte *color = bitmap->colors[bitmap->pixels[(*tall - y - 1) * *wide + x]];
                byte *pixel = &rgba[(y * *wide + x) * 4];
                pixel[0] = color[2];
                pixel[1] = color[1];
                pixel[2] = color[0];
                pixel[3] = 255;
            }
        loaded = TRUE;
        GlobalUnlock_xb(memory);
        GlobalFree_xb(memory);
    }
    FS_CALL(12, void, void *)(g_pFullFileSystem, file);
    return loaded;
}

/* 0B54B0: VGui_Startup */
void VGui_Startup(void)
{
    EngineSurfaceWrap *wrap;
    if (staticEngineSurfaceWrap) return;
    V_App_reset(App_instance);
    staticPanel = malloc(sizeof(Panel));
    if (staticPanel) staticPanel = Panel_Construct(staticPanel, 0, 0, 320, 240);
    V_Panel_setPaintBorderEnabled(staticPanel, FALSE);
    V_Panel_setPaintBackgroundEnabled(staticPanel, FALSE);
    V_Panel_setPaintEnabled(staticPanel, FALSE);
    V_Panel_setCursor(staticPanel, V_Scheme_getCursor(V_App_getScheme(App_instance), scu_none));
    wrap = malloc(sizeof(EngineSurfaceWrap));
    if (wrap) wrap = EngineSurfaceWrap_Construct(wrap, staticPanel, Sys_CreateInterface("EngineSurface004", NULL));
    staticEngineSurfaceWrap = wrap;
    if (!Cvar_FindVar("vgui_emulatemouse")) Cvar_RegisterVariable(&vgui_emulatemouse);
    g_pfnVGuiWrapGetPanelHook();
    if (staticPanel) V_Panel_setBounds(staticPanel, 0, 0, 640, 480);
}

/* 0B55D0: VGui_GetPanel */
Panel *VGui_GetPanel(void)
{
    g_pfnVGuiWrapGetPanelHook();
    return staticPanel;
}

/* 0B55E0: VGui_Paint */
void VGui_Paint(int paintAll)
{
    Panel *panel, *root;
    int extents[4];
    V_SurfaceBase_setEmulatedCursorVisible(staticEngineSurfaceWrap, vgui_emulatemouse.value != 0);
    panel = VGui_GetPanel();
    if (!panel) return;
    root = VGui_GetPanel();
    if (root) V_Panel_setBounds(root, 0, 0, 640, 480);
    V_Panel_repaint(panel);
    V_App_externalTick(App_instance);
    if (paintAll) {
        V_Panel_paintTraverse(panel);
        return;
    }
    V_Panel_getAbsExtents(panel, &extents[0], &extents[1], &extents[2], &extents[3]);
    VGui_ViewportPaintBackground(extents);
}
