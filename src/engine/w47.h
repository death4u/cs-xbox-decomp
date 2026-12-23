/* w47.h - agent w47: continues w40 on the 0x03B000-0x047000 engine range (console.c, draw/wad, leftovers) and
 * 0x012000-0x024000 / 0x058000-0x066000.  Builds on w40's header chain (w38 / w34 / w32 ...). */
#ifndef W47_H
#define W47_H
#include "common_w40.h"
#include "w47_test_redirect.h"   /* last: w47's own redirects */

typedef unsigned short w47_wchar16;

/* console.c (Xbox): 201 text lines of 78 chars at con_lines (744060; Con_Init clears 200 of them), shown 10 at a
 * time while the console (key_menuactive) is up; one input line; the notify lines of Con_NPrintf */
#define W47_CON_LINE(i) ((char *)con_lines + (i) * 78)
typedef struct { char text[80]; float expire; float color[3]; } w47_con_notify_t;   /* 0x60 */
typedef struct { int index; float time_to_live; float color[3]; } w47_con_nprint_t;   /* con_nprint_t */
typedef void (*w47_nprintfhook_t)(int *idx, const char **fmt);
typedef void (*w47_nxprintfhook_t)(w47_con_nprint_t **info, const char **fmt);
GLOBAL(char, con_debuglog_buf[1024]);       /* 4345E0: Con_DebugLog's text */
GLOBAL(int, sv_redirected);                 /* 6391A4: rcon output redirect (RD_NONE ...) */
GLOBAL(char, outputbuf[1400]);              /* 637C20: the redirected output */
GLOBAL(int, con_debuglog);                  /* 551900: -condebug (never set on the Xbox) */
GLOBAL(int, con_safeprinting);              /* 551908: set while Con_SafePrintfEngine prints */
GLOBAL(int, con_wrapped);                   /* 551914: con_current has wrapped around once */
GLOBAL(int, key_menuactive);                /* 551910: the console is up (w44's name) */
GLOBAL(char, con_input[100]);               /* 743FE0: the console input line */
GLOBAL(signed char, con_inputlen);          /* 551920 */
GLOBAL(w47_con_notify_t, con_notify[32]);   /* 4339D8 */
GLOBAL(float, con_nprint_color[3]);         /* 372168: Con_NPrintf's colour (1 1 1) */
GLOBAL(w47_nprintfhook_t, g_pfnConNPrintfHook);    /* 378568 (the no-op 1141E0) */
GLOBAL(w47_nxprintfhook_t, g_pfnConNXPrintfHook);  /* 37856C (the no-op 1141E0) */

void Con_Printf(const char *fmt, ...);
void Con_SafePrintf(const char *fmt, ...);                 /* 0AC190 (the debug output) */
void SV_FlushRedirect(void);                               /* 09B570 */
void Cbuf_AddText(const char *text);                       /* 03B970 (edi = text) */
const w47_wchar16 *UI_Localize(const char *text);          /* 0BB6A0 (ebx = text) */
float XFont_DrawText(const w47_wchar16 *text, int flags, float x, float y, int r, int g, int b, int a, int width, int bShadow);
                                                           /* 0BCBC0 (edi = text, ebx = flags) */
int _open(const char *name, int oflag, int pmode);         /* 23743F (CRT) */
int _write(int fd, const void *buf, unsigned int n);       /* 233D08 (CRT) */
int _close(int fd);                                        /* 233E34 (CRT) */
#define W47_O_WRONLY 0x0001                                /* the MSVC CRT's flags */
#define W47_O_APPEND 0x0008
#define W47_O_CREAT  0x0100
void Con_DebugLog(const char *file, const char *fmt, ...);
void Con_AddLine(const char *text);
void Con_ConsoleUp_f(void);
void Con_ConsoleDown_f(void);
void Con_ConsoleExecute_f(void);

/* draw.c: wad caches and decals (w20 / w26 / w34 types) */
typedef struct { char name[16]; } w47_decalname_t;
GLOBAL(w47_decalname_t, decal_names[256]);  /* 742FC0 */
GLOBAL(float, violence_hblood_value);       /* 3796D4: violence_hblood.value */
#define W47_PLAYERINFO_SIZE 0x24C
GLOBAL(byte, cl_playerinfo[]);              /* 7791F0: player_info_t (cl_w21.h): name +104, customdata +194 */
typedef struct w47_customization_s {        /* customization_t (Xbox) */
    int bInUse;                             /* +00 */
    byte resource[0x88];                    /* +04: resource_t, nDownloadSize at +48 */
    int bTranslated;                        /* +8C */
    int nUserData1, nUserData2;             /* +90 */
    void *pInfo;                            /* +98: the decal's cache wad */
    void *pBuffer;                          /* +9C */
    struct w47_customization_s *pNext;      /* +A0 */
} w47_customization_t;
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */
void Draw_CacheWadInitFromFile(void *fp, int len, const char *name, int cacheMax, w20_cachewad_t *wad);
                                                           /* 042C50 (edx = len, ecx = cacheMax) */
void Draw_AllocateCacheSpace(w20_cachewad_t *wad, int cacheMax, int tempWad);   /* 042BF0 (ebx = wad, eax = cacheMax) */
void W_CleanupName(const char *in, char *out);             /* 0B6860 (in on the stack, eax = out) */
char *X_StrDup(const char *s);                             /* 0C91D0 (eax = s) */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax, ecx, edx) */
int Draw_CacheIndex(w20_cachewad_t *wad, const char *name);   /* 043CF0 (eax = wad) */
void *Draw_CacheGet(w20_cachewad_t *wad, int index);          /* 043790 (ecx = index) */
void *Draw_CustomCacheGet(w20_cachewad_t *wad, void *raw, int rawsize, int index);   /* 0438C0 (ecx = index) */
void Draw_FreeWad(w20_cachewad_t *wad);                       /* 043050 (esi = wad) */
void Draw_MiptexTexture(w20_cachewad_t *wad, byte *data);     /* 048BD0 */
int Draw_CacheReload(w20_cachewad_t *wad, w34_lumpinfo_t *pLump, w20_FileHandle_t hFile, w34_cachepic_t *pic, const char *name);
                                                              /* 043970 (ebx = pLump) */
void COM_FileBase(const char *in, char *out);                 /* 03EED0 (edi = in, ebx = out) */
int Q_atoi(const char *str);                                  /* 03DC80 (edx) */
void X_AddBlockToListTail(xblock_t *block, xblocklist_t *list);   /* 0C86F0 (esi, edi) */
void *Cache_Check(void *c);                                   /* 0C9080 */
void Cache_MakeRoom(int size);                                /* 0C89E0 */
GLOBAL(int, gfCustomBuild);                 /* 55192C: building a player's custom decal */
GLOBAL(char, szCustName[16]);               /* 743FC0 */
int Draw_ValidateCustomLogo(w20_cachewad_t *wad, byte *data, w34_lumpinfo_t *lump);
int Draw_CacheLoadFromCustom(const char *clean, w20_cachewad_t *wad, void *raw, w34_cachepic_t *pic);
int Draw_CustomCacheWadInit(int cacheMax, w20_cachewad_t *wad, void *raw, int nFileSize);
int Draw_CacheByIndex(w20_cachewad_t *wad, int nIndex, int playernum);
int CustomDecal_Init(w20_cachewad_t *wad, void *raw, int nFileSize, int playernum);

/* sprites and client effects (r_sprite / r_efx; w25's cl_entity_t: offsets here) */
#define W47_ENT_SIZE        0x74C
#define W47_ENT_RENDERMODE  0x226   /* curstate.rendermode (unaligned) */
#define W47_ENT_RENDERCOLOR 0x25A   /* curstate.rendercolor r, g, b */
#define W47_ENT_ORIGIN      0x6C0
#define W47_ENT_ATTACHMENT  0x6D8   /* vec3_t attachment[4] */
typedef struct { int type; void *frameptr; } w47_spriteframedesc_t;
typedef struct { int ident, version, type, numframes; int pad[3]; w47_spriteframedesc_t frames[1]; } w47_msprite_t;   /* numframes +0C, frames +1C */
typedef struct { int r, g, b; } w47_colorVec;
typedef byte *(*w47_tentallocfn_t)(float *org, void *model);
typedef byte *(*w47_allocdlightfn_t)(int key);
typedef void (*w47_explodefn_t)(byte *pTemp, float scale, int flags);
typedef void (*w47_vecfn_t)(float *pos);
GLOBAL(byte *, cl_entities);                       /* 551890 */
GLOBAL(w47_tentallocfn_t, efx_CL_TempEntAlloc);    /* 371550 */
GLOBAL(w47_tentallocfn_t, efx_CL_TempEntAllocHigh);   /* 371558 */
GLOBAL(w47_allocdlightfn_t, efx_CL_AllocDlight);   /* 371548 */
GLOBAL(w47_explodefn_t, efx_R_Sprite_Explode);     /* 3714DC */
GLOBAL(w47_vecfn_t, efx_R_FlickerParticles);       /* 37147C */
GLOBAL(void *, cl_sfx_r_exp1);                     /* 74868C */
GLOBAL(void *, cl_sfx_r_exp2);                     /* 748708 */
GLOBAL(void *, cl_sfx_r_exp3);                     /* 7486AC */
byte *R_DefaultSprite(float *pos, int spriteIndex, float framerate);   /* 037A50 */
int RandomLong(int lLow, int lHigh);                                  /* 07AB40 */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */

/* customizations and the server PVS */
void R_DecalRemoveAll(int textureIndex);                   /* 053160 (esi) */
void Cache_Free(void *c);                                  /* 0C9020 (eax) */

/* gl_draw.c leftovers */
typedef struct { short startoffset, charwidth; } w47_charinfo_t;
typedef struct { int width, height, rowcount, rowheight; w47_charinfo_t fontinfo[256]; } w47_qfont_t;   /* qfont_t head */
#ifdef DECOMP_TEST
#define W47_QGLAPI __attribute__((stdcall))   /* the GL entry points pop their arguments (qgl_w22.h) */
#else
#define W47_QGLAPI
#endif
typedef void (W47_QGLAPI *w47_selecttexfn_t)(int target);
GLOBAL(w47_qfont_t *, draw_fonts[4]);       /* 741EE0 */
GLOBAL(float, draw_color[3]);               /* 372A08 */
GLOBAL(int, gl_mtexable);                   /* 37778C */
GLOBAL(int, gl_texture0);                   /* 377790: TEXTURE0_SGIS */
GLOBAL(int, oldtarget);                     /* 3729B8 */
GLOBAL(int, cnttextures[2]);                /* 372A28 */
GLOBAL(int, currenttexture);                /* 372A24 */
GLOBAL(w47_selecttexfn_t, qglSelectTextureSGIS);   /* 5519AC */
GLOBAL(int, gl_texturememory);              /* 741F3C */
GLOBAL(w8_cvar_t, gl_nobind);               /* 372948 */
GLOBAL(w8_cvar_t, gl_max_size);             /* 37295C */
GLOBAL(w8_cvar_t, gl_round_down);           /* 372970 */
GLOBAL(w8_cvar_t, gl_picmip);               /* 372984 */
GLOBAL(w8_cvar_t, gl_palette_tex);          /* 372998 */
GLOBAL(int, xpr_numtextures);               /* 377788 (w10's name; Draw_Init uses it as the next texture number) */
GLOBAL(int, r_filterTexture);               /* 741F24 */
GLOBAL(int, draw_741F28);                   /* 741F28, 741F18, 741F1C: set by Draw_Init only */
GLOBAL(int, draw_741F18);
GLOBAL(void *, draw_741F1C);
void Cmd_AddCommand(const char *name, void (*fn)(void));   /* 03C760 */
void Cvar_RegisterVariable(w8_cvar_t *var);                /* 0422A0 */
int FileSystem_SetGameDirectory(const char *basedir, const char *game);   /* 046770 (edi, esi) */
void GL_ResetPaletteSlots(void);                           /* 0487B0 */
void Draw_UpdateConColor(void);                            /* 046F40 */
void Draw_TextureMode_f(void);
void Draw_CacheWadInit(const char *name, int cacheMax, w20_cachewad_t *wad);
void Draw_Texels_f(void);

void *Mem_ZeroMalloc(int size);                            /* 0C9170 (eax = size) */
int HPAK_GetDataPointer(const char *pakname, w34_resource_t *pResource, byte **pbuffer, int *bufsize);   /* 0590B0 */
int CustomDecal_Validate(void *raw, int nFileSize);

int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax) */
typedef void (W47_QGLAPI *w47_colortablefn_t)(int target, int internalformat, int width, int format, int type, const void *data);
GLOBAL(w47_colortablefn_t, qglColorTableEXT);   /* 6A88D8 (extension) */
typedef struct { const char *name; int minimize, maximize; } w47_glmode_t;
GLOBAL(w47_glmode_t, gl_texturemodes[6]);   /* 3729C0: GL_NEAREST ... GL_LINEAR_MIPMAP_LINEAR */
GLOBAL(int, gl_texture_filter_min);         /* 3729B0 */
GLOBAL(int, gl_texture_filter);             /* 3729B4: the mag filter */
GLOBAL(int, numgltextures);                 /* 723268 */
GLOBAL(byte, gltextures[]);                 /* 723280: gltexture_t, 0x54 each (texnum +0, mipmap +10) */
GLOBAL(int, gl_defaulttexnum);              /* 741F30 */
GLOBAL(int, gl_currentpalette);             /* 372A20 */
GLOBAL(byte, gl_paletteslots[]);            /* 741F40: 12 bytes each, the palette at +8 */
GLOBAL(float, gl_nobind_value);             /* 372954 */
GLOBAL(char *, g_pszEmptyString);           /* 3720A8 */

void GL_Bind(int texnum);                                  /* 046900 (ecx) */
void GL_SelectTexture(int target);
GLOBAL(int, mtexenabled);                   /* 377630 */
GLOBAL(float, draw_msg_sscale);             /* 741EC0, 741ED8: the message font's texture scales (only read) */
GLOBAL(float, draw_msg_tscale);
GLOBAL(int, draw_msg_texture);              /* 742FA8 (only read) */

GLOBAL(vec3_t, vright);                     /* 6E7AC0 */
GLOBAL(vec3_t, modelorg);                   /* 6E8000 */
GLOBAL(byte *, r_currententity);            /* 6E7FA4 (cl_entity_t *) */
#define W47_ENT_ANGLES 0x6CC
void AngleVectors(const float *angles, float *forward, float *right, float *up);   /* 067330 */
#endif
