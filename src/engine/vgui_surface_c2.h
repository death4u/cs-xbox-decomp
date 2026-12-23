/* vgui_surface_c2.h - the engine side of VGUI: the surface that draws with OpenGL (EngineSurface), its adapter to vgui::SurfaceBase
 * (EngineSurfaceWrap) and the calls of the engine (vgui_int) */
#ifndef VGUI_SURFACE_C2_H
#define VGUI_SURFACE_C2_H
#include "vgui_c2.h"
#include "qgl_c2.h"
typedef struct { int left, top, right, bottom; } SurfaceRect;
typedef struct { float s0, t0, s1, t1; } TexCoords;
typedef struct { int _id, _wide, _tall; TexCoords _texCoords; } SurfaceTexture;          /* texture coordinates of the used part */
/* the font of the glyphs on up to four textures of 256 x 256 */
#define FONT_PAGES 4
#define FONT_PAGE_SIZE 256
typedef struct { int id, pageCount, pageForChar[256], bindIndex[FONT_PAGES]; TexCoords texCoord[256]; int contextCount; } FontInfo;
_Static_assert(sizeof(SurfaceTexture) == 0x1C && sizeof(FontInfo) == 0x141C, "surface layouts");
typedef struct { float texCoord[2], position[2]; } SurfaceVertex;
SurfaceBase *SurfaceBase_Construct(SurfaceBase *self, Panel *embeddedPanel);
/* vgui_EngineSurface_c2.c */
EngineSurface *EngineSurface_Construct(EngineSurface *self);
void EngineSurface_Destruct(EngineSurface *self);
SurfaceTexture *staticGetTextureById(int id);
byte ScissorRect_TexturedRect(int x0, int y0, int x1, int y1, float s0, float t0, float s1, float t1, SurfaceRect *outRect, TexCoords *outTexCoords);
byte ScissorRect(int x0, int y0, int x1, int y1, SurfaceRect *outRect);
/* vgui_EngineSurfaceWrap_c2.c */
EngineSurfaceWrap *EngineSurfaceWrap_Construct(EngineSurfaceWrap *self, Panel *embeddedPanel, EngineSurface *engineSurface);
void EngineSurfaceWrap_Destruct(EngineSurfaceWrap *self);
/* vgui_int_c2.c */
void VGui_Startup(void);
void VGui_Shutdown(void);
Panel *VGui_GetPanel(void);
void VGui_Paint(int paintAll);
void VGui_ViewportPaintBackground(int *extents);
int VGui_LoadBMP(void *file, byte *rgba, int *wide, int *tall);
#endif
