/* gl_vid2_w39.c - GL extensions and the hardware config (GoldSrc gl_vidnt.c), agent w39 */
#define W39_DEFINES_CheckMultiTextureExtensions
#define W39_DEFINES_CheckATINPatchExtensions
#define W39_DEFINES_GL_Config
#include "r_w39.h"

/* 056340: CheckMultiTextureExtensions: ARB or SGIS multitexture entry points (the Xbox GL layer reports
 * GL_ARB_multitexture), then texture unit 0 */
void CheckMultiTextureExtensions(void)
{
    if (strstr(gl_extensions, "GL_ARB_multitexture ")) {
        Con_Printf("ARB Multitexture extensions found.\n");
        qglMTexCoord2fSGIS = (qglMTexCoord2fSGIS_t)qwglGetProcAddress("glMultiTexCoord2fARB");
        qglSelectTextureSGIS = (qglSelectTextureSGIS_t)qwglGetProcAddress("glActiveTextureARB");
        gl_texture0 = 0x84C0;               /* GL_TEXTURE0_ARB */
        gl_texture1 = 0x84C1;
    } else if (strstr(gl_extensions, "GL_SGIS_multitexture ")) {
        Con_Printf("Multitexture extensions found.\n");
        qglMTexCoord2fSGIS = (qglMTexCoord2fSGIS_t)qwglGetProcAddress("glMTexCoord2fSGIS");
        qglSelectTextureSGIS = (qglSelectTextureSGIS_t)qwglGetProcAddress("glSelectTextureSGIS");
        gl_texture0 = 0x835E;
        gl_texture1 = 0x835F;
    } else {
        Con_Printf("NO Multitexture extensions found.\n");
        return;
    }
    oldtarget = gl_texture0;
    gl_mtexable = 1;
    GL_SelectTexture(gl_texture0);
}

/* 056420: CheckATINPatchExtensions: ATI N-patches (truform) */
void CheckATINPatchExtensions(void)
{
    if (!strstr(gl_extensions, "GL_ATI_pn_triangles")) {
        g_bATINPatch = 0;
        return;
    }
    qglPNTrianglesiATI = qwglGetProcAddress("glPNTrianglesiATI");
    g_bATINPatch = qglPNTrianglesiATI != 0;
    if (g_bATINPatch)
        Con_Printf("ATI N-Patch Extensions found\n");
}

/* 056480: GL_Config: execs hw/d3d.cfg or hw/opengl.cfg, then the config of the card the vendor / renderer strings
 * name (gl_hwtype) */
void GL_Config(void)
{
    char renderer[256];
    const char *src = gl_renderer;
    char *dst = renderer;
    const char *cfg;
    int count = 255;

    Cbuf_InsertText(vid_d3d_value != 0 ? "exec hw/d3d.cfg\n" : "exec hw/opengl.cfg\n");
    if (*src) {
        do {
            if (count-- == 0)
                break;
            *dst++ = *src++;
        } while (*src);
        if (count > 0)
            *dst = 0;
    } else {
        *dst = 0;
    }
    renderer[255] = 0;
    strlwr(renderer);
    if (strstr(gl_vendor, "3Dfx")) {
        gl_hwtype = 1;
        if (strstr(gl_renderer, "Voodoo(tm)"))
            cfg = "exec hw/3DfxVoodoo1.cfg\n";
        else if (strstr(gl_renderer, "Voodoo^2"))
            cfg = "exec hw/3DfxVoodoo2.cfg\n";
        else
            cfg = "exec hw/3Dfx.cfg\n";
    } else if (strstr(gl_vendor, "NVIDIA")) {
        if (strstr(gl_renderer, "RIVA 128")) {
            gl_hwtype = 2;
            cfg = "exec hw/riva128.cfg\n";
        } else if (strstr(gl_renderer, "TNT")) {
            goto tnt;
        } else if (strstr(gl_renderer, "Quadro") || strstr(gl_renderer, "GeForce")) {
            gl_hwtype = 11;
            cfg = "exec hw/geforce.cfg\n";
        } else {
            return;
        }
    } else if (strstr(renderer, "riva tnt") || strstr(renderer, "velocity 4400")) {
tnt:
        gl_hwtype = 10;
        cfg = "exec hw/rivaTNT.cfg\n";
    } else if (strstr(gl_vendor, "PCX2")) {
        Cbuf_InsertText("exec hw/PowerVRPCX2.cfg\n");
        gl_hwtype = 3;
        return;
    } else if (strstr(gl_vendor, "PowerVR")) {
        Cbuf_InsertText("exec hw/PowerVRSG.cfg\n");
        gl_hwtype = 4;
        return;
    } else if (strstr(gl_vendor, "V2200")) {
        Cbuf_InsertText("exec hw/V2200.cfg\n");
        gl_hwtype = 5;
        return;
    } else if (strstr(gl_vendor, "3Dlabs")) {
        Cbuf_InsertText("exec hw/3Dlabs.cfg\n");
        gl_hwtype = 6;
        return;
    } else if (strstr(gl_vendor, "Matrox")) {
        gl_hwtype = 0;
        cfg = "exec hw/matrox.cfg\n";
    } else if (strstr(gl_vendor, "ATI") && (strstr(gl_renderer, "Rage") || strstr(gl_renderer, "RAGE"))
               && strstr(gl_renderer, "128")) {
        gl_hwtype = 0;
        cfg = "exec hw/ATIRage128.cfg\n";
    } else {
        gl_hwtype = 0;
        if (strstr(gl_renderer, "Matrox") && strstr(gl_renderer, "G200"))
            cfg = "exec hw/G200d3d.cfg\n";
        else if (strstr(gl_renderer, "ATI") && (strstr(gl_renderer, "Rage") || strstr(gl_renderer, "RAGE"))
                 && strstr(gl_renderer, "128"))
            cfg = "exec hw/ATIRage128d3d.cfg\n";
        else if (strstr(gl_vendor, "NVIDIA"))
            cfg = "exec hw/nvidiad3d.cfg\n";
        else
            return;
    }
    Cbuf_InsertText(cfg);
}
