/* model_w10.c - model cache and the brush model (BSP v30) loader of the Xbox engine (GoldSrc model.c / gl_model.c),
 * 0x048D60-0x04ABE0, agent w10.  The Xbox build allocates map data with Hunk_Alloc (malloc'ed blocks on a list;
 * inlined in every lump loader) and keeps GL's texture/surface layouts. */
#include "model_w10.h"

/* Q_strncpy, inlined by the original */
static void Mod_strncpy(char *dest, const char *src, int count)
{
    if (*src) {
        while (count--) {
            *dest++ = *src++;
            if (!*src) break;
        }
        if (count <= 0) return;
    }
    *dest = 0;
}

/* 048D60: Mod_Extradata */
void *Mod_Extradata(model_t *mod)
{
    void *r;
    if (!mod) return 0;
    r = Cache_Check(&mod->cache);
    if (r) return r;
    Mod_LoadModel(mod, 1, 0);
    if (!mod->cache.data) Sys_Error("Mod_Extradata: caching failed");
    return mod->cache.data;
}

/* 048DB0: Mod_PointInLeaf */
mleaf_t *Mod_PointInLeaf(const float *p, model_t *model)
{
    mnode_t *node;
    if (!model || !model->nodes) Sys_Error("Mod_PointInLeaf: bad model");
    node = model->nodes;
    while (node->contents >= 0) {
        mplane_t *plane = node->plane;
        xreal d = (xreal)plane->normal[1] * p[1] + (xreal)plane->normal[2] * p[2] + (xreal)plane->normal[0] * p[0] - plane->dist;
        node = d > 0 ? node->children[0] : node->children[1];
    }
    return (mleaf_t *)node;
}

/* 048E10: Mod_ClearAll */
void Mod_ClearAll(void)
{
    int i;
    model_t *mod;
    for (i = 0, mod = mod_known; i < mod_numknown; i++, mod++)
        if (mod->type != mod_alias && mod->needload != NL_CLIENT) mod->needload = NL_NEEDS_LOADED;
}

/* 048E40: Mod_FindName */
model_t *Mod_FindName(const char *name, int trackCRC)
{
    int i;
    model_t *mod;
    if (!name[0]) Sys_Error("Mod_FindName: NULL name");
    for (i = 0, mod = mod_known; i < mod_numknown; i++, mod++)
        if (!strcmp(mod->name, name)) break;
    if (i == mod_numknown) {
        if (mod_numknown >= MAX_KNOWN_MODELS) Sys_Error("mod_numknown >= MAX_KNOWN_MODELS");
        Mod_strncpy(mod->name, name, 63);
        mod->name[63] = 0;
        mod_known_info[mod_numknown].shouldCRC = trackCRC;
        mod_known_info[mod_numknown].firstCRCDone = 0;
        mod_known_info[mod_numknown].initialCRC = 0;
        mod->needload = NL_NEEDS_LOADED;
        mod_numknown++;
    }
    return mod;
}

#define IDPOLYHEADER 0x4F504449     /* "IDPO" */

/* 048F30: Mod_LoadModel */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC)
{
    FileHandle_t f;
    unsigned *buf = 0;
    int len;
    unsigned crc;
    if (mod->type == mod_alias || mod->type == mod_studio) {
        if (Cache_Check(&mod->cache)) {
            mod->needload = NL_PRESENT;
            return mod;
        }
    } else if (mod->needload == NL_PRESENT || mod->needload == NL_CLIENT)
        return mod;
    f = FS_Open(mod->name, "rb", 0);
    if (f) {
        buf = FS_GetReadBuffer(f, &len, 1);
        if (buf) {   /* the file system's own buffer, except for studio models (they keep a copy) */
            if (buf[0] != IDSTUDIOHEADER) goto loaded;
            FS_ReleaseReadBuffer(f, buf);
        }
        len = FS_Size(f);
        buf = Hunk_TempAlloc(len + 1);
        FS_Read(buf, len, f);
        FS_Close(f);
        f = 0;
        if (buf) goto loaded;
    }
    if (crash) Sys_Error("Mod_NumForName: %s not found", mod->name);
    return 0;
loaded:
    if (trackCRC) {
        mod_known_info_t *p = &mod_known_info[mod - mod_known];
        if (p->shouldCRC) {
            crc = 0xFFFFFFFF;
            CRC32_ProcessBuffer(&crc, buf, len);
            crc = ~crc;
            if (p->firstCRCDone) {
                if (crc != p->initialCRC) {
                    Sys_Error("%s has been modified since starting the engine.  Consider running system diagnostics to check for faulty hardware.\n", mod->name);
                    return 0;
                }
            } else {
                p->firstCRCDone = 1;
                p->initialCRC = crc;
            }
        }
    }
    COM_FileBase(mod->name, loadname);
    mod->needload = NL_PRESENT;
    loadmodel = mod;
    switch (buf[0]) {
    case IDPOLYHEADER: break;       /* alias models are not supported */
    case IDSPRITEHEADER: Mod_LoadSpriteModel(mod, buf); break;
    case IDSTUDIOHEADER: Mod_LoadStudioModel(mod, buf); break;
    default: Mod_LoadBrushModel(mod, buf); break;
    }
    if (f) {
        FS_ReleaseReadBuffer(f, buf);
        FS_Close(f);
    }
    return mod;
}

/* ===================== brush models ===================== */

/* 049120: Mod_AdInit: "-ad <wad>" adds a wad of advertisement textures */
void Mod_AdInit(void)
{
    int i;
    char *s;
    char filename[260];
    ad_inited = 1;
    i = COM_CheckParm("-ad");
    if (!i) return;
    s = com_argv[i + 1];
    if (!s || !*s) return;
    snprintf(filename, sizeof(filename), "%s", s);
    if (COM_FileSize(filename) <= 0) {
        Con_Printf("No -ad file specified, skipping\n");
        return;
    }
    Draw_CacheWadInit(filename, 16, &ad_wad);
    ad_wad.pfnCacheCallback = Draw_MiptexTexture;   /* Draw_CacheWadHandler, inlined */
    ad_wad.cacheExtra = 32;
    ad_enabled = 1;
}

/* 049900: Mod_LoadEntities (also picks up the worldspawn "wad" key) */
void Mod_LoadEntities(lump_t *l)
{
    char *data;
    if (!l->filelen) {
        loadmodel->entities = 0;
        return;
    }
    loadmodel->entities = Hunk_Alloc(l->filelen);
    Q_memcpy(loadmodel->entities, mod_base + l->fileofs, l->filelen);
    if (!loadmodel->entities) return;
    data = COM_Parse(loadmodel->entities);
    if (!*data) return;
    while (eng_com_token[0] != '}') {
        if (!strcmp(eng_com_token, "wad")) {
            COM_Parse(data);
            if (wadpath) free(wadpath);
            wadpath = X_StrDup(eng_com_token);
            return;
        }
        data = COM_Parse(data);
        if (!*data) return;
    }
}

/* 0491F0: Mod_LoadTextures: world textures come from the map's .xpr bundle when it has them, else from the BSP
 * or the wads (8-bit + palette, uploaded with GL_LoadTexture); then the +0/+a animation chains */
void Mod_LoadTextures(lump_t *l)
{
    dmiptexlump_t *m;
    miptex_t *mt;
    texture_t *tx, *tx2, *anims[10], *altanims[10];
    int i, j, num, max, altmax, n, pixels, palsize, wads_parsed = 0;
    byte *buf, *data, *pal;
    Sys_FloatTime();
    if (!ad_inited) Mod_AdInit();
    if (!l->filelen) {
        loadmodel->textures = 0;
        return;
    }
    m = (dmiptexlump_t *)(mod_base + l->fileofs);
    loadmodel->numtextures = m->nummiptex;
    loadmodel->textures = Hunk_Alloc(m->nummiptex * sizeof(texture_t *));
    buf = malloc(0x5534A);
    for (i = 0; i < m->nummiptex; i++) {
        if (m->dataofs[i] == -1) continue;
        mt = (miptex_t *)((byte *)m + m->dataofs[i]);
        if (XPR_FindTexture(g_ExportPrecacheList, mt->name)) {
            tx = Hunk_Alloc(sizeof(texture_t));
            loadmodel->textures[i] = tx;
            Q_memcpy(tx->name, mt->name, sizeof(tx->name));
            tx->width = mt->width;
            tx->height = mt->height;
            n = GL_LoadXboxTexture(mt->name, 1, 4, numgltextures, xpr_numtextures);
            if (n != -1) {
                numgltextures++;
                xpr_numtextures++;
                if (numgltextures >= 1500) {
                    numgltextures--;
                    n = -1;
                }
            }
            tx->gl_texturenum = n;
            if (!strncmp(mt->name, "sky", 3)) r_skytexture_loaded = 1;
        } else {
            if (!(r_wadtextures_value == 0) || !mt->offsets[0]) {   /* from the wads */
                if (!wads_parsed) {
                    TEX_InitFromWad(wadpath);
                    TEX_AddAnimatingTextures();
                    wads_parsed = 1;
                }
                if (!TEX_LoadLump(mt->name, buf)) {
                    m->dataofs[i] = -1;
                    continue;
                }
                mt = (miptex_t *)buf;
            }
            if ((mt->width & 15) || (mt->height & 15)) Sys_Error("Texture %s is not 16 aligned", mt->name);
            pixels = (mt->width * mt->height >> 6) * 85;
            palsize = *(unsigned short *)((byte *)(mt + 1) + pixels) * 3;
            tx = Hunk_Alloc(sizeof(texture_t) + palsize);
            loadmodel->textures[i] = tx;
            for (j = 0; j < 16; j++) tx->name[j] = mt->name[j];
            tx->width = mt->width;
            tx->height = mt->height;
            pal = (byte *)(mt + 1) + pixels + 2;
            tx->pPal = (byte *)(tx + 1);
            for (j = 0; j < palsize; j++) tx->pPal[j] = pal[j];
            data = (byte *)(mt + 1);
            if (ad_enabled && !Q_strncasecmp("DEFAULT", tx->name, 99999) && ad_inited) {
                byte *p = Draw_CacheGet(&ad_wad, Draw_CacheIndex(&ad_wad, "img"));
                if (p) {
                    data = p + 0x48;
                    pal = p + pixels + 0x4A;
                }
            }
            if (!strncmp(mt->name, "sky", 3)) r_skytexture_loaded = 1;
            gl_filter_min = 0x2701;   /* GL_LINEAR_MIPMAP_NEAREST */
            tx->gl_texturenum = GL_LoadTexture(mt->name, 4, tx->width, tx->height, data, 1, mt->name[0] == '{', pal,
                                               gl_texture_filter);
            gl_filter_min = 0x2601;   /* GL_LINEAR */
        }
        DT_LoadDetailTexture(mt->name, tx->gl_texturenum);
    }
    if (wads_parsed) TEX_CleanupWadInfo();
    /* sequence the animations */
    for (i = 0; i < m->nummiptex; i++) {
        tx = loadmodel->textures[i];
        if (!tx || (tx->name[0] != '+' && tx->name[0] != '-')) continue;
        if (tx->anim_next) continue;   /* already sequenced */
        for (j = 0; j < 10; j++) anims[j] = altanims[j] = 0;
        max = (signed char)tx->name[1];
        altmax = 0;
        if (max >= 'a' && max <= 'z') max -= 'a' - 'A';
        if (max >= '0' && max <= '9') {
            max -= '0';
            altmax = 0;
            anims[max] = tx;
            max++;
        } else if (max >= 'A' && max <= 'J') {
            altmax = max - 'A';
            max = 0;
            altanims[altmax] = tx;
            altmax++;
        } else
            Sys_Error("Bad animating texture %s", tx->name);
        for (j = i + 1; j < m->nummiptex; j++) {
            tx2 = loadmodel->textures[j];
            if (!tx2 || (tx2->name[0] != '+' && tx2->name[0] != '-')) continue;
            if (strcmp(tx2->name + 2, tx->name + 2)) continue;
            num = (signed char)tx2->name[1];
            if (num >= 'a' && num <= 'z') num -= 'a' - 'A';
            if (num >= '0' && num <= '9') {
                num -= '0';
                anims[num] = tx2;
                if (num + 1 > max) max = num + 1;
            } else if (num >= 'A' && num <= 'J') {
                num = num - 'A';
                altanims[num] = tx2;
                if (num + 1 > altmax) altmax = num + 1;
            } else
                Sys_Error("Bad animating texture %s", tx->name);
        }
        for (j = 0; j < max; j++) {   /* link them all together */
            tx2 = anims[j];
            if (!tx2) Sys_Error("Missing frame %i of %s", j, tx->name);
            tx2->anim_total = max;
            tx2->anim_min = j;
            tx2->anim_max = j + 1;
            tx2->anim_next = anims[(j + 1) % max];
            if (altmax) tx2->alternate_anims = altanims[0];
        }
        for (j = 0; j < altmax; j++) {
            tx2 = altanims[j];
            if (!tx2) Sys_Error("Missing frame %i of %s", j, tx->name);
            tx2->anim_total = altmax;
            tx2->anim_min = j;
            tx2->anim_max = j + 1;
            tx2->anim_next = altanims[(j + 1) % altmax];
            if (max) tx2->alternate_anims = anims[0];
        }
    }
    Sys_FloatTime();
    free(buf);
}

/* 0499B0: Mod_LoadVertexes */
void Mod_LoadVertexes(lump_t *l)
{
    dvertex_t *in = (dvertex_t *)(mod_base + l->fileofs);
    mvertex_t *out;
    int i, count;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->vertexes = out;
    loadmodel->numvertexes = count;
    for (i = 0; i < count; i++, in++, out++) {
        out->position[0] = in->point[0];
        out->position[1] = in->point[1];
        out->position[2] = in->point[2];
    }
}

/* 049AF0: Mod_LoadSubmodels */
void Mod_LoadSubmodels(lump_t *l)
{
    dmodel_t *in = (dmodel_t *)(mod_base + l->fileofs);
    dmodel_t *out;
    int i, j, count;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->submodels = out;
    loadmodel->numsubmodels = count;
    for (i = 0; i < count; i++, in++, out++) {
        for (j = 0; j < 3; j++) {   /* spread the mins / maxs by a unit */
            out->mins[j] = in->mins[j] - 1.0f;
            out->maxs[j] = in->maxs[j] + 1.0f;
            out->origin[j] = in->origin[j];
        }
        for (j = 0; j < 4; j++) out->headnode[j] = in->headnode[j];
        out->visleafs = in->visleafs;
        out->firstface = in->firstface;
        out->numfaces = in->numfaces;
    }
}

/* 049C20: Mod_LoadEdges */
void Mod_LoadEdges(lump_t *l)
{
    dedge_t *in = (dedge_t *)(mod_base + l->fileofs);
    medge_t *out;
    int i, count;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc((count + 1) * sizeof(*out));
    loadmodel->edges = out;
    loadmodel->numedges = count;
    for (i = 0; i < count; i++, in++, out++) {
        out->v[0] = in->v[0];
        out->v[1] = in->v[1];
    }
}

/* 049CE0: Mod_LoadTexinfo */
void Mod_LoadTexinfo(lump_t *l)
{
    texinfo_t *in = (texinfo_t *)(mod_base + l->fileofs);
    mtexinfo_t *out;
    int i, j, count, miptex;
    xreal len1, len2, len;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->texinfo = out;
    loadmodel->numtexinfo = count;
    for (i = 0; i < count; i++, in++, out++) {
        for (j = 0; j < 8; j++) (&out->vecs[0][0])[j] = (&in->vecs[0][0])[j];
        len1 = Mod_sqrt((xreal)out->vecs[0][0] * out->vecs[0][0] + (xreal)out->vecs[0][1] * out->vecs[0][1] + (xreal)out->vecs[0][2] * out->vecs[0][2]);
        len2 = Mod_sqrt((xreal)out->vecs[1][0] * out->vecs[1][0] + (xreal)out->vecs[1][1] * out->vecs[1][1] + (xreal)out->vecs[1][2] * out->vecs[1][2]);
        len = (len1 + len2) * 0.5f;
        if (len < 0.32) out->mipadjust = 4;
        else if (len < 0.49) out->mipadjust = 3;
        else if (len < 0.99) out->mipadjust = 2;
        else out->mipadjust = 1;
        miptex = in->miptex;
        out->flags = in->flags;
        if (!loadmodel->textures) {
            out->texture = r_notexture_mip;
            out->flags = 0;
        } else {
            if (miptex >= loadmodel->numtextures) Sys_Error("miptex >= loadmodel->numtextures");
            out->texture = loadmodel->textures[miptex];
            if (!out->texture) {
                out->texture = r_notexture_mip;
                out->flags = 0;
            }
        }
    }
}

/* 049EC0: CalcSurfaceExtents: smallest texture-space box of a face (in 16-texel lightmap units) */
void CalcSurfaceExtents(msurface_t *s)
{
    float mins[2], maxs[2];
    int i, j, e, bmins[2], bmaxs[2];
    mtexinfo_t *tex = s->texinfo;
    mvertex_t *v = (mvertex_t *)tex;   /* what the error message prints for a face without edges */
    xreal val;
    mins[0] = mins[1] = 999999;
    maxs[0] = maxs[1] = -99999;
    for (i = 0; i < s->numedges; i++) {
        e = loadmodel->surfedges[s->firstedge + i];
        if (e >= 0) v = &loadmodel->vertexes[loadmodel->edges[e].v[0]];
        else v = &loadmodel->vertexes[loadmodel->edges[-e].v[1]];
        for (j = 0; j < 2; j++) {
            if (j == 0) val = (xreal)tex->vecs[0][2] * v->position[2] + (xreal)v->position[0] * tex->vecs[0][0] + (xreal)tex->vecs[0][1] * v->position[1] + tex->vecs[0][3];
            else val = (xreal)v->position[0] * tex->vecs[1][0] + (xreal)tex->vecs[1][2] * v->position[2] + (xreal)tex->vecs[1][1] * v->position[1] + tex->vecs[1][3];
            if (val < mins[j]) mins[j] = val;
            if (val > maxs[j]) maxs[j] = val;
        }
    }
    for (i = 0; i < 2; i++) {
        bmins[i] = Q_ftol(floor(mins[i] * 0.0625f));
        bmaxs[i] = Q_ftol(ceil(maxs[i] * 0.0625f));
        s->texturemins[i] = bmins[i] * 16;
        s->extents[i] = (bmaxs[i] - bmins[i]) * 16;
        if (!(tex->flags & TEX_SPECIAL) && s->extents[i] > 512) {
            Sys_Error("Bad surface extents %d/%d at (%g, %g, %g)\n", s->extents[0], s->extents[1],
                      (double)v->position[0], (double)v->position[1], (double)v->position[2]);
            return;
        }
    }
}

/* 04A0A0: Mod_LoadFaces */
void Mod_LoadFaces(lump_t *l)
{
    dface_t *in = (dface_t *)(mod_base + l->fileofs);
    msurface_t *out;
    int i, count, planenum;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->surfaces = out;
    loadmodel->numsurfaces = count;
    for (i = 0; i < count; i++, in++, out++) {
        out->firstedge = in->firstedge;
        out->numedges = in->numedges;
        out->flags = 0;
        out->pdecals = 0;
        planenum = in->planenum;
        if (in->side) out->flags = SURF_PLANEBACK;
        out->plane = loadmodel->planes + planenum;
        out->texinfo = loadmodel->texinfo + in->texinfo;
        CalcSurfaceExtents(out);
        out->styles[0] = in->styles[0];
        out->styles[1] = in->styles[1];
        out->styles[2] = in->styles[2];
        out->styles[3] = in->styles[3];
        if (in->lightofs == -1) out->samples = 0;
        else out->samples = loadmodel->lightdata + in->lightofs;
        if (!strncmp(out->texinfo->texture->name, "sky", 3)) {
            out->flags |= SURF_DRAWSKY | SURF_DRAWTILED;
            continue;
        }
        if (!strncmp(out->texinfo->texture->name, "scroll", 6)) {
            out->flags |= SURF_DRAWTILED;
            continue;
        }
        if (out->texinfo->texture->name[0] == '!' || !strnicmp(out->texinfo->texture->name, "laser", 5)
            || !strnicmp(out->texinfo->texture->name, "water", 5)) {
            out->flags |= SURF_DRAWTURB;
            GL_SubdivideSurface(out);
            continue;
        }
        if (out->texinfo->flags & TEX_SPECIAL) out->flags |= SURF_DRAWTILED;
    }
}

/* 04A2A0: Mod_SetParent */
void Mod_SetParent(mnode_t *node, mnode_t *parent)
{
    node->parent = parent;
    if (node->contents < 0) return;
    Mod_SetParent(node->children[0], node);
    Mod_SetParent(node->children[1], node);
}

/* 04A2D0: Mod_LoadNodes */
void Mod_LoadNodes(lump_t *l)
{
    dnode_t *in = (dnode_t *)(mod_base + l->fileofs);
    mnode_t *out;
    int i, j, count, p;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->nodes = out;
    loadmodel->numnodes = count;
    for (i = 0; i < count; i++, in++, out++) {
        for (j = 0; j < 3; j++) {
            out->minmaxs[j] = in->mins[j];
            out->minmaxs[3 + j] = in->maxs[j];
        }
        out->plane = loadmodel->planes + in->planenum;
        out->firstsurface = in->firstface;
        out->numsurfaces = in->numfaces;
        for (j = 0; j < 2; j++) {
            p = in->children[j];
            if (p >= 0) out->children[j] = loadmodel->nodes + p;
            else out->children[j] = (mnode_t *)(loadmodel->leafs + (-1 - p));
        }
    }
    Mod_SetParent(loadmodel->nodes, 0);   /* sets nodes[0] up */
}

/* 04A490: Mod_LoadLeafs */
void Mod_LoadLeafs(lump_t *l)
{
    dleaf_t *in = (dleaf_t *)(mod_base + l->fileofs);
    mleaf_t *out;
    int i, j, count, p;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->leafs = out;
    loadmodel->numleafs = count;
    for (i = 0; i < count; i++, in++, out++) {
        for (j = 0; j < 3; j++) {
            out->minmaxs[j] = in->mins[j];
            out->minmaxs[3 + j] = in->maxs[j];
        }
        out->contents = in->contents;
        out->firstmarksurface = loadmodel->marksurfaces + in->firstmarksurface;
        out->nummarksurfaces = (short)in->nummarksurfaces;
        p = in->visofs;
        if (p == -1) out->compressed_vis = 0;
        else out->compressed_vis = loadmodel->visdata + p;
        out->efrags = 0;
        for (j = 0; j < 4; j++) out->ambient_sound_level[j] = in->ambient_level[j];
    }
}

/* 04A600: Mod_LoadClipnodes (and the player / large / duck hulls that use them) */
void Mod_LoadClipnodes(lump_t *l)
{
    dclipnode_t *in = (dclipnode_t *)(mod_base + l->fileofs);
    dclipnode_t *out;
    hull_t *hull;
    int i, count;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->clipnodes = out;
    loadmodel->numclipnodes = count;
    hull = &loadmodel->hulls[1];
    hull->clipnodes = out;
    hull->firstclipnode = 0;
    hull->lastclipnode = count - 1;
    hull->planes = loadmodel->planes;
    hull->clip_mins[0] = -16; hull->clip_mins[1] = -16; hull->clip_mins[2] = -36;
    hull->clip_maxs[0] = 16; hull->clip_maxs[1] = 16; hull->clip_maxs[2] = 36;
    hull = &loadmodel->hulls[2];
    hull->clipnodes = out;
    hull->firstclipnode = 0;
    hull->lastclipnode = count - 1;
    hull->planes = loadmodel->planes;
    hull->clip_mins[0] = -32; hull->clip_mins[1] = -32; hull->clip_mins[2] = -32;
    hull->clip_maxs[0] = 32; hull->clip_maxs[1] = 32; hull->clip_maxs[2] = 32;
    hull = &loadmodel->hulls[3];
    hull->clipnodes = out;
    hull->firstclipnode = 0;
    hull->lastclipnode = count - 1;
    hull->planes = loadmodel->planes;
    hull->clip_mins[0] = -16; hull->clip_mins[1] = -16; hull->clip_mins[2] = -18;
    hull->clip_maxs[0] = 16; hull->clip_maxs[1] = 16; hull->clip_maxs[2] = 18;
    for (i = 0; i < count; i++, out++, in++) {
        out->planenum = in->planenum;
        out->children[0] = in->children[0];
        out->children[1] = in->children[1];
    }
}

/* 04A7B0: Mod_MakeHull0: hull 0 from the draw nodes */
void Mod_MakeHull0(void)
{
    hull_t *hull = &loadmodel->hulls[0];
    mnode_t *in = loadmodel->nodes, *child;
    dclipnode_t *out;
    int i, j, count = loadmodel->numnodes;
    out = Hunk_Alloc(count * sizeof(*out));
    hull->clipnodes = out;
    hull->firstclipnode = 0;
    hull->lastclipnode = count - 1;
    hull->planes = loadmodel->planes;
    for (i = 0; i < count; i++, out++, in++) {
        out->planenum = ((char *)in->plane - (char *)loadmodel->planes) / (int)sizeof(mplane_t);
        for (j = 0; j < 2; j++) {
            child = in->children[j];
            if (child->contents < 0) out->children[j] = child->contents;
            else out->children[j] = ((char *)child - (char *)loadmodel->nodes) / (int)sizeof(mnode_t);
        }
    }
}

/* 04A8E0: Mod_LoadMarksurfaces */
void Mod_LoadMarksurfaces(lump_t *l)
{
    short *in = (short *)(mod_base + l->fileofs);
    msurface_t **out;
    int i, j, count;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->marksurfaces = out;
    loadmodel->nummarksurfaces = count;
    for (i = 0; i < count; i++) {
        j = in[i];
        if (j >= loadmodel->numsurfaces) Sys_Error("Mod_ParseMarksurfaces: bad surface number");
        out[i] = loadmodel->surfaces + j;
    }
}

/* 04A9B0: Mod_LoadSurfedges */
void Mod_LoadSurfedges(lump_t *l)
{
    int *in = (int *)(mod_base + l->fileofs);
    int *out;
    int i, count;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * sizeof(*out));
    loadmodel->surfedges = out;
    loadmodel->numsurfedges = count;
    for (i = 0; i < count; i++) out[i] = in[i];
}

/* 04AA60: Mod_LoadPlanes */
void Mod_LoadPlanes(lump_t *l)
{
    dplane_t *in = (dplane_t *)(mod_base + l->fileofs);
    mplane_t *out;
    int i, j, count, bits;
    if (l->filelen % sizeof(*in)) Sys_Error("MOD_LoadBmodel: funny lump size in %s", loadmodel->name);
    count = l->filelen / sizeof(*in);
    out = Hunk_Alloc(count * 2 * sizeof(*out));
    loadmodel->planes = out;
    loadmodel->numplanes = count;
    for (i = 0; i < count; i++, in++, out++) {
        bits = 0;
        for (j = 0; j < 3; j++) {
            out->normal[j] = in->normal[j];
            if (out->normal[j] < 0) bits |= 1 << j;
        }
        out->dist = in->dist;
        out->type = in->type;
        out->signbits = bits;
    }
}

/* 04AB70: RadiusFromBounds */
float RadiusFromBounds(const float *mins, const float *maxs)
{
    xreal corner[3];
    int i;
    for (i = 0; i < 3; i++) {
        xreal a = __builtin_fabsl(mins[i]), b = __builtin_fabsl(maxs[i]);
        corner[i] = a > b ? a : b;
    }
    return Mod_sqrt(corner[0] * corner[0] + corner[1] * corner[1] + corner[2] * corner[2]);
}

/* lump data the original copies with an inlined Q_memcpy into a Hunk block (lighting, visibility) */
static byte *Mod_CopyLump(lump_t *l)
{
    byte *p;
    if (!l->filelen) return 0;
    p = Hunk_Alloc(l->filelen);
    Q_memcpy(p, mod_base + l->fileofs, l->filelen);
    return p;
}

/* 04ABE0: Mod_LoadBrushModel */
void Mod_LoadBrushModel(model_t *mod, void *buffer)
{
    int i, j;
    dheader_t *header = buffer;
    dmodel_t *bm;
    char name[10];
    loadmodel->type = mod_brush;
    i = header->version;
    if (i != Q1BSP_VERSION && i != BSPVERSION)
        Sys_Error("Mod_LoadBrushModel: %s has wrong version number (%i should be %i)\n", mod->name, i, BSPVERSION);
    mod_base = (byte *)header;
    /* load into heap */
    Mod_LoadVertexes(&header->lumps[LUMP_VERTEXES]);
    Mod_LoadEdges(&header->lumps[LUMP_EDGES]);
    Mod_LoadSurfedges(&header->lumps[LUMP_SURFEDGES]);
    Mod_LoadEntities(&header->lumps[LUMP_ENTITIES]);
    Mod_LoadTextures(&header->lumps[LUMP_TEXTURES]);
    loadmodel->lightdata = Mod_CopyLump(&header->lumps[LUMP_LIGHTING]);
    Mod_LoadPlanes(&header->lumps[LUMP_PLANES]);
    Mod_LoadTexinfo(&header->lumps[LUMP_TEXINFO]);
    Mod_LoadFaces(&header->lumps[LUMP_FACES]);
    Mod_LoadMarksurfaces(&header->lumps[LUMP_MARKSURFACES]);
    loadmodel->visdata = Mod_CopyLump(&header->lumps[LUMP_VISIBILITY]);
    Mod_LoadLeafs(&header->lumps[LUMP_LEAFS]);
    Mod_LoadNodes(&header->lumps[LUMP_NODES]);
    Mod_LoadClipnodes(&header->lumps[LUMP_CLIPNODES]);
    Mod_LoadSubmodels(&header->lumps[LUMP_MODELS]);
    Mod_MakeHull0();
    mod->numframes = 2;     /* regular and alternate animation */
    mod->flags = 0;
    /* set up the submodels (FIXME: this is confusing) */
    for (i = 0; i < mod->numsubmodels; i++) {
        bm = &mod->submodels[i];
        mod->hulls[0].firstclipnode = bm->headnode[0];
        for (j = 1; j < 4; j++) {
            mod->hulls[j].firstclipnode = bm->headnode[j];
            mod->hulls[j].lastclipnode = mod->numclipnodes - 1;
        }
        mod->firstmodelsurface = bm->firstface;
        mod->nummodelsurfaces = bm->numfaces;
        mod->maxs[0] = bm->maxs[0]; mod->maxs[1] = bm->maxs[1]; mod->maxs[2] = bm->maxs[2];
        mod->mins[0] = bm->mins[0]; mod->mins[1] = bm->mins[1]; mod->mins[2] = bm->mins[2];
        mod->radius = RadiusFromBounds(mod->mins, mod->maxs);
        mod->numleafs = bm->visleafs;
        if (i < mod->numsubmodels - 1) {   /* duplicate the basic information */
            snprintf(name, sizeof(name), "*%i", i + 1);
            loadmodel = Mod_FindName(name, 0);
            *loadmodel = *mod;
            Mod_strncpy(loadmodel->name, name, 63);
            loadmodel->name[63] = 0;
            mod = loadmodel;
        }
    }
}

/* ===================== sprites ===================== */

/* 04AF60: Mod_LoadSpriteFrame */
void *Mod_LoadSpriteFrame(void *pin, mspriteframe_t **ppframe, int framenum)
{
    dspriteframe_t *pinframe = pin;
    mspriteframe_t *pspriteframe;
    int i, width, height, size, origin[2], iType;
    char name[256];
    unsigned pal[0xC0];
    for (i = 0; i < 0xC0; i++) pal[i] = ((unsigned *)pspritepal)[i];   /* a copy of the 256-colour palette */
    width = pinframe->width;
    height = pinframe->height;
    size = width * height;
    pspriteframe = Hunk_Alloc(sizeof(mspriteframe_t));
    *ppframe = pspriteframe;
    pspriteframe->width = width;
    pspriteframe->height = height;
    origin[0] = pinframe->origin[0];
    origin[1] = pinframe->origin[1];
    pspriteframe->up = origin[1];
    pspriteframe->down = origin[1] - height;
    pspriteframe->left = origin[0];
    pspriteframe->right = width + origin[0];
    sprintf(name, "%s_%i", loadmodel->name, framenum);
    switch (gSpriteTextureFormat) {
    case 0: case 1: iType = 0; break;
    case 2: iType = 3; break;
    case 3: iType = 1; break;
    default: iType = width + origin[0]; break;     /* (a leftover register in the original) */
    }
    if (gSpriteMipMap)
        pspriteframe->gl_texturenum = GL_LoadTexture(name, 5, width, height, (byte *)(pinframe + 1), gSpriteMipMap, iType,
                                                     (byte *)pal, gl_texture_filter);
    else
        pspriteframe->gl_texturenum = GL_LoadTexture(name, 2, width, height, (byte *)(pinframe + 1), 0, 1, (byte *)pal,
                                                     gl_texture_filter);
    return (byte *)(pinframe + 1) + size;
}

/* 04B140: Mod_UnloadSpriteTextures */
void Mod_UnloadSpriteTextures(model_t *mod)
{
    int i;
    msprite_t *psprite;
    char name[256];
    if (mod->type != mod_sprite) return;
    psprite = mod->cache.data;
    mod->needload = NL_NEEDS_LOADED;
    if (!psprite) return;
    for (i = 0; i < psprite->numframes; i++) {
        sprintf(name, "%s_%i", mod->name, i);
        GL_UnloadTexture(name);
    }
}

/* 04B1B0: Mod_LoadSpriteGroup */
void *Mod_LoadSpriteGroup(void *pin, mspriteframe_t **ppframe, int framenum)
{
    dspritegroup_t *pingroup = pin;
    mspritegroup_t *pspritegroup;
    w10_float_u *pin_intervals; float *poutintervals;
    void *ptemp;
    int i, numframes = pingroup->numframes;
    pspritegroup = Hunk_Alloc(sizeof(mspritegroup_t) + (numframes - 1) * sizeof(pspritegroup->frames[0]));
    pspritegroup->numframes = numframes;
    *ppframe = (mspriteframe_t *)pspritegroup;
    poutintervals = Hunk_Alloc(numframes * sizeof(float));
    pspritegroup->intervals = poutintervals;
    pin_intervals = (w10_float_u *)(pingroup + 1);
    for (i = 0; i < numframes; i++) {
        *poutintervals = *pin_intervals;
        if (*poutintervals <= 0.0) Sys_Error("Mod_LoadSpriteGroup: interval<=0");
        poutintervals++;
        pin_intervals++;
    }
    ptemp = pin_intervals;
    for (i = 0; i < numframes; i++) ptemp = Mod_LoadSpriteFrame(ptemp, &pspritegroup->frames[i], framenum * 100 + i);
    return ptemp;
}

/* 04B2E0: Mod_LoadSpriteModel */
void Mod_LoadSpriteModel(model_t *mod, void *buffer)
{
    dsprite_t *pin = buffer;
    msprite_t *psprite;
    int i, numframes, size, palsize;
    w10_int_u *pframetype;
    if (pin->version != SPRITE_VERSION)
        Sys_Error("%s has wrong version number (%i should be %i)", mod->name, pin->version, SPRITE_VERSION);
    numframes = pin->numframes;
    palsize = *(short *)(pin + 1) * 3 + 2;
    size = palsize + numframes * sizeof(mspriteframedesc_t) + 0x1C;
    psprite = Hunk_Alloc(size);
    mod->cache.data = psprite;
    psprite->type = pin->type;
    psprite->texFormat = pin->texFormat;
    gSpriteTextureFormat = psprite->texFormat;
    psprite->maxwidth = pin->width;
    psprite->maxheight = pin->height;
    psprite->beamlength = pin->beamlength;
    mod->synctype = pin->synctype;
    psprite->numframes = numframes;
    mod->mins[0] = mod->mins[1] = -(psprite->maxwidth / 2);
    mod->maxs[0] = mod->maxs[1] = psprite->maxwidth / 2;
    mod->mins[2] = -(psprite->maxheight / 2);
    mod->maxs[2] = psprite->maxheight / 2;
    psprite->paloffset = numframes * sizeof(mspriteframedesc_t) + 0x1E;
    pspritepal = (byte *)&psprite->frames[numframes];
    Q_memcpy(pspritepal, (byte *)(pin + 1) + 2, palsize);
    if (numframes < 1) Sys_Error("Mod_LoadSpriteModel: Invalid # of frames: %d\n", numframes);
    pframetype = (w10_int_u *)((byte *)(pin + 1) + palsize);
    mod->numframes = numframes;
    mod->flags = 0;
    for (i = 0; i < numframes; i++) {
        int frametype = *pframetype;
        psprite->frames[i].type = frametype;
        if (frametype == SPR_SINGLE)
            pframetype = Mod_LoadSpriteFrame(pframetype + 1, &psprite->frames[i].frameptr, i);
        else
            pframetype = Mod_LoadSpriteGroup(pframetype + 1, &psprite->frames[i].frameptr, i);
    }
    mod->type = mod_sprite;
}

/* ===================== studio models ===================== */

/* 0668A0: Mod_LoadStudioModel: the whole file goes into a cache block (up to the texture pixels when the textures
 * are in the file); textures are uploaded from the file buffer first */
void Mod_LoadStudioModel(model_t *mod, void *buffer)
{
    studiohdr_t *phdr = buffer, *pout;
    mstudiotexture_t *ptexture;
    memblock_t *block;
    int i, total;
    char name[256];
    if (phdr->version != 10 && phdr->version != 11) {
        Q_memset(phdr, 0, sizeof(studiohdr_t));
        strcpy(phdr->name, "bogus");
        phdr->length = sizeof(studiohdr_t);
        phdr->texturedataindex = sizeof(studiohdr_t);
    }
    mod->type = mod_studio;
    mod->flags = phdr->flags;
    total = phdr->length;
    if (phdr->textureindex) total = phdr->texturedataindex;
    Cache_MakeRoom(total);
    block = malloc(total + sizeof(memblock_t));
    if (block) {
        block->prev = 0;
        block->next = 0;
        block->size = total;
        block->user = 0;
    }
    X_AddBlockToListTail(block, &mem_cachelist);
    block->user = &mod->cache;
    pout = (studiohdr_t *)(block + 1);
    mod->cache.data = pout;
    if (!pout) return;
    if (phdr->textureindex) {
        for (i = 0; i < phdr->numtextures; i++) {
            ptexture = (mstudiotexture_t *)((byte *)phdr + phdr->textureindex) + i;
            snprintf(name, sizeof(name), "%s%s", mod->name, ptexture->name);
            ptexture->index = GL_LoadTexture(name, 3, ptexture->width, ptexture->height, (byte *)phdr + ptexture->index,
                                             (ptexture->flags & STUDIO_NF_FLATSHADE) != 0, (ptexture->flags & STUDIO_NF_MASKED) != 0,
                                             (byte *)phdr + ptexture->height * ptexture->width + ptexture->index, gl_texture_filter);
        }
    }
    Q_memcpy(pout, phdr, total);   /* (inlined) */
    pout->length = total;
    if (Q_strncasecmp("models/v_", mod->name, 9)) R_StudioSetupViewModel(pout);
}

/* 08B9E0: R_StudioBodyVariations: number of body combinations of a studio model */
int R_StudioBodyVariations(model_t *mod)
{
    byte *phdr;
    int i, count;
    if (mod->type != mod_studio) return 0;
    phdr = Mod_Extradata(mod);
    if (!phdr) return 0;
    count = 1;
    for (i = 0; i < *(int *)(phdr + 0xCC); i++)   /* numbodyparts; mstudiobodyparts_t is 0x4C, nummodels at +40 */
        count *= *(int *)(phdr + *(int *)(phdr + 0xD0) + 0x4C * i + 0x40);
    return count;
}

/* 08BF20: ModelFrames2: frame count of a sprite, body variations of a studio model, else 1 */
int ModelFrames2(model_t *mod)
{
    int count;
    if (!mod) return 1;
    if (mod->type == mod_sprite) count = ((msprite_t *)mod->cache.data)->numframes;
    else if (mod->type == mod_studio) count = R_StudioBodyVariations(mod);
    else return 1;
    if (count < 1) return 1;
    return count;
}
