/* brush_mesh_c2.c: brush models in vertex buffers (Xbox), and the first half of the same thing for the world.
 * All surfaces of a model with the same texture and lightmap become one batch: their polygons are cut into triangles, the vertices are
 * quantized to 16 bits between the bounds of the model, and base texture, lightmap and detail texture are drawn in one pass by a
 * vertex and a pixel shader.  Water and sky are left to the old renderer. */
#include "studio_mesh_c2.h"
GLOBAL(const DWORD, g_vsBrushDetail[]); GLOBAL(const DWORD, g_vsBrush[]);   /* 35D3A0, 35D498: with and without a detail texture */
GLOBAL(const DWORD, g_vafBrush[]);              /* 3A4EB0: vertex attributes: SHORT3 position, SHORT2 st, SHORT2 lightmap st */
GLOBAL(const float, g_brushShaderConstants[4]); /* 35D56C: 0, 0, 0, 1 */
GLOBAL(int, lightmap_textures);                 /* 6E7A04: GL texture of the first lightmap page */
char *strstr(const char *s, const char *find);
texture_t *R_TextureAnimation(msurface_t *surf);
void *DT_GetDetailTexture(int texnum, float *scaleS, float *scaleT);   /* the detail texture of a texture and its repeat rate, or NULL */
void DT_ResetTextureStage(void);
void R_SetBrushPixelShader(int detail);         /* base * lightmap (* detail) */
enum { VSC_BRUSH = 0, VSC_LIGHTMAP_ST = 3, VSC_DETAIL_ST = 9, VSC_NUMBERS = 95 };    /* constant registers */
#define HALF_SHORT 1.5259254723787308e-05f      /* 0.5 / 32767 */

static inline msurface_t *FirstSurface(const model_t *model) { return model->surfaces + model->firstmodelsurface; }

/* a size in texels as the original converts it: the int counts as unsigned */
static inline xreal UnsignedToFloat(int n)
{
    xreal f = n;
    if (n < 0)
        f += 4294967296.0;
    return f;
}

/* adds a corner of a polygon that is cut into a fan of triangles */
static inline void AddFanCorner(IndexVector *indices, int corner, int index, int *first, int *previous)
{
    if (corner == 0) {
        *first = index;
        return;
    }
    if (corner > 1) {
        IndexVector_PushBack(indices, first);
        IndexVector_PushBack(indices, previous);
        IndexVector_PushBack(indices, &index);
    }
    *previous = index;
}

/* 195770: BrushMesh_Build
 * makes the buffers and the batches of a brush model */
void BrushMesh_Build(model_t *model, brushmesh_t *mesh)
{
    BrushVertexVector vertices;
    IndexVector indices;
    IntVector batchOf;                          /* per surface: its batch, -1 as long as it has none */
    unsigned done = 0;
    int i, j, k;
    mesh->complete = TRUE;
    vertices.begin = vertices.end = vertices.capacity = NULL;
    indices.begin = indices.end = indices.capacity = NULL;
    BrushVertexVector_Reserve(&vertices, 256);
    IndexVector_Reserve(&indices, 256);
    for (k = 0; k < VERTEXSIZE; k++)
        mesh->maxs[k] = -1e20f;
    for (k = 0; k < VERTEXSIZE; k++)
        mesh->mins[k] = 1e20f;
    msurface_t *surfaces = FirstSurface(model);
    for (i = 0; i < model->nummodelsurfaces; i++) {
        if (surfaces[i].flags & SURF_NOT_IN_MESH) {
            done++;
            mesh->complete = FALSE;
            continue;
        }
        const glpoly_t *poly = surfaces[i].polys;
        for (j = 0; j < poly->numverts; j++) {
            const float *v = poly->verts[j];
            for (k = 0; k < VERTEXSIZE; k++)
                if (v[k] > mesh->maxs[k])
                    mesh->maxs[k] = v[k];
            for (k = 0; k < VERTEXSIZE; k++)
                if (v[k] < mesh->mins[k])
                    mesh->mins[k] = v[k];
        }
    }
    batchOf.begin = batchOf.end = batchOf.capacity = NULL;
    IntVector_Resize(&batchOf, model->nummodelsurfaces, -1);
    mesh->firstBatch = VECTOR_SIZE(&g_brushBatches);
    float scale[VERTEXSIZE];                    /* 32767 / size of the bounds */
    for (k = 0; k < VERTEXSIZE; k++) {
        xreal size = (xreal)mesh->maxs[k] - mesh->mins[k];
        scale[k] = size > 1e-7f ? (xreal)32767.0 / size : 0.0;
    }
    while (done < (unsigned)model->nummodelsurfaces) {     /* one batch: the first free surface and all that look like it */
        brushbatch_t batch;
        batch.texture = batch.lightmap = -1;
        for (i = 0; i < model->nummodelsurfaces; i++) {
            msurface_t *surf = &surfaces[i];
            if (surf->flags & SURF_NOT_IN_MESH || batchOf.begin[i] != -1)
                continue;
            if (batch.texture == -1) {
                batch.texture = R_TextureAnimation(surf)->gl_texturenum;
                batch.lightmap = surf->lightmaptexturenum + lightmap_textures;
                batch.firstIndex = VECTOR_SIZE(&indices);
            } else if (batch.lightmap != surf->lightmaptexturenum + lightmap_textures || batch.texture != R_TextureAnimation(surf)->gl_texturenum)
                continue;
            done++;
            batchOf.begin[i] = mesh->numBatches;
            const glpoly_t *poly = surf->polys;
            const int firstVertex = VECTOR_SIZE(&vertices);
            int first = 0, previous = 0;
            for (j = 0; j < poly->numverts; j++) {
                const float *v = poly->verts[j];
                short q[VERTEXSIZE];
                brushvertex_t vertex;
                for (k = 0; k < VERTEXSIZE; k++)
                    q[k] = (int)(((xreal)v[k] * 2 - ((xreal)mesh->maxs[k] + mesh->mins[k])) * scale[k]);
                vertex.position[0] = q[VERT_X];
                vertex.position[1] = q[VERT_Y];
                vertex.position[2] = q[VERT_Z];
                vertex.w = 0;
                vertex.st[0] = q[VERT_S];
                vertex.st[1] = q[VERT_T];
                vertex.lightmap[0] = q[VERT_LIGHT_S];
                vertex.lightmap[1] = q[VERT_LIGHT_T];
                BrushVertexVector_PushBack(&vertices, &vertex);
                AddFanCorner(&indices, j, firstVertex + j, &first, &previous);
            }
        }
        batch.numIndices = VECTOR_SIZE(&indices) - batch.firstIndex;
        if (batch.numIndices) {
            BrushVertexVector_PushBack(&g_brushBatches, &batch);
            mesh->numBatches++;
        }
    }

    const int numVertices = VECTOR_SIZE(&vertices), numIndices = VECTOR_SIZE(&indices);
    if (numVertices) {
        g_brushVertexBytes += numVertices * sizeof(brushvertex_t);
        g_brushIndexBytes += numIndices * sizeof(unsigned short);
        mesh->vertexBuffer = CreateVertexBuffer(numVertices * sizeof(brushvertex_t));
        memcpy(VertexBuffer_Lock(mesh->vertexBuffer), vertices.begin, numVertices * sizeof(brushvertex_t));
        mesh->indexBuffer = CreateIndexBuffer(numIndices * sizeof(unsigned short));
        memcpy((void *)mesh->indexBuffer->Data, indices.begin, numIndices * sizeof(unsigned short));
    }
    if (batchOf.begin)
        free(batchOf.begin);
    if (indices.begin)
        free(indices.begin);
    if (vertices.begin)
        free(vertices.begin);
}

/* the mesh of a brush model; built if there is none yet */
static inline brushmesh_t *FindOrBuildMesh(model_t *model)
{
    brushmeshentry_t *entry, added;
    BrushMesh_LowerBound(&entry, g_brushMeshes.begin, g_brushMeshes.end, (const model_t *const *)&model);
    if (entry == g_brushMeshes.end || (DWORD)model < (DWORD)entry->model) {
        brushmeshentry_t *inserted;
        memset(&added, 0, sizeof(added));       /* the original clears only the buffers, numBatches and complete */
        added.model = model;
        BrushMeshVector_Insert(&g_brushMeshes, &inserted, entry, &added);
        entry = inserted;
        BrushMesh_Build(model, &entry->mesh);
    }
    return &entry->mesh;
}

/* 196160: BrushMesh_Precache
 * makes the mesh of a brush entity's model when the map is loaded; the world itself (maps/x.bsp) has another renderer */
void BrushMesh_Precache(model_t *model)
{
    if (strstr(model->name, ".bsp") || strstr(model->name, ".BSP"))
        return;
    if (model->nummodelsurfaces && FirstSurface(model)->polys)
        FindOrBuildMesh(model);
}

/* what the vertex shader needs to know about a brush model: the registers from VSC_BRUSH on */
typedef struct {
    vec4_t center, extent;                      /* of the bounds; w = 0, 1; the extents are per unit of the shorts */
    float centerST[2], extentST[2];             /* 2 */
    float centerLight[2], extentLight[2];       /* 3: VSC_LIGHTMAP_ST */
    D3DMATRIX worldViewProjection;              /* transposed */
    vec4_t color;                               /* 8 */
} brushconstants_t;
_Static_assert(sizeof(brushconstants_t) == 0x90, "brushconstants_t");

/* 196240: BrushMesh_Draw
 * draws a brush entity of render mode normal or solid (alpha tested) from its mesh, with the matrices the caller has set up.
 * 0: done; 1: not for this renderer (another render mode); 2: done, but the model has water or sky surfaces left to draw */
int BrushMesh_Draw(cl_entity_t *ent)
{
    int result = 0, i, k;
    unsigned n;
    if (ent->curstate.rendermode != kRenderNormal && ent->curstate.rendermode != kRenderTransAlpha)
        return 1;
    XGL_InvalidateState();
    xgl_useTextureStages = FALSE;
    const brushmesh_t *mesh = FindOrBuildMesh(ent->model);
    const float *maxs = mesh->maxs, *mins = mesh->mins;
    if (!mesh->complete)
        result = 2;

    brushconstants_t c;                         /* the original also computes the inverse of the world matrix and does not use it */
    TransposedWorldViewProjection(c.worldViewProjection);
    D3DDevice_SelectVertexShaderDirect(g_vafBrush, 0);
    for (k = 0; k < 3; k++) {
        c.center[k] = ((xreal)maxs[k] + mins[k]) * 0.5;
        c.extent[k] = ((xreal)maxs[k] - mins[k]) * HALF_SHORT;
    }
    c.center[3] = 0.0f;
    c.extent[3] = 1.0f;
    for (k = 0; k < 2; k++) {
        c.centerST[k] = ((xreal)maxs[VERT_S + k] + mins[VERT_S + k]) * 0.5;
        c.extentST[k] = ((xreal)maxs[VERT_S + k] - mins[VERT_S + k]) * HALF_SHORT;
        c.centerLight[k] = ((xreal)maxs[VERT_LIGHT_S + k] + mins[VERT_LIGHT_S + k]) * 0.5;
        c.extentLight[k] = ((xreal)maxs[VERT_LIGHT_S + k] - mins[VERT_LIGHT_S + k]) * HALF_SHORT;
    }
    for (k = 0; k < 4; k++)
        c.color[k] = 1.0f;
    SetVertexShaderConstant(VSC_BRUSH, &c, sizeof(c) / sizeof(vec4_t));
    D3DDevice_SetVertexShaderConstant1(VSC_NUMBERS + 96, g_brushShaderConstants);
    D3DDevice_SetStreamSource(0, mesh->vertexBuffer, sizeof(brushvertex_t));
    D3DDevice_SetIndices(mesh->indexBuffer, 0);

    if (ent->curstate.rendermode == kRenderTransAlpha) {
        if (!r_onlyClientDraws) {
            XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            XGL_SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            XGL_SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            XGL_SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        }
        XGL_SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
        XGL_SetRenderState(D3DRS_ALPHAREF, 2);
        D3DDevice_SetRenderState_ZBias(1);
    } else {
        if (!r_onlyClientDraws)
            XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        glEnable(GL_ALPHA_TEST);
        XGL_SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
        XGL_SetRenderState(D3DRS_ALPHAREF, 127);
        D3DDevice_SetRenderState_ZBias(0);
    }

    int texture = -1, lightmap = -1;
    void *detail = (void *)-1;
    for (n = 0; n < (unsigned)mesh->numBatches; n++) {
        const brushbatch_t *batch = &g_brushBatches.begin[mesh->firstBatch + n];
        if (!batch->numIndices)
            continue;
        int changed = FALSE;
        if (texture != batch->texture) {
            GL_SelectTexture(TEXTURE0_SGIS);
            glEnable(GL_TEXTURE_2D);
            GL_Bind(batch->texture);
            changed = TRUE;
        }
        if (lightmap != batch->lightmap) {
            int width = 1, height = 1;
            float st[4];
            GL_EnableMultitexture();
            glEnable(GL_TEXTURE_2D);
            GL_Bind(batch->lightmap);
            lightmap = batch->lightmap;
            XGL_GetTexCoordScale(&width, &height);     /* the lightmaps are linear textures: coordinates in texels */
            st[0] = ((xreal)maxs[VERT_LIGHT_S] + mins[VERT_LIGHT_S]) * UnsignedToFloat(width) * 0.5;
            st[1] = ((xreal)maxs[VERT_LIGHT_T] + mins[VERT_LIGHT_T]) * UnsignedToFloat(height) * 0.5;
            st[2] = ((xreal)maxs[VERT_LIGHT_S] - mins[VERT_LIGHT_S]) * UnsignedToFloat(width) * HALF_SHORT;
            st[3] = ((xreal)maxs[VERT_LIGHT_T] - mins[VERT_LIGHT_T]) * UnsignedToFloat(height) * HALF_SHORT;
            D3DDevice_SetVertexShaderConstant1(VSC_LIGHTMAP_ST + 96, st);
            changed = TRUE;
        }
        if (changed)
            XGL_ApplyTextureStages();
        if (texture != batch->texture) {
            float st[4];
            st[0] = ((xreal)maxs[VERT_S] + mins[VERT_S]) * 0.5;
            st[1] = ((xreal)maxs[VERT_T] + mins[VERT_T]) * 0.5;
            st[2] = st[3] = 1.0f;
            void *newDetail = DT_GetDetailTexture(batch->texture, &st[2], &st[3]);
            if (detail != newDetail) {
                D3DDevice_SetTexture(2, newDetail);
                if (newDetail) {
                    st[2] = ((xreal)maxs[VERT_S] - mins[VERT_S]) * st[2] * 0.5;
                    st[3] = ((xreal)maxs[VERT_T] - mins[VERT_T]) * st[3] * 0.5;
                    D3DDevice_SetVertexShaderConstant1(VSC_DETAIL_ST + 96, st);
                    D3DDevice_LoadVertexShaderProgram(g_vsBrushDetail, 0);
                } else
                    D3DDevice_LoadVertexShaderProgram(g_vsBrush, 0);
                R_SetBrushPixelShader(newDetail != NULL);
                detail = newDetail;
            }
            texture = batch->texture;
        }
        const unsigned triangles = (unsigned)batch->numIndices / 3;
        c_polys += triangles;
        D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLELIST, triangles * 3, D3D__IndexData + batch->firstIndex * 2);
    }

    xgl_useTextureStages = TRUE;                /* back to the emulated OpenGL */
    D3DDevice_SetPixelShader(NULL);
    D3DDevice_SetVertexShader(D3DFVF_XYZ);
    for (i = 0; i < 4; i++)
        D3DDevice_SetTexture(i, NULL);
    D3DDevice_SetRenderState_ZBias(0);
    XGL_InvalidateState();
    DT_ResetTextureStage();
    GL_DisableMultitexture();
    GL_SelectTexture(TEXTURE1_SGIS);
    glDisable(GL_TEXTURE_2D);
    GL_SelectTexture(TEXTURE0_SGIS);
    glEnable(GL_TEXTURE_2D);
    return result;
}

/* 196A40: WorldMeshMap_dtor (std::map<int, std::map<int, worldmesh_t>>) */
void WorldMeshMap_dtor(StdTree *self)
{
    TextureNode *next, *head = self->head;
    WorldMeshMap_EraseRange(self, &next, head->left, head);
    if (self->head)
        free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* 196A80: SurfaceSet_dtor (std::set<msurface_t *>) */
void SurfaceSet_dtor(StdTree *self)
{
    SurfaceNode *next, *head = self->head;
    SurfaceSet_EraseRange(self, &next, head->left, head);
    if (self->head)
        free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* a surface of the world is taken once, water and sky never; TRUE: this one is new (and now marked as taken) */
static inline int TakeWorldSurface(msurface_t *surf)
{
    SurfaceNode *node;
    SurfaceSetResult result;
    if (surf->flags & SURF_NOT_IN_MESH)
        return FALSE;
    SurfaceSet_Find(&g_worldSurfaces, &node, &surf);
    if (node != g_worldSurfaces.head)
        return FALSE;
    SurfaceSet_Insert(&g_worldSurfaces, &result, &surf);
    return TRUE;
}

/* binds the lightmap of a surface and gets the factors that its texture coordinates need */
static inline void LightmapScale(const msurface_t *surf, int *width, int *height)
{
    GL_EnableMultitexture();
    GL_Bind(surf->lightmaptexturenum + lightmap_textures);
    XGL_GetTexCoordScale(width, height);
}

/* 196AC0: WorldMesh_ExpandBounds
 * first pass over the world: extends the bounds g_worldMaxs, g_worldMins by the vertices of a surface */
void WorldMesh_ExpandBounds(msurface_t *surf)
{
    int width, height, i, k;
    if (!TakeWorldSurface(surf))
        return;
    const glpoly_t *poly = surf->polys;
    R_TextureAnimation(surf);                   /* the result is not used */
    LightmapScale(surf, &width, &height);
    for (i = 0; i < poly->numverts; i++) {
        const float *v = poly->verts[i];
        const float lightS = UnsignedToFloat(width) * v[VERT_LIGHT_S];
        const xreal lightT = UnsignedToFloat(height) * v[VERT_LIGHT_T];
        for (k = 0; k < VERT_LIGHT_S; k++) {
            if (v[k] > g_worldMaxs[k])
                g_worldMaxs[k] = v[k];
            if (v[k] < g_worldMins[k])
                g_worldMins[k] = v[k];
        }
        if (lightS > g_worldMaxs[VERT_LIGHT_S])
            g_worldMaxs[VERT_LIGHT_S] = lightS;
        if (lightS < g_worldMins[VERT_LIGHT_S])
            g_worldMins[VERT_LIGHT_S] = lightS;
        if (lightT > g_worldMaxs[VERT_LIGHT_T])
            g_worldMaxs[VERT_LIGHT_T] = lightT;
        if (lightT < g_worldMins[VERT_LIGHT_T])
            g_worldMins[VERT_LIGHT_T] = lightT;
    }
}

/* 196D10: WorldMesh_ClearSurfaces
 * forgets which surfaces were taken (between the passes and for a new map): g_worldSurfaces.clear() */
void WorldMesh_ClearSurfaces(void)
{
    SurfaceNode *head = g_worldSurfaces.head;
    SurfaceSet_EraseSubtree(&g_worldSurfaces, head->parent);
    head = g_worldSurfaces.head;
    head->parent = head;
    g_worldSurfaces.size = 0;
    head->left = head;
    head->right = head;
}

/* 196D50: WorldMesh_AddSurface
 * second pass over the world: appends a surface to the mesh of its texture and lightmap.  The polygon itself also gets the
 * positions as the quantized vertices give them, so that what is still drawn from the polygons fits without cracks. */
void WorldMesh_AddSurface(msurface_t *surf)
{
    int width, height, lightmap, i, k;
    int first = 0, previous = 0;
    if (!TakeWorldSurface(surf))
        return;
    const glpoly_t *poly = surf->polys;
    const texture_t *texture = R_TextureAnimation(surf);
    lightmap = surf->lightmaptexturenum + lightmap_textures;
    worldmesh_t *mesh = LightmapMap_At(WorldMeshMap_At(&g_worldMeshes, &texture->gl_texturenum), &lightmap);
    const int firstVertex = VECTOR_SIZE(&mesh->vertices);
    LightmapScale(surf, &width, &height);
    const float scaleS = UnsignedToFloat(width), scaleT = UnsignedToFloat(height);
    for (i = 0; i < poly->numverts; i++) {
        float *v = poly->verts[i];
        const float *maxs = g_worldMaxs, *mins = g_worldMins;
        brushvertex_t vertex;
        /* x stays on the x87 stack, y and z are rounded to floats on the way */
        const xreal sumX = (xreal)mins[0] + maxs[0], sizeX = (xreal)maxs[0] - mins[0];
        const float sumY = (xreal)mins[1] + maxs[1], sizeY = (xreal)maxs[1] - mins[1];
        const float sumZ = (xreal)mins[2] + maxs[2], sizeZ = (xreal)maxs[2] - mins[2];
        vertex.position[0] = (int)(((xreal)v[0] * 2 - sumX) / sizeX * 32767.0);
        vertex.position[1] = (int)(((xreal)v[1] * 2 - sumY) / sizeY * 32767.0);
        vertex.position[2] = (int)(((xreal)v[2] * 2 - sumZ) / sizeZ * 32767.0);
        vertex.w = 1;
        for (k = 0; k < 2; k++) {
            const float *max = &maxs[VERT_S + k], *min = &mins[VERT_S + k];
            vertex.st[k] = (int)(((xreal)v[VERT_S + k] * 2 - ((xreal)*min + *max)) / ((xreal)*max - *min) * 32767.0);
        }
        for (k = 0; k < 2; k++) {
            const float *max = &maxs[VERT_LIGHT_S + k], *min = &mins[VERT_LIGHT_S + k];
            vertex.lightmap[k] = (int)(((xreal)(k ? scaleT : scaleS) * v[VERT_LIGHT_S + k] * 2 - ((xreal)*min + *max)) / ((xreal)*max - *min) * 32767.0);
        }
        v[0] = vertex.position[0] * sizeX * HALF_SHORT + sumX * 0.5;
        v[1] = (xreal)vertex.position[1] * sizeY * HALF_SHORT + (xreal)sumY * 0.5;
        v[2] = (xreal)vertex.position[2] * sizeZ * HALF_SHORT + (xreal)sumZ * 0.5;
        BrushVertexVector_PushBack(&mesh->vertices, &vertex);
        AddFanCorner(&mesh->indices, i, firstVertex + i, &first, &previous);
    }
}
