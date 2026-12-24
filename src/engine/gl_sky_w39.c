/* gl_sky_w39.c - the sky box textures (GoldSrc R_LoadSkys), agent w39 */
#define W39_DEFINES_R_LoadSkys
#include "r_w39.h"

/* 057E50: R_LoadSkys: the six sides of skyname from the map's .xpr ("skies/<name><side>.tga", GL_LoadXboxTexture's
 * texture slots inlined), else from gfx/env/<name><side>.tga through LoadTGA (256 x 256 RGBA into textures
 * SKY_TEX + side), falling back to "desert" when the first side is missing.  Without r_skytexture_loaded (no sky
 * texture in the map) the TGA textures are deleted instead. */
void R_LoadSkys(void)
{
    char name[64];
    int i, r, texnum, loaded = 0;
    byte *buf;

    if (!r_skytexture_loaded) {
        for (i = 0; i < 6; i++) {
            unsigned t = SKY_TEX + i;
            qglDeleteTextures(1, &t);
        }
        return;
    }
    for (i = 0; i < 6; i++) {
        Q_snprintf(name, sizeof(name), "skies/%s%s.tga", skyname, skysuf[i]);
        r = GL_LoadXboxTexture(name, 0, 3, numgltextures, xpr_numtextures);
        if (r != -1) {
            numgltextures++;
            xpr_numtextures++;
            if (numgltextures >= 1500) {
                numgltextures--;
                r = -1;
            }
        }
        skytexnums[i] = r;
        if (r == -1) {
            if (!loadscreen_off) {
                if (loadscreen_count < 0)
                    loadscreen_count = 0;
                loadscreen_count++;
                if (loadscreen_count > loadscreen_max)
                    loadscreen_max = loadscreen_count;
                LoadScreen_Progress(name, loadscreen_count, 0x3F800000);   /* the bits of 1.0f: kept as an int (g_iLoadBarParam) */
            }
        } else {
            if (!loadscreen_off) {
                if (loadscreen_count < 0)
                    loadscreen_count = 0;
                loadscreen_count++;
                if (loadscreen_count > loadscreen_max)
                    loadscreen_max = loadscreen_count;
                LoadScreen_Progress(name, loadscreen_count, 0);
            }
            qglTexParameterf(GL_TEXTURE_2D, 0x2802, 10496.0f);     /* GL_TEXTURE_WRAP_S, GL_CLAMP */
            qglTexParameterf(GL_TEXTURE_2D, 0x2803, 10496.0f);
        }
    }
    if (skytexnums[0] == -1) {
        if (qglColorTableEXT && gl_palette_tex_value != 0)
            GL_ResetReservedPaletteSlots();
        buf = malloc(256 * 256 * 4);
        for (i = 0; i < 6; i++) {
            Q_snprintf(name, sizeof(name), "gfx/env/%s%s.bmp", skyname, skysuf[i]);   /* (overwritten) */
            Q_snprintf(name, sizeof(name), "gfx/env/%s%s.tga", skyname, skysuf[i]);
            strcpy(gl_lasttexturename, name);
            if (!LoadTGA(name, buf, 256 * 256 * 4, 0, 0)) {
                Con_Printf("R_LoadSkys: Couldn't load %s\n", name);
                if (i == 0 && strcmp(skyname, "desert")) {
                    strcpy(skyname, "desert");
                    i = -1;                 /* start again with the desert sky */
                }
                continue;
            }
            texnum = SKY_TEX + i;
            GL_Bind_inline(texnum);
            qglTexImage2D(GL_TEXTURE_2D, 0, 3, 256, 256, 0, 0x1908, 0x1401, buf);   /* GL_RGBA, GL_UNSIGNED_BYTE */
            skytexnums[i] = texnum;
            qglTexParameterf(GL_TEXTURE_2D, 0x2801, 9729.0f);  /* GL_TEXTURE_MIN_FILTER, GL_LINEAR */
            qglTexParameterf(GL_TEXTURE_2D, 0x2800, 9729.0f);
            if (!loaded)
                loaded = 1;
        }
        free(buf);
    }
    r_skytexture_loaded = 0;
}
