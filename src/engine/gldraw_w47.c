/* gldraw_w47.c - agent w47: gl_draw.c leftovers (046950-046F3D) and common.c's COM_AddDefaultDir */
#include "w47.h"

/* 03F940: COM_AddDefaultDir (eax = dir): the file system's search paths for a game directory (no callers) */
void COM_AddDefaultDir(const char *dir)
{
    if (dir && *dir)
        FileSystem_SetGameDirectory(dir, com_gamedir[0] ? com_gamedir : 0);
}

/* 046950: Draw_Texels_f ("gl_texels") */
void Draw_Texels_f(void)
{
    Con_Printf("Current uploaded texels: %i\n", gl_texturememory);
}

/* 046970: GL_SelectTexture (esi = target): the multitexture unit, remembering each unit's bound texture */
void GL_SelectTexture(int target)
{
    if (!gl_mtexable)
        return;
    qglSelectTextureSGIS(target);
    if (target == oldtarget)
        return;
    cnttextures[oldtarget - gl_texture0] = currenttexture;
    currenttexture = cnttextures[target - gl_texture0];
    oldtarget = target;
}

/* 046A00: Draw_MessageFontInfo (edx = pWidth): the message font's character widths and its row height */
int Draw_MessageFontInfo(short *pWidth)
{
    w47_qfont_t *font = draw_fonts[3];
    int i;
    if (!font)
        return 0;
    if (pWidth)
        for (i = 0; i < 256; i++)
            pWidth[i] = font->fontinfo[i].charwidth;
    return font->rowheight;
}

/* 046E30: Draw_Init - draw commands and cvars, the menu wad (cached.wad, temporary pics), the decal names */
void Draw_Init(void)
{
    draw_menu_inited = 1;
    Cmd_AddCommand("gl_texturemode", Draw_TextureMode_f);
    Cmd_AddCommand("gl_texels", Draw_Texels_f);
    Cvar_RegisterVariable(&gl_nobind);
    Cvar_RegisterVariable(&gl_max_size);
    Cvar_RegisterVariable(&gl_round_down);
    Cvar_RegisterVariable(&gl_picmip);
    Cvar_RegisterVariable(&gl_palette_tex);
    GL_ResetPaletteSlots();
    menu_wad = malloc(sizeof(w20_cachewad_t));
    memset(menu_wad, 0, sizeof(w20_cachewad_t));
    Draw_CacheWadInit("cached.wad", 16, menu_wad);
    menu_wad->numpaths = 1;   /* tempWad */
    memset(decal_names, 0, sizeof(decal_names));
    draw_741F28 = xpr_numtextures;
    draw_741F1C = (void *)Draw_MiptexTexture;
    draw_741F18 = 0x20;
    xpr_numtextures++;
    Draw_UpdateConColor();
    r_filterTexture = xpr_numtextures;
}

/* 046F20: Draw_SetTextColor */
void Draw_SetTextColor(float r, float g, float b)
{
    draw_color[0] = r;
    draw_color[1] = g;
    draw_color[2] = b;
}
