/* detail_load_w50.c - DetailTexture.cpp, loading (agent w50): the default detail texture, the map's detail list
 * (d:\shared\<map>_detail.txt), and NewWater.cpp's bump map loader and the detail textures of the world textures */
#define W46_DEFINES_Water_LoadBumpMap
#include "xgl_w49.h"
#include "sxwad_w9.h"
#include "detail_w50.h"
#include "stl_w12.h"
GLOBAL(unsigned char, dt_defaultCreated);     /* 5BD960 */
#ifdef DECOMP_TEST
#define XGBytesPerPixelFromFormat c2o_XGBytesPerPixelFromFormat
#endif
int XGBytesPerPixelFromFormat(int format);          /* 2D0C85 (stdcall) */
void Sys_Error(const char *fmt, ...);
#define D3DFMT_A8R8G8B8 6
#define E_OUTOFMEMORY ((int)0x8007000E)

/* 0136A0: DetailTexture_CreateDefault - once: a 32 x 32 mid-grey detail texture (modulate 2x with grey = no change)
 * for the world textures whose detail texture is missing; D3DDevice_CreateTexture inline */
void DetailTexture_CreateDefault(void)
{
    DWORD format, size, bytes, pitch, a5, a6, a7;
    w49_D3DTexture *tex;
    unsigned char *data, *p;
    void *bits;
    int bpp, x, y;
    if (dt_defaultCreated) return;
    dt_defaultCreated = 1;
    bytes = D3D_EncodeTextureFormat(32, 32, 1, 1, D3DFMT_A8R8G8B8, 0, 0, 0, &format, &size);
    tex = XMemAlloc(sizeof(w49_D3DTexture), XALLOC_D3D_HEADER);
    if (tex) {
        bits = XMemAlloc(bytes, XALLOC_D3D_TEXTURE);
        if (!bits) {
            XMemFree(tex, XALLOC_D3D_HEADER_FREE);
            tex = 0;
        } else {
            tex->Data = (DWORD)bits & 0x0FFFFFFF;
            tex->Common = W49_D3DCOMMON_TEXTURE;
            tex->Format = format;
            tex->Size = size;
            tex->Lock = 0;
        }
    }
    g_defaultDetailTexture = tex;
    if ((tex ? 0 : E_OUTOFMEMORY) < 0) Sys_Error("Create texture failed\n");
    TexMem_TrackAll(g_defaultDetailTexture, "\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\DetailTexture.cpp", 0xDD);
    tex = g_defaultDetailTexture;
    D3DResource_BlockUntilNotBusy(tex);
    D3DTexture_GetLevelData(tex, 0, 0, &bits, &pitch, &a5, &a6, &a7);
    bpp = XGBytesPerPixelFromFormat(D3DFMT_A8R8G8B8);
    data = bits;
    for (y = 32; y; y--) {
        p = data;
        for (x = 32; x; x--) {
            *(DWORD *)p = 0xFF808080;
            p += bpp;
        }
        data += pitch;
    }
}

/* the detail list: entries (detailtex_t *) in a vector */
typedef struct { void *alval; detailtex_t **first, **last, **end; } dtvec;
GLOBAL(dtvec, g_detailTextures);              /* 552F68 */
GLOBAL(const char, dt_whitespace[4]);         /* 371168: "\r\n\t " */
GLOBAL(const char, dt_tokenChars[8]);         /* 37116C: "_.-/{~!+" (besides letters and digits) */
void Con_Printf(const char *fmt, ...);
double atof(const char *s);
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);   /* 1814C0 (stack, stack, ecx, eax) */
enum { DTTOK_START, DTTOK_SPACE, DTTOK_COMMENT, DTTOK_WORD, DTTOK_DONE = 5, DTTOK_EMPTY = 5 + 1, DTTOK_EOF };

/* 0137D0: DT_GetToken - the next word of the detail list into out (whitespace and // comments skipped; 0xFF ends the
 * file).  *status = 7 at the end, 6 for a character that cannot start a word (else left as it was); FALSE then. */
int DT_GetToken(const char **pp, int *status, msvc_string *out)
{
    const unsigned char *s = (const unsigned char *)*pp, *e = s;
    msvc_string tmp;
    int state = DTTOK_START, i;
    while (state != DTTOK_DONE) {
        switch (state) {
        case DTTOK_START:
            e = s = (const unsigned char *)*pp;
            state = DTTOK_SPACE;
            break;
        case DTTOK_SPACE:
            for (;;) {
                for (i = 0; i < 4; i++)
                    if (*s == (unsigned char)dt_whitespace[i]) break;
                if (i == 4) break;
                s++;
            }
            if (*s == 0xFF) {
                *status = DTTOK_EOF;
                state = DTTOK_DONE;
            } else
                state = DTTOK_COMMENT;
            e = s;
            break;
        case DTTOK_COMMENT:
            if (s[0] == '/' && s[1] == '/') {
                s += 2;
                while (*s != '\r' && *s != '\n' && *s != 0xFF) s++;
                state = DTTOK_SPACE;
            } else
                state = DTTOK_WORD;
            break;
        case DTTOK_WORD:
            for (;;) {
                unsigned char c = *e;
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { e++; continue; }
                for (i = 0; i < 8; i++)
                    if (c == (unsigned char)dt_tokenChars[i]) break;
                if (i == 8) break;
                e++;
            }
            if (s == e)
                *status = DTTOK_EMPTY;
            else {
                MSTR_INIT(&tmp);
                MStr_AssignPtr(&tmp, (const char *)s, e - s);
                MStr_AssignSub(out, &tmp, 0, MSTR_NPOS);
                if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
            }
            state = DTTOK_DONE;
            break;
        }
    }
    *pp = (const char *)e;
    return *status != DTTOK_EMPTY && *status != DTTOK_EOF;
}

/* 0139A0: DT_ParseDetailList - "texture detailtexture scaleS scaleT" lines into g_detailTextures */
void DT_ParseDetailList(const char *text)
{
    msvc_string texture, detail, number;
    const char *p = 0;
    int state;
    float scaleS = 0, scaleT = 0;
    detailtex_t *info;
    MSTR_INIT(&texture);
    MSTR_INIT(&detail);
    MSTR_INIT(&number);
    state = 0;
    for (;;) {
        int ok = 1;
        if (state == DTTOK_EOF) break;
        switch (state) {
        case 0: p = text; state = 1; continue;
        case 1: ok = DT_GetToken(&p, &state, &texture); if (ok) state = 2; break;
        case 2: ok = DT_GetToken(&p, &state, &detail); if (ok) state = 3; break;
        case 3:
            ok = DT_GetToken(&p, &state, &number);
            if (ok) { scaleS = (float)atof(MSTR(&number)); state = 4; }
            break;
        case 4:
            ok = DT_GetToken(&p, &state, &number);
            if (ok) { scaleT = (float)atof(MSTR(&number)); state = 5; }
            break;
        case 5:
            info = malloc(sizeof(detailtex_t));
            if (info) info = (detailtex_t *)StrPair4_Construct((strpair4 *)info, &texture, &detail, *(int *)&scaleS, *(int *)&scaleT, 0, 0);
            if (g_detailTextures.first && g_detailTextures.last < g_detailTextures.end)
                *g_detailTextures.last++ = info;
            else
                PtrVector_InsertN(&g_detailTextures, g_detailTextures.last, 1, &info);
            state = 1;
            continue;
        }
        if (!ok) {
            if (state == DTTOK_EMPTY) {
                Con_Printf("Error parsing detail texture file.\n");
                break;
            }
        }
    }
    if (number.res >= 16 && number.bx.ptr) free(number.bx.ptr);
    if (detail.res >= 16 && detail.bx.ptr) free(detail.bx.ptr);
    if (texture.res >= 16 && texture.bx.ptr) free(texture.bx.ptr);
}

GLOBAL(sxwad_t **, g_pLangFile);              /* 552744: the open .SXWad archive of the language (or NULL) */
GLOBAL(mapsi_map, g_detailTextureNames);      /* 552F5C: detail texture name -> xgl texture */
void StringPair_Destruct(void *pair);                         /* 1B6F70 (esi) */
void LogCacheTree(const char *fullPath, const char *name);    /* 110030 (ecx, stack) */
void DT_ParseDetailList(const char *text);
int SXWad_OpenEntry(sxwad_t *w, const char *name);            /* 1FC6B0 (edi = w) */
unsigned SXWad_Read(sxwad_t *w, void *buf, unsigned len);    /* 1FC970 (esi = w) */

/* the open archive entry closed (SXWad_CloseEntry inline) */
static void DT_CloseEntry(sxwad_t *w)
{
    if (w->open) {
        inflateEnd(&w->zs);
        w->ent_offset = 0; w->ent_csize = 0; w->ent_size = 0; w->out_pos = 0;
        w->open = 0;
    }
}

/* 013C60: DetailTexture_LoadMap - forget the last map's detail textures, then read d:\shared\<map>_detail.txt (from
 * the language archive when it has it, else from the disc) and parse it */
void DetailTexture_LoadMap(const char *mapname)
{
    msvc_string path, shared, suffix, name, joined;
    unsigned n, i, size, got;
    unsigned char *buf;
    sxwad_t *w;
    HANDLE h;
    dtmap_node *dh;
    mapsi_node *sh;
    n = g_detailTextures.first ? g_detailTextures.last - g_detailTextures.first : 0;
    for (i = 0; i < n; i++) {
        detailtex_t *e = g_detailTextures.first[i];
        if (e) {
            StringPair_Destruct(e);
            free(e);
        }
        g_detailTextures.first[i] = 0;
    }
    if (g_detailTextures.first) free(g_detailTextures.first);
    g_detailTextures.first = g_detailTextures.last = g_detailTextures.end = 0;
    TreeI_EraseSub(&g_detailTextureMap, (treei_node *)g_detailTextureMap.head->parent);
    dh = g_detailTextureMap.head;
    dh->parent = dh;
    g_detailTextureMap.size = 0;
    dh->left = dh;
    dh->right = dh;
    MapSI_EraseSub(&g_detailTextureNames, g_detailTextureNames.head->parent);
    sh = g_detailTextureNames.head;
    sh->parent = sh;
    g_detailTextureNames.size = 0;
    sh->left = sh;
    sh->right = sh;
    MSTR_INIT(&shared);
    MStr_AssignPtr(&shared, "d:\\shared\\", 10);
    MSTR_INIT(&suffix);
    MStr_AssignPtr(&suffix, "_detail.txt", 11);
    MSTR_INIT(&name);
    { const char *e = mapname; while (*e) e++; MStr_AssignPtr(&name, mapname, e - mapname); }
    path = shared;     /* the "d:\shared\" string object becomes the path */
    MStr_AppendSub(&path, MStr_Concat(&joined, &name, &suffix), 0, MSTR_NPOS);
    if (joined.res >= 16 && joined.bx.ptr) free(joined.bx.ptr);
    if (name.res >= 16 && name.bx.ptr) free(name.bx.ptr);
    if (suffix.res >= 16 && suffix.bx.ptr) free(suffix.bx.ptr);
    if (g_pLangFile && SXWad_OpenEntry(*g_pLangFile, MSTR(&path))) {
        size = (*g_pLangFile)->ent_size;
        buf = malloc(size + 10);
        got = SXWad_Read(*g_pLangFile, buf, size);
        if (got != size) {
            Con_Printf("Detail texture file read failed.\n");
            DT_CloseEntry(*g_pLangFile);
            goto done;
        }
        DT_CloseEntry(*g_pLangFile);
    } else {
        h = CreateFileA(MSTR(&path), 0x80000000, 0, 0, 3, 0x8000000, 0);
        if (h == (HANDLE)-1) {
            LogCacheTree(0, MSTR(&path));
            goto done;
        }
        LogCacheTree(MSTR(&path), MSTR(&path));
        size = GetFileSize(h, 0);
        buf = malloc(size + 10);
        if (!ReadFile(h, buf, size, (DWORD *)&got, 0) || got != size) {
            Con_Printf("Detail texture file read failed.\n");
            goto done;
        }
        CloseHandle(h);
    }
    buf[got] = 0xFF;
    DT_ParseDetailList((const char *)buf);
    if (buf) free(buf);
done:
    if (path.res >= 16 && path.bx.ptr) free(path.bx.ptr);
}

GLOBAL(int, numgltextures);                   /* 723268 */
GLOBAL(int, xpr_numtextures);                 /* 377788 */
#define MAX_GLTEXTURES 1500
typedef struct { int key; detailtex_t *val; } dtmap_pair;
typedef struct { void *node; unsigned char inserted; } w50_insert_result;
int stricmp(const char *a, const char *b);
void *FontMap_Insert(void *self, w50_insert_result *result, const void *value);      /* 0BCF00 (eax, stack, ebx): map<int, T *>::insert */
void *LangMap_Insert(void *self, w50_insert_result *result, const void *value);      /* 0BB8B0 (stack, ebx, stack): map<string, int>::insert */
mapsi_node *LangMap_LowerBound(const void *self, const msvc_string *key);           /* 0BBFF0 (eax, edi) */
void MStr_Tidy(msvc_string *s);                                                       /* 1FCDD0 (esi) */
int GL_LoadXboxTexture(const char *name, int mipmap, int type, int slot, int texnum); /* 0725E0 */
void DT_LoadDetailTexture(const char *name, int texnum);

/* 014040: DT_LoadDetailTexture - when the map's detail list has an entry for world texture name: its detail texture
 * (loaded once per detail texture name: g_detailTextureNames) and texnum -> entry in g_detailTextureMap */
void DT_LoadDetailTexture(const char *name, int texnum)
{
    msvc_string detail, tmp;
    mapsi_pair named, namedCopy;
    dtmap_pair entry;
    w50_insert_result res;
    unsigned n, i;
    int tex;
    mapsi_node *it, *found;
    MSTR_INIT(&detail);
    n = g_detailTextures.first ? g_detailTextures.last - g_detailTextures.first : 0;
    for (i = 0; i < n; i++) {
        int match;
        MStr_ConstructCopyEsi(&tmp, &g_detailTextures.first[i]->texture);
        match = stricmp(name, MSTR(&tmp)) == 0;
        if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
        if (!match) continue;
        MStr_ConstructSecond(&tmp, (const msvc_string *)g_detailTextures.first[i]);
        MStr_AssignSub(&detail, &tmp, 0, MSTR_NPOS);
        if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
        it = LangMap_LowerBound(&g_detailTextureNames, &detail);
        found = g_detailTextureNames.head;
        if (it != g_detailTextureNames.head && MStr_Compare(&detail, 0, detail.size, MSTR(&it->key), it->key.size) >= 0)
            found = it;
        if (found == g_detailTextureNames.head) {
            tex = GL_LoadXboxTexture(MSTR(&detail), 1, 4, numgltextures, xpr_numtextures);
            if (tex != -1) {
                numgltextures++;
                xpr_numtextures++;
                if (numgltextures >= MAX_GLTEXTURES) {
                    numgltextures--;
                    tex = -1;
                }
            }
            if (tex == -1)
                Con_Printf("Detail texture load failed: %s\n", MSTR(&detail));
            else {
                g_detailTextures.first[i]->texnum = texnum;
                g_detailTextures.first[i]->detailTexnum = tex;
                entry.key = texnum;
                entry.val = g_detailTextures.first[i];
                FontMap_Insert(&g_detailTextureMap, &res, &entry);
                MapSI_PairCopy(&namedCopy, MapSI_PairConstruct(&named, &detail, &tex));
                LangMap_Insert(&g_detailTextureNames, &res, &namedCopy);
                MStr_Tidy(&namedCopy.key);
                MStr_Tidy(&named.key);
            }
        } else {
            g_detailTextures.first[i]->texnum = texnum;
            g_detailTextures.first[i]->detailTexnum = found->val;
            entry.key = texnum;
            entry.val = g_detailTextures.first[i];
            FontMap_Insert(&g_detailTextureMap, &res, &entry);
        }
        break;
    }
    if (detail.res >= 16 && detail.bx.ptr) free(detail.bx.ptr);
}

/* ---- NewWater.cpp: the animated bump maps */
#include "filesystem_w4.h"
typedef FileHandle_t (FS_THISCALL *w50_fs_open_t)(IFileSystem *fs, const char *name, const char *mode, const char *pathID);
#define W50_FS_OPEN(name, mode) ((w50_fs_open_t)g_pFileSystem->vtbl->pad0[11])(g_pFileSystem, (name), (mode), 0)
GLOBAL(void *, water_normalMaps[17]);         /* 3A97D8 */
typedef struct { DWORD Pitch; void *pBits; } w50_D3DLOCKED_RECT;
void SwizzleLevel(const w46_D3DSURFACE_DESC *desc, const w50_D3DLOCKED_RECT *locked);   /* 107E30 (ebx, stack) */
int sprintf(char *buf, const char *fmt, ...);
#define D3DFMT_V8U8 0x28
#define E_FAIL ((int)0x80004005)
int Water_LoadBumpMap(void);
/* the ostringstream (src/xfile/iostream_p2.h; declared here: that header's locale names clash with w50's redirects) */
typedef struct { void *alval; union { char buf[16]; char *ptr; } bx; unsigned size, res; } w50_string;
void *Ostringstream_Construct(void *ss, int mode, int most_derived);   /* 016730 */
void *Ostream_PutCStr(void *os, const char *s);                       /* 018B10 */
void *Ostream_PutInt(void *os, int v);                                /* 016300 */
w50_string *Ostringstream_Str(void *ss, w50_string *result);          /* 016870 */
void Ostringstream_Destroy(void *ss);                                 /* 0162D0 */

/* 015EC0: Water_LoadBumpMap - the 17 frames of the water's normal map, D:\Media\textures\water\<i>.bum: 128 x 128
 * V8U8 with 3 levels, each level stored linear (level 0 0x8000 bytes, swizzled by SwizzleLevel; levels 1 and 2 copied
 * aside and swizzled with XGSwizzleRect).  0, E_OUTOFMEMORY, or E_FAIL for a missing file.  The file name is built
 * with a std::ostringstream (<< string << int << string, src/xfile/iostream_p2.c), destroyed at the end of each
 * frame (or on the way out). */
int Water_LoadBumpMap(void)
{
    char ss[0x80];                          /* basic_ostringstream<char> */
    w50_string name;
    w46_D3DSURFACE_DESC desc;
    w50_D3DLOCKED_RECT locked;
    DWORD format, size, bytes, pitch, a5, a6, a7;
    w49_D3DTexture *tex;
    void *bits, *copy;
    FileHandle_t f;
    int hr = 0, i, level, w, h, bpp;
    unsigned n;
    for (i = 0; i < 17; i++) {
        w = h = 0x80;
        Ostringstream_Construct(ss, 2, 1);
        Ostream_PutCStr(Ostream_PutInt(Ostream_PutCStr(ss, "D:\\Media\\textures\\water\\"), i), ".bum");
        Ostringstream_Str(ss, &name);
        f = W50_FS_OPEN(name.res >= 0x10 ? name.bx.ptr : name.bx.buf, "rb");
        if (name.res >= 0x10 && name.bx.ptr) free(name.bx.ptr);
        name.res = 0xF; name.size = 0; name.bx.buf[0] = 0;
        if (!f) { Ostringstream_Destroy(ss); return E_FAIL; }
        bytes = D3D_EncodeTextureFormat(0x80, 0x80, 1, 3, D3DFMT_V8U8, 0, 0, 0, &format, &size);
        tex = XMemAlloc(sizeof(w49_D3DTexture), XALLOC_D3D_HEADER);
        if (tex) {
            bits = XMemAlloc(bytes, XALLOC_D3D_TEXTURE);
            if (!bits) {
                XMemFree(tex, XALLOC_D3D_HEADER_FREE);
                tex = 0;
            } else {
                tex->Data = (DWORD)bits & 0x0FFFFFFF;
                tex->Common = W49_D3DCOMMON_TEXTURE;
                tex->Format = format;
                tex->Size = size;
                tex->Lock = 0;
            }
        }
        water_normalMaps[i] = tex;
        hr = tex ? 0 : E_OUTOFMEMORY;
        if (hr < 0) { Ostringstream_Destroy(ss); return hr; }
        TexMem_TrackAll(water_normalMaps[i], "\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\NewWater.cpp", 0x20C);
        D3DTexture_GetLevelDesc(water_normalMaps[i], 0, &desc);
        tex = water_normalMaps[i];
        D3DResource_BlockUntilNotBusy(tex);
        D3DTexture_GetLevelData(tex, 0, 0, &bits, &pitch, &a5, &a6, &a7);
        locked.Pitch = pitch;
        locked.pBits = bits;
        g_pFileSystem->vtbl->Read(g_pFileSystem, bits, 0x8000, f);
        SwizzleLevel(&desc, &locked);
        for (level = 1; level < 3; level++) {
            h >>= 1;
            w >>= 1;
            D3DTexture_GetLevelDesc(water_normalMaps[i], level, &desc);
            tex = water_normalMaps[i];
            D3DResource_BlockUntilNotBusy(tex);
            D3DTexture_GetLevelData(tex, 0, level, &bits, &pitch, &a5, &a6, &a7);
            g_pFileSystem->vtbl->Read(g_pFileSystem, bits, w * h * 2, f);
            bpp = XGBytesPerPixelFromFormat(desc.Format);
            n = desc.Height * desc.Width * bpp;
            copy = malloc(n);
            memcpy(copy, bits, n);
            XGSwizzleRect(copy, 0, 0, bits, desc.Width, desc.Height, 0, bpp);
            if (copy) free(copy);
        }
        g_pFileSystem->vtbl->Close(g_pFileSystem, f);
        Ostringstream_Destroy(ss);
    }
    return hr;
}
