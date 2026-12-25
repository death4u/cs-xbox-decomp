/* model_w10.h - model loading of the Xbox engine (GoldSrc model.c / gl_model.c: brush, sprite and studio model
 * loaders, 0x048D60-0x04B4D0), agent w10.  model_t, msurface_t, mnode_t, mleaf_t are GoldSrc's GL layouts (checked
 * against every loader); the Xbox only differs in keeping float minmaxs in nodes/leaves (as w1 found).
 * Candidates for a shared engine header (w1's sv_world_w1.h and w6's sv_game_w6.h use subsets of the same layout). */
#ifndef MODEL_W10_H
#define MODEL_W10_H
#ifdef XREAL_X87
#pragma GCC optimize("excess-precision=standard")
#endif
#include "w10_test_redirect.h"
#include "bspfile.h"
#include "engine_w4.h"

/* the engine's IFileSystem (C++ object, thiscall methods) as model loading calls it */
#ifdef DECOMP_TEST
#define FSW10_THISCALL __attribute__((thiscall))
#else
#define FSW10_THISCALL
#endif
typedef void *FileHandle_t;
typedef struct IFileSystem_s IFileSystem;
typedef struct {
    void *pad0[11];
    FileHandle_t (FSW10_THISCALL *Open)(IFileSystem *fs, const char *name, const char *mode, const char *pathID); /* +2C */
    void (FSW10_THISCALL *Close)(IFileSystem *fs, FileHandle_t file);                                          /* +30 */
    void *pad1[2];
    unsigned (FSW10_THISCALL *Size)(IFileSystem *fs, FileHandle_t file);                                       /* +3C */
    void *pad2[5];
    int (FSW10_THISCALL *Read)(IFileSystem *fs, void *output, int size, FileHandle_t file);                    /* +54 */
    void *pad3[3];
    void *(FSW10_THISCALL *GetReadBuffer)(IFileSystem *fs, FileHandle_t file, int *outBufSize, int failIfNotInCache); /* +64 */
    void (FSW10_THISCALL *ReleaseReadBuffer)(IFileSystem *fs, FileHandle_t file, void *buf);                   /* +68 */
} IFileSystemVtbl_w10;
struct IFileSystem_s { const IFileSystemVtbl_w10 *vtbl; };
#define FS_Open(n, m, p) g_pFileSystem->vtbl->Open(g_pFileSystem, (n), (m), (p))
#define FS_Close(f) g_pFileSystem->vtbl->Close(g_pFileSystem, (f))
#define FS_Size(f) g_pFileSystem->vtbl->Size(g_pFileSystem, (f))
#define FS_Read(b, n, f) g_pFileSystem->vtbl->Read(g_pFileSystem, (b), (n), (f))
#define FS_GetReadBuffer(f, n, c) g_pFileSystem->vtbl->GetReadBuffer(g_pFileSystem, (f), (n), (c))
#define FS_ReleaseReadBuffer(f, b) g_pFileSystem->vtbl->ReleaseReadBuffer(g_pFileSystem, (f), (b))

#define CHECKOFF(T, f, o) _Static_assert(__builtin_offsetof(T, f) == (o), #T "." #f)
typedef int qboolean;
typedef unsigned char byte;

/* ---- BSP file (v30; the Xbox maps carry no miptex pixels) ---- */
#define BSPVERSION 30
#define Q1BSP_VERSION 29
enum { LUMP_ENTITIES, LUMP_PLANES, LUMP_TEXTURES, LUMP_VERTEXES, LUMP_VISIBILITY, LUMP_NODES, LUMP_TEXINFO,
       LUMP_FACES, LUMP_LIGHTING, LUMP_CLIPNODES, LUMP_LEAFS, LUMP_MARKSURFACES, LUMP_EDGES, LUMP_SURFEDGES,
       LUMP_MODELS, HEADER_LUMPS };
typedef struct { int fileofs, filelen; } lump_t;
typedef struct { int version; lump_t lumps[HEADER_LUMPS]; } dheader_t;
typedef struct { float mins[3], maxs[3], origin[3]; int headnode[4]; int visleafs, firstface, numfaces; } dmodel_t; /* 0x40 */
typedef struct { float point[3]; } dvertex_t;
typedef struct { float normal[3]; float dist; int type; } dplane_t;                       /* 0x14 */
typedef struct { int planenum; short children[2]; short mins[3], maxs[3]; unsigned short firstface, numfaces; } dnode_t; /* 0x18 */
typedef struct { float vecs[2][4]; int miptex; int flags; } texinfo_t;                      /* 0x28 */
typedef struct { unsigned short v[2]; } dedge_t;
typedef struct { short planenum, side; int firstedge; short numedges, texinfo; byte styles[4]; int lightofs; } dface_t; /* 0x14 */
typedef struct { int contents, visofs; short mins[3], maxs[3]; unsigned short firstmarksurface, nummarksurfaces;
                 byte ambient_level[4]; } dleaf_t;                                            /* 0x1C */
typedef struct { int nummiptex; int dataofs[4]; } dmiptexlump_t;
typedef struct miptex_s { char name[16]; unsigned width, height; unsigned offsets[4]; } miptex_t; /* 0x28 */
#define TEX_SPECIAL 1

/* ---- in-memory brush model ---- */
typedef struct { float position[3]; } mvertex_t;
typedef struct { unsigned short v[2]; unsigned int cachededgeoffset; } medge_t;            /* 8 */
typedef struct texture_s {
    char name[16];
    unsigned width, height;         /* +10 */
    int gl_texturenum;              /* +18 */
    struct msurface_s *texturechain;/* +1C */
    int anim_total, anim_min, anim_max;   /* +20 */
    struct texture_s *anim_next;    /* +2C */
    struct texture_s *alternate_anims;    /* +30 */
    unsigned offsets[4];            /* +34 */
    byte *pPal;                     /* +44 */
} texture_t;                        /* 0x48, then the palette (Xbox: no pixels) */
typedef struct mtexinfo_s { float vecs[2][4]; float mipadjust; texture_t *texture; int flags; } mtexinfo_t; /* 0x2C */
#define SURF_PLANEBACK 2
#define SURF_DRAWSKY 4
#define SURF_DRAWTURB 0x10
#define SURF_DRAWTILED 0x20
typedef struct msurface_s {
    int visframe;
    mplane_t *plane;                /* +04 */
    int flags;                      /* +08 */
    int firstedge, numedges;        /* +0C, +10 */
    short texturemins[2];           /* +14 */
    short extents[2];               /* +18 */
    int light_s, light_t;           /* +1C */
    void *polys;                    /* +24 */
    struct msurface_s *texturechain;/* +28 */
    mtexinfo_t *texinfo;            /* +2C */
    int dlightframe, dlightbits;    /* +30 */
    int lightmaptexturenum;         /* +38 */
    byte styles[4];                 /* +3C */
    int cached_light[4];            /* +40 */
    qboolean cached_dlight;         /* +50 */
    byte *samples;                  /* +54 (color24) */
    void *pdecals;                  /* +58 */
} msurface_t;
_Static_assert(sizeof(msurface_t) == 0x5C, "msurface_t");
typedef struct mnode_s {
    int contents, visframe;
    float minmaxs[6];
    struct mnode_s *parent;         /* +20 */
    mplane_t *plane;                /* +24 */
    struct mnode_s *children[2];    /* +28 */
    unsigned short firstsurface, numsurfaces;   /* +30 */
} mnode_t;
typedef struct mleaf_s {
    int contents, visframe;
    float minmaxs[6];
    struct mnode_s *parent;         /* +20 */
    byte *compressed_vis;           /* +24 */
    void *efrags;                   /* +28 */
    msurface_t **firstmarksurface;  /* +2C */
    int nummarksurfaces, key;       /* +30 */
    byte ambient_sound_level[4];    /* +38 */
} mleaf_t;
_Static_assert(sizeof(mnode_t) == 0x34 && sizeof(mleaf_t) == 0x3C, "bsp nodes");

typedef enum { mod_brush, mod_sprite, mod_alias, mod_studio } modtype_t;
typedef struct cache_user_s { void *data; } cache_user_t;
typedef struct model_s {
    char name[64];
    int needload;                   /* +40: 0 present, 1 needs load, 2 unreferenced, 3 client */
    modtype_t type;                 /* +44 */
    int numframes, synctype, flags; /* +48 */
    vec3_t mins, maxs;              /* +54, +60 */
    float radius;                   /* +6C */
    int firstmodelsurface, nummodelsurfaces;    /* +70 */
    int numsubmodels; dmodel_t *submodels;      /* +78 */
    int numplanes; mplane_t *planes;            /* +80 */
    int numleafs; mleaf_t *leafs;               /* +88 */
    int numvertexes; mvertex_t *vertexes;       /* +90 */
    int numedges; medge_t *edges;               /* +98 */
    int numnodes; mnode_t *nodes;               /* +A0 */
    int numtexinfo; mtexinfo_t *texinfo;        /* +A8 */
    int numsurfaces; msurface_t *surfaces;      /* +B0 */
    int numsurfedges; int *surfedges;           /* +B8 */
    int numclipnodes; dclipnode_t *clipnodes;   /* +C0 */
    int nummarksurfaces; msurface_t **marksurfaces;   /* +C8 */
    hull_t hulls[4];                /* +D0 (0x28 each) */
    int numtextures; texture_t **textures;      /* +170 */
    byte *visdata;                  /* +178 */
    byte *lightdata;                /* +17C (color24) */
    char *entities;                 /* +180 */
    cache_user_t cache;             /* +184 */
} model_t;
CHECKOFF(model_t, submodels, 0x7C); CHECKOFF(model_t, hulls, 0xD0); CHECKOFF(model_t, numtextures, 0x170);
_Static_assert(sizeof(model_t) == 0x188, "model_t");

#define MAX_KNOWN_MODELS 612
enum { NL_PRESENT, NL_NEEDS_LOADED, NL_UNREFERENCED, NL_CLIENT };
typedef struct { qboolean shouldCRC, firstCRCDone; unsigned initialCRC; } mod_known_info_t;

/* ---- sprites ---- */
#define IDSPRITEHEADER 0x50534449   /* "IDSP" */
#define SPRITE_VERSION 2
enum { SPR_SINGLE, SPR_GROUP };
typedef struct { int ident, version, type, texFormat; float boundingradius; int width, height, numframes;
                 float beamlength; int synctype; } dsprite_t;            /* 0x28, then short palette count + palette */
/* The frames follow a short palette count and a 768-byte palette, so they are only 2-aligned in the file: the file
 * structures are declared packed and read through 1-aligned types (an ARM LDRD / VLDR on them faults on a Vita; the
 * values are the same: p1, round 19, the first device run's crash in Mod_LoadSpriteFrame). */
typedef int __attribute__((aligned(1))) w10_int_u;
typedef float __attribute__((aligned(1))) w10_float_u;
typedef struct __attribute__((packed)) { int origin[2]; int width, height; } dspriteframe_t;    /* then width * height pixels */
typedef struct __attribute__((packed)) { int numframes; } dspritegroup_t;                      /* then the intervals and the frames */
typedef struct { int width, height; float up, down, left, right; int gl_texturenum; } mspriteframe_t;   /* 0x1C */
typedef struct { int numframes; float *intervals; mspriteframe_t *frames[1]; } mspritegroup_t;
typedef struct { int type; mspriteframe_t *frameptr; } mspriteframedesc_t;
typedef struct {
    short type, texFormat;
    int maxwidth, maxheight, numframes;     /* +04 */
    int paloffset;                  /* +10 */
    float beamlength;               /* +14 */
    void *cachespot;                /* +18 */
    mspriteframedesc_t frames[1];   /* +1C, then the palette (short count at frames[numframes]) */
} msprite_t;

/* ---- studio models (only the header fields the loader touches) ---- */
#define IDSTUDIOHEADER 0x54534449   /* "IDST" */
typedef struct {
    int id, version;
    char name[64];                  /* +08 */
    int length;                     /* +48 */
    byte _x4C[0x88 - 0x4C];
    int flags;                      /* +88 */
    byte _x8C[0xB4 - 0x8C];
    int numtextures, textureindex, texturedataindex;   /* +B4 */
    byte _xC0[0xF4 - 0xC0];
} studiohdr_t;                      /* 0xF4 */
typedef struct { char name[64]; int flags, width, height, index; } mstudiotexture_t;   /* 0x50 */
#define STUDIO_NF_FLATSHADE 8       /* -> GL_LoadTexture's mipmap argument */
#define STUDIO_NF_MASKED 0x40
CHECKOFF(studiohdr_t, flags, 0x88); CHECKOFF(studiohdr_t, texturedataindex, 0xBC);
_Static_assert(sizeof(studiohdr_t) == 0xF4, "studiohdr_t");

/* the Xbox memory blocks (zone replacement): malloc'ed, 16-byte header, kept on lists */
typedef struct memblock_s { int size; cache_user_t *user; struct memblock_s *next, *prev; } memblock_t;
typedef struct { memblock_t *head, *tail; } memlist_t;

/* ---- wad caches (only what model loading touches) ---- */
typedef struct cachewad_s {
    char *name;
    void *cache;
    int cacheCount, cacheMax;
    void *lumps;
    int lumpCount;
    int cacheExtra;                 /* +18 */
    void (*pfnCacheCallback)(struct cachewad_s *wad, byte *data);   /* +1C */
    int numpaths;
    char **basedirs;
    int *lumppathindices;
} cachewad_t;

/* ---- globals of the original ---- */
GLOBAL(int, ad_inited);                     /* 551988 */
GLOBAL(int, g_ExportPrecacheList[]);         /* 553E78 (c21's name; here the object XPR_FindTexture searches) */
GLOBAL(float, r_wadtextures_value);         /* 3773B8: r_wadtextures.value */
GLOBAL(int, numgltextures);                 /* 723268 */
GLOBAL(int, xpr_numtextures);               /* 377788: textures taken from the .xpr */
GLOBAL(int, r_skytexture_loaded);           /* 551D6C: set when a "sky" texture is in the map */
GLOBAL(int, gl_filter_min);                 /* 377784 */
GLOBAL(int, ad_enabled);                    /* 55198C */
GLOBAL(cachewad_t, ad_wad);                 /* 723240 */
GLOBAL(char **, com_argv);                  /* 7482E4 */
GLOBAL(memlist_t, mem_cachelist);           /* 55232C: blocks of the model cache */
GLOBAL(byte *, pspritepal);                 /* 723220: palette of the sprite being loaded */
GLOBAL(int, gSpriteTextureFormat);          /* 43A8E8 */
GLOBAL(int, gSpriteMipMap);                 /* 371930 */
GLOBAL(int, gl_texture_filter);             /* 3729B4: last argument of every GL_LoadTexture call */
GLOBAL(model_t *, loadmodel);               /* 723224 */
GLOBAL(char, loadname[32]);                 /* 723200 */
GLOBAL(byte *, mod_base);                   /* 723264 */
GLOBAL(model_t, mod_known[MAX_KNOWN_MODELS]);   /* 6E88E0 */
GLOBAL(int, mod_numknown);                  /* 551984 */
GLOBAL(mod_known_info_t, mod_known_info[MAX_KNOWN_MODELS]);   /* 438C38 */
GLOBAL(char *, wadpath);                    /* 551980 */
GLOBAL(char, eng_com_token[1024]);              /* 747DC0 */
GLOBAL(texture_t *, r_notexture_mip);       /* 6E7FC0 */
GLOBAL(IFileSystem *, g_pFileSystem);       /* 438C28 */

/* ---- original functions called (test build: tests/w10_thunks.py or src/test/globals_w10.ld) ---- */
void Sys_Error(const char *fmt, ...);                       /* 0AC090 */
void *Hunk_Alloc(int size);                                 /* 0C8EE0 (eax = size) */
void *Hunk_TempAlloc(int size);                             /* 0C8FA0 */
void *Cache_Check(cache_user_t *c);                         /* 0C9080 */
void Q_memcpy(void *dest, const void *src, int count);      /* 03DAA0 (eax, ecx, edx) */
#ifndef DECOMP_TEST
#define COM_Parse eng_COM_Parse   /* 03EF80 is the engine's (common_w20.c: eng_com_token); plain COM_Parse is the game DLL's (149F10, com_token 537B40) */
#endif
char *COM_Parse(char *data);                                /* 03EF80 (eax = data) */
char *X_StrDup(const char *s);                              /* 0C91D0 (eax = s) */
void COM_FileBase(const char *in, char *out);               /* 03EED0 (edi = in, ebx = out) */
void CRC32_ProcessBuffer(unsigned *crc, const void *p, int len);   /* 040F20 */
void GL_SubdivideSurface(msurface_t *fa);                   /* 057480 */
double Sys_FloatTime(void);                                 /* 0AC240 */
int XPR_FindTexture(void *bundle, const char *name);        /* 0C4C20 (edi = bundle; pops its argument) */
int GL_LoadXboxTexture(const char *name, int a, int textureType, int texnum, int xprnum);   /* 0725E0 */
void DT_LoadDetailTexture(const char *name, int texnum);    /* 014040: detail texture of a world texture */
void TEX_InitFromWad(const char *path);                     /* 0AFD60 (ecx = path) */
void TEX_AddAnimatingTextures(void);                        /* 0B02F0 */
int TEX_LoadLump(const char *name, byte *dest);             /* 0B0130 (ecx = name) */
void TEX_CleanupWadInfo(void);                              /* 0B00C0 */
int Draw_CacheIndex(cachewad_t *wad, const char *name);     /* 043CF0 (eax = wad) */
void *Draw_CacheGet(cachewad_t *wad, int index);            /* 043790 (ecx = index) */
int COM_CheckParm(const char *parm);                        /* 03F160 (edi = parm) */
int COM_FileSize(const char *filename);                     /* 03F500 */
void Con_Printf(const char *fmt, ...);                      /* 040790 */
void Draw_CacheWadInit(const char *name, int cacheMax, cachewad_t *wad);   /* 042DC0 (edi = name) */
void Draw_MiptexTexture(cachewad_t *wad, byte *data);       /* 048BD0 */
void X_AddBlockToListTail(memblock_t *block, memlist_t *list);   /* 0C86F0 (esi = block, edi = list) */
void Cache_MakeRoom(int size);                              /* 0C89E0: frees cache blocks until size fits */
void Q_memset(void *dest, int fill, int count);             /* 03DA50 (edx, eax, ecx) */
int Q_strncasecmp(const char *s1, const char *s2, int n);   /* 03DC30 (ecx, edx, eax = n) */
void R_StudioSetupViewModel(studiohdr_t *phdr);             /* 1948C0: GPU set-up of v_ models (renderer) */
int GL_LoadTexture(const char *identifier, int textureType, int width, int height, byte *data, int mipmap, int iType,
                   byte *pPal, int filter);                 /* 048880 */
void GL_UnloadTexture(const char *identifier);              /* 048740 (eax = identifier) */
int sprintf(char *buf, const char *fmt, ...);
char *strcpy(char *dst, const char *src);
int snprintf(char *buf, size_t n, const char *fmt, ...);
int strnicmp(const char *a, const char *b, size_t n);
double floor(double), ceil(double), sqrt(double);
#ifdef XREAL_X87
static inline xreal Mod_sqrt(xreal x) { xreal r; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }
#else
#define Mod_sqrt sqrt
#endif

/* ---- this module ---- */
void *Mod_Extradata(model_t *mod);
mleaf_t *Mod_PointInLeaf(const float *p, model_t *model);
void Mod_ClearAll(void);
model_t *Mod_FindName(const char *name, int trackCRC);
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);
void Mod_LoadBrushModel(model_t *mod, void *buffer);
void Mod_LoadSpriteModel(model_t *mod, void *buffer);
void Mod_AdInit(void);
int R_StudioBodyVariations(model_t *mod);
int ModelFrames2(model_t *mod);
void Mod_LoadStudioModel(model_t *mod, void *buffer);
void *Mod_LoadSpriteFrame(void *pin, mspriteframe_t **ppframe, int framenum);
void *Mod_LoadSpriteGroup(void *pin, mspriteframe_t **ppframe, int framenum);
void Mod_UnloadSpriteTextures(model_t *mod);
void Mod_LoadTextures(lump_t *l);
void Mod_LoadEntities(lump_t *l);
void Mod_LoadVertexes(lump_t *l);
void Mod_LoadSubmodels(lump_t *l);
void Mod_LoadEdges(lump_t *l);
void Mod_LoadTexinfo(lump_t *l);
void CalcSurfaceExtents(msurface_t *s);
void Mod_LoadFaces(lump_t *l);
void Mod_SetParent(mnode_t *node, mnode_t *parent);
void Mod_LoadNodes(lump_t *l);
void Mod_LoadLeafs(lump_t *l);
void Mod_LoadClipnodes(lump_t *l);
void Mod_MakeHull0(void);
void Mod_LoadMarksurfaces(lump_t *l);
void Mod_LoadSurfedges(lump_t *l);
void Mod_LoadPlanes(lump_t *l);
float RadiusFromBounds(const float *mins, const float *maxs);
#endif
