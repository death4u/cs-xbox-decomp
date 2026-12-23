/* gldraw_w47.c - agent w47: gl_draw.c leftovers (046950-046F3D) and common.c's COM_AddDefaultDir */
#include "w47.h"
#include "qgl_w22.h"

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

/* 046C50: Draw_TextureMode_f ("gl_texturemode [name]"): shows or sets the min / mag filter of the mipmapped textures
 * (GL_Bind and GL_SelectPalette inlined) */
void Draw_TextureMode_f(void)
{
    unsigned int arg;
    int i, texnum, pal;
    byte *glt;
    g_pfnCmdArgcHook();
    if (cmd_argc == 1) {
        for (i = 0; i < 6; i++)
            if (gl_texture_filter_min == gl_texturemodes[i].minimize) {
                Con_Printf("%s\n", gl_texturemodes[i].name);
                return;
            }
        Con_Printf("current filter is unknown???\n");
        return;
    }
    for (i = 0; i < 6; i++) {
        arg = 1;
        g_pfnCmdArgvHook(&arg);
        if (!Q_strncasecmp(arg < cmd_argc ? cmd_argv[arg] : g_pszEmptyString, gl_texturemodes[i].name, 99999))
            break;
    }
    if (i == 6) {
        Con_Printf("bad filter name\n");
        return;
    }
    gl_texture_filter_min = gl_texturemodes[i].minimize;
    gl_texture_filter = gl_texturemodes[i].maximize;
    for (i = 0, glt = gltextures; i < numgltextures; i++, glt += 0x54) {
        if (!*(int *)(glt + 0x10))
            continue;
        texnum = *(int *)glt;
        pal = (texnum >> 16) - 1;
        texnum &= 0xFFFF;
        if (gl_nobind_value != 0.0f)
            texnum = gl_defaulttexnum;
        currenttexture = texnum;
        qglBindTexture(0x0DE1, texnum);   /* GL_TEXTURE_2D */
        if (pal >= 0 && gl_currentpalette != pal && qglColorTableEXT) {
            gl_currentpalette = pal;
            qglColorTableEXT(0x81FB, 0x1907, 256, 0x1907, 0x1401, *(void **)(gl_paletteslots + 12 * pal + 8));
        }
        qglTexParameterf(0x0DE1, 0x2801, (float)gl_texture_filter_min);   /* GL_TEXTURE_MIN_FILTER */
        qglTexParameterf(0x0DE1, 0x2800, (float)gl_texture_filter);       /* GL_TEXTURE_MAG_FILTER */
    }
}

/* 046A40: Draw_MessageCharacterAdd (eax = num): one character of the message font as an additive quad in
 * (r, g, b); returns its width */
int Draw_MessageCharacterAdd(int x, int y, int num, int r, int g, int b)
{
    w47_qfont_t *font = draw_fonts[3];
    int rowheight, width, start, col, row;
    float s1, t1, s2, t2, sw, th, fx, fy, fx2, fy2;
    num &= 0xFF;
    if (!font)
        return 0;
    if (y <= -font->rowheight)
        return 0;
    rowheight = font->rowheight;
    width = font->fontinfo[num].charwidth;
    start = font->fontinfo[num].startoffset;
    col = start & 0xFF;
    row = start >> 8;
    s1 = (col + 0.5) * draw_msg_sscale;
    t1 = (row + 0.5) * draw_msg_tscale;
    th = (rowheight - 1) * draw_msg_tscale;
    sw = (width - 1) * draw_msg_sscale;
    qglTexEnvf(0x2300, 0x2200, 8448.0f);   /* GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE */
    qglEnable(0x0BC0);                     /* GL_ALPHA_TEST */
    qglEnable(0x0BE2);                     /* GL_BLEND */
    qglBlendFunc(1, 1);                    /* GL_ONE, GL_ONE */
    qglColor4ub(r, g, b, 255);
    if (mtexenabled) {
        qglDisable(0x0DE1);
        GL_SelectTexture(gl_texture0);
        mtexenabled = 0;
    }
    GL_Bind(draw_msg_texture);
    qglBegin(7);                           /* GL_QUADS */
    qglTexCoord2f(s1, t1);
    fy = y;
    fx = x;
    qglVertex2f(fx, fy);
    s2 = sw + s1;
    qglTexCoord2f(s2, t1);
    fx2 = width + x;
    qglVertex2f(fx2, fy);
    t2 = th + t1;
    qglTexCoord2f(s2, t2);
    fy2 = rowheight + y;
    qglVertex2f(fx2, fy2);
    qglTexCoord2f(s1, t2);
    qglVertex2f(fx, fy2);
    qglEnd();
    qglDisable(0x0BE2);
    return width;
}
