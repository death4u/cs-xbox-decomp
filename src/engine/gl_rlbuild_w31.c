/* gl_rlbuild_w31.c - GL_BuildLightmaps (GoldSrc gl_rsurf.c), agent w31: a file of its own so that its test calls the
 * original AllocBlock and BuildSurfaceDisplayList (tests/w31_thunks.py FORCE) */
#include "r_w31.h"

static int GL_IsLightmappedSurface(msurface_t *surf)
{
    if (surf->flags & (SURF_DRAWTURB | SURF_DRAWSKY))
        return 0;
    if ((surf->flags & SURF_DRAWTILED) && (surf->texinfo->flags & TEX_SPECIAL))
        return 0;
    return 1;
}

/* GL_SelectTexture (046970), inlined */
static void GL_SelectTexture_w31(int target)
{
    qglSelectTextureSGIS(target);
    if (target != oldtarget) {
        cnttextures[oldtarget - gl_texture0] = currenttexture;
        currenttexture = cnttextures[target - gl_texture0];
        oldtarget = target;
    }
}

/* 0529C0: GL_BuildLightmaps: at map load, every surface of every brush model gets its place in a lightmap page and
 * its polygon (one block for all, on g_surfacePolyBlocks).  Each page then comes from the map's .xpr ("lightmapsN");
 * only when the .xpr lacks one are the lightmaps built from the light samples (all pages at once, in a temporary
 * 8 MB buffer) and uploaded.  Last, the brush models of the precache list get their meshes (BrushMesh_Precache).
 * PORT: the shipped .xpr pages are too dark in places (docs/CARRYOVER.md): the Vita build re-encodes every page from
 * surf->samples here, i.e. takes the "not in the .xpr" branch for every page (GL_LoadXboxTexture result ignored). */
extern unsigned g_lightCacheGen;                /* gl_rlight_w22.c (p4): a new world empties the light-lookup cache */
void GL_BuildLightmaps(void)
{
    char name[16];
    model_t *m;
    msurface_t *surf;
    memblock_t *block;
    byte *cursor;
    int i, j, size;

    g_lightCacheGen++;
    memset(allocated, 0, sizeof(allocated));
    r_framecount = 1;
    if (!lightmap_textures) {
        lightmap_textures = xpr_numtextures;
        xpr_numtextures += MAX_LIGHTMAPS;
    }
    gl_lightmap_format = GL_RGBA;
    lightmap_bytes = 4;
    r_lightmapSampleBytes = 4;
    if (gl_monolights.value == 0)
        r_lightmapSampleBytes = 3;

    /* the memory for all the polygons */
    size = 0;
    for (j = 1; j < 512; j++) {
        m = cl_model_precache[j];
        if (!m)
            break;
        if (m->name[0] == '*' || !m->numsurfaces)
            continue;
        m = CL_GetModelByIndex(j);
        r_pcurrentvertbase = m->vertexes;
        currentmodel = m;
        for (i = 0; i < m->numsurfaces; i++)
            if (!(m->surfaces[i].flags & SURF_DRAWTURB))
                size += m->surfaces[i].numedges * VERTEXSIZE * sizeof(float) + sizeof(glpoly_t);
    }
    block = malloc(size + sizeof(memblock_t));
    if (block) {
        block->prev = 0;
        block->next = 0;
        block->size = size;
        block->user = 0;
    }
    memset(block + 1, 0, size);
    X_AddBlockToListTail(block, &g_surfacePolyBlocks);
    cursor = (byte *)(block + 1);

    for (j = 1; j < 512; j++) {
        m = cl_model_precache[j];
        if (!m)
            break;
        if (m->name[0] == '*' || !m->numsurfaces)
            continue;
        m = CL_GetModelByIndex(j);
        r_pcurrentvertbase = m->vertexes;
        currentmodel = m;
        for (i = 0; i < m->numsurfaces; i++) {
            surf = &m->surfaces[i];
            if (GL_IsLightmappedSurface(surf))
                surf->lightmaptexturenum = AllocBlock((surf->extents[0] >> 4) + 1, (surf->extents[1] >> 4) + 1,
                                                      &surf->light_s, &surf->light_t);
            surf = &m->surfaces[i];
            if (!(surf->flags & SURF_DRAWTURB))
                BuildSurfaceDisplayList(surf, &cursor);
        }
    }

    if (!gl_texsort && gl_mtexable)
        GL_SelectTexture_w31(gl_texture1);

    numgltextures = lightmap_textures;
    for (i = 0; i < MAX_LIGHTMAPS; i++) {
        if (!allocated[i][0])
            break;
        lightmap_modified[i] = 0;
        sprintf(name, "lightmaps%d", i);
        GL_Bind_inline(lightmap_textures + i);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_F);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_F);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_F);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_F);
        if (GL_LoadXboxTexture(name, 0, 4, lightmap_textures + i, lightmap_textures + i) != -1)
            continue;
        for (j = 0; (gl_lasttexturename[j] = name[j]) != 0; j++)
            ;
        if (!lightmaps) {
            lightmaps = malloc(MAX_LIGHTMAPS * BLOCK_WIDTH * BLOCK_HEIGHT * 4);
            memset(lightmaps, 0, MAX_LIGHTMAPS * BLOCK_WIDTH * BLOCK_HEIGHT * 4);
            for (j = 1; j < 512; j++) {
                int k;
                m = cl_model_precache[j];
                if (!m)
                    break;
                if (m->name[0] == '*' || !m->numsurfaces)
                    continue;
                if (m->needload == 1) {     /* CL_GetModelByIndex, inlined */
                    if (fs_precache_timings.value != 0) {
                        Sys_FloatTime();
                        Mod_LoadModel(m, 0, 0);
                        Sys_FloatTime();
                    } else {
                        Mod_LoadModel(m, 0, 0);
                    }
                }
                m = cl_model_precache[j];
                r_pcurrentvertbase = m->vertexes;
                currentmodel = m;
                for (k = 0; k < m->numsurfaces; k++) {
                    surf = &m->surfaces[k];
                    if (GL_IsLightmappedSurface(surf))
                        R_BuildLightMap(surf, lightmaps + ((surf->lightmaptexturenum * BLOCK_HEIGHT + surf->light_t)
                                                           * BLOCK_WIDTH + surf->light_s) * lightmap_bytes,
                                        BLOCK_WIDTH * lightmap_bytes);
                }
            }
        }
        qglTexImage2D(GL_TEXTURE_2D, 0, 9, BLOCK_WIDTH, BLOCK_HEIGHT, 0, gl_lightmap_format, GL_UNSIGNED_BYTE,
                      lightmaps + lightmap_bytes * i * BLOCK_WIDTH * BLOCK_HEIGHT);
        if (!loadscreen_off) {
            if (loadscreen_count < 0)
                loadscreen_count = 0;
            loadscreen_count++;
            if (loadscreen_count > loadscreen_max)
                loadscreen_max = loadscreen_count;
            LoadScreen_Progress(name, loadscreen_count, 1.0f);
        }
    }

    if (!gl_texsort && gl_mtexable)
        GL_SelectTexture_w31(gl_texture0);

    for (j = 1; j < 512; j++) {
        m = cl_model_precache[j];
        if (!m)
            break;
        if (m->type == mod_brush && m->numsurfaces && !strstr(m->name, ".bsp") && !strstr(m->name, ".BSP"))
            BrushMesh_Precache(m);
    }
    if (lightmaps)
        free(lightmaps);
    lightmaps = 0;
}
