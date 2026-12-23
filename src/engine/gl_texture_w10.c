/* gl_texture_w10.c - the GL texture table of the Xbox engine (gl_draw.c: freeing and unloading textures, palette
 * slots), 0x048630-0x048875, agent w10.  The qgl* function pointers are the platform's GL (D3D on the Xbox): the
 * decompiled renderer replaces them behind the same names. */
#include "model_w10.h"

#define MAX_PALETTE_SLOTS 350
typedef struct { int id, refcount; void *palette; } paletteslot_t;     /* 0x0C */
typedef struct {
    int texnum;
    short servercount, paletteslot;     /* +4, +6 */
    int width, height;                  /* +8 */
    int mipmap;                         /* +10 */
    char identifier[64];                /* +14 */
} gltexture_t;                          /* 0x54 */
_Static_assert(sizeof(gltexture_t) == 0x54, "gltexture_t");

GLOBAL(gltexture_t, gltextures[1500]);  /* 723280 */
GLOBAL(paletteslot_t, gl_paletteslots[MAX_PALETTE_SLOTS]);   /* 741F40 */
GLOBAL(int, gl_defaulttexnum);          /* 741F30: what GL_UnloadTexture(s) bind before freeing */
GLOBAL(int, gl_currentpalette);         /* 372A20 */
GLOBAL(int, gl_servercount);            /* 551D98 */
#ifdef DECOMP_TEST
#define GLAPI __attribute__((stdcall))
#else
#define GLAPI
#endif
typedef void (GLAPI *pfnglDeleteTextures_t)(int n, const unsigned *textures);
typedef void (GLAPI *pfnglColorTableEXT_t)(int target, int internalformat, int width, int format, int type, const void *data);
GLOBAL(pfnglDeleteTextures_t, qglDeleteTextures);   /* 6A8D94 */
GLOBAL(pfnglColorTableEXT_t, qglColorTableEXT);     /* 6A88D8 */
void GL_Bind(int texnum);               /* 046900 (ecx = texnum) */

/* 048630: GL_FreeTexture: deletes the texture, releases its palette slot, clears the entry but keeps its number */
void GL_FreeTexture(gltexture_t *glt)
{
    int texnum = glt->texnum, slot, i;
    qglDeleteTextures(1, (const unsigned *)glt);
    slot = glt->paletteslot;
    if (slot >= 0) {
        if (gl_paletteslots[slot].refcount > 1) gl_paletteslots[slot].refcount--;
        else if (slot >= 0 && slot < MAX_PALETTE_SLOTS) {
            gl_paletteslots[slot].id = -1;
            gl_paletteslots[slot].refcount = 0;
        }
    }
    for (i = 0; i < (int)(sizeof(*glt) / 4); i++) ((int *)glt)[i] = 0;
    glt->texnum = texnum;
    glt->servercount = -1;
}

/* 0486F0: GL_UnloadTextures: frees the textures of earlier servers */
void GL_UnloadTextures(void)
{
    int i;
    GL_Bind(gl_defaulttexnum);
    for (i = 0; i < numgltextures; i++)
        if (gltextures[i].servercount > 0 && gltextures[i].servercount != gl_servercount) GL_FreeTexture(&gltextures[i]);
}

/* 048740: GL_UnloadTexture */
void GL_UnloadTexture(const char *identifier)
{
    int i;
    GL_Bind(gl_defaulttexnum);
    for (i = 0; i < numgltextures; i++) {
        if (!strcmp(identifier, gltextures[i].identifier)) {
            if (gltextures[i].servercount >= 0) GL_FreeTexture(&gltextures[i]);
            return;
        }
    }
}

/* 0487B0: GL_ResetPaletteSlots */
void GL_ResetPaletteSlots(void)
{
    int i;
    for (i = 0; i < MAX_PALETTE_SLOTS; i++) {
        gl_paletteslots[i].id = -1;
        gl_paletteslots[i].refcount = 0;
    }
}

/* 0487E0: GL_ResetReservedPaletteSlots: the last six slots */
void GL_ResetReservedPaletteSlots(void)
{
    int i;
    for (i = MAX_PALETTE_SLOTS - 6; i < MAX_PALETTE_SLOTS; i++) {
        gl_paletteslots[i].id = -1;
        gl_paletteslots[i].refcount = 0;
    }
}

/* 048830: GL_SelectPalette */
void GL_SelectPalette(int slot)
{
    if (gl_currentpalette == slot || !qglColorTableEXT) return;
    gl_currentpalette = slot;
    qglColorTableEXT(0x81FB /* GL_SHARED_TEXTURE_PALETTE_EXT */, 0x1907 /* GL_RGB */, 256, 0x1907, 0x1401 /* GL_UNSIGNED_BYTE */,
                     slot >= 0 ? gl_paletteslots[slot].palette : 0);
}
