/* studio_mesh_c2.c: studio models in vertex buffers (Xbox).  When a model is loaded, StudioMesh_Build turns the triangle strips and
 * fans of all its body parts into one vertex and one index buffer; StudioMesh_Draw draws one model of a body part from them: a vertex
 * shader does the bone transform, the lighting and the chrome coordinates that R_StudioDrawPoints computes on the PC. */
#include "studio_mesh_c2.h"
GLOBAL(const DWORD, g_vsStudio[]); GLOBAL(const DWORD, g_vsStudioChrome[]);   /* 35D580, 35D928: vertex shader programs */
GLOBAL(const DWORD, g_vafStudio[]);             /* 3A4FB0: vertex attributes: 3 x D3DVSDT_NORMPACKED3 of stream 0 */
/* the lighting of the current model (gl_studio.c) */
#define MAXLOCALLIGHTS 3
GLOBAL(int, g_ForcedFaceFlags);                 /* 69DFC4 */
GLOBAL(float, r_ambientlight); GLOBAL(float, r_shadelight);   /* 69DFC0, 6A384C: 0 .. 255 */
GLOBAL(vec3_t, r_colormix); GLOBAL(vec3_t, r_plightvec);      /* 6E7AE0, 69DFE0 */
GLOBAL(int, numlights);                         /* 6A3844 */
GLOBAL(const float *, locallight[MAXLOCALLIGHTS]);   /* 69DFD0: dlight_t *, of which only the origin is used */
GLOBAL(float, locallightR2[MAXLOCALLIGHTS]);    /* 6A0800 */
GLOBAL(int, locallightcolor[MAXLOCALLIGHTS][3]);     /* 6A3860: 0 .. 1023 */
GLOBAL(matrix3x4_t, g_bonetransform[MAXSTUDIOBONES]);   /* 6A61E0 */
/* numbers that the vertex shaders need: a polynomial for the chrome coordinates; 0, 1, 0.5; 511 turns the packed bone constant of a
 * vertex back into an integer.  The original fills them in at the first draw. */
GLOBAL(int, s_shaderConstantsReady); GLOBAL(float, s_shaderConstants[2][4]);   /* 5D34D0, 5BDA70 */

/* constant registers of the vertex shaders */
enum { VSC_MODEL = -96, VSC_BONES = -80, VSC_BONES_2 = -35, VSC_VIEW = 91, VSC_NUMBERS = 94 };
#define BONES_BEFORE_VIEWPORT 14                /* registers -38 and -37 hold D3D's viewport scale and offset: the bones go around them */

static inline const mstudiomodel_t *StudioModel(const studiohdr_t *header, int bodypart, int model)
{
    const mstudiobodyparts_t *part = (const mstudiobodyparts_t *)((const byte *)header + header->bodypartindex) + bodypart;
    return (const mstudiomodel_t *)((const byte *)header + part->modelindex) + model;
}

static inline int NumModels(const studiohdr_t *header, int bodypart)
{
    return ((const mstudiobodyparts_t *)((const byte *)header + header->bodypartindex) + bodypart)->nummodels;
}

/* 193C30: StudioMesh_ExpandBounds
 * extends mesh->maxs and mins by the positions and the texture coordinates (0 .. 1) of one model of a body part */
void StudioMesh_ExpandBounds(const studiohdr_t *header, int bodypart, int model, studiomesh_t *mesh)
{
    const byte *base = (const byte *)header;
    const mstudiotexture_t *textures = (const mstudiotexture_t *)(base + header->textureindex);
    const short *skinref = (const short *)(base + header->skinindex);
    const mstudiomodel_t *submodel = StudioModel(header, bodypart, model);
    int texture, i, k;
    for (texture = 0; texture < header->numtextures; texture++) {
        const float scaleS = (xreal)1.0 / textures[texture].width, scaleT = (xreal)1.0 / textures[texture].height;
        const vec3_t *vertices = (const vec3_t *)(base + submodel->vertindex);
        const mstudiomesh_t *pmesh = (const mstudiomesh_t *)(base + submodel->meshindex);
        for (i = submodel->nummesh; i > 0; i--, pmesh++) {
            if (skinref[pmesh->skinref] != texture)
                continue;
            const short *cmd = (const short *)(base + pmesh->triindex);
            int count;
            while ((count = *cmd++) != 0) {
                if (count < 0)
                    count = -count;
                for (; count > 0; count--, cmd += 4) {
                    const mstudiotrivert_t *v = (const mstudiotrivert_t *)cmd;
                    float value[5];
                    VectorCopy(vertices[v->vertindex], value);
                    value[3] = (xreal)v->s * scaleS;
                    value[4] = (xreal)v->t * scaleT;
                    for (k = 0; k < 5; k++)
                        if (value[k] > mesh->maxs[k])
                            mesh->maxs[k] = value[k];
                    for (k = 0; k < 5; k++)
                        if (value[k] < mesh->mins[k])
                            mesh->mins[k] = value[k];
                }
            }
        }
    }
}

static inline int SameVertex(const studiovertexkey_t *a, const studiovertexkey_t *b)
{
    return a->vert.vertindex == b->vert.vertindex && a->vert.normindex == b->vert.normindex && a->vert.s == b->vert.s && a->vert.t == b->vert.t
        && a->texture == b->texture && a->bone == b->bone;
}

/* 193E80: StudioMesh_BuildModel
 * appends one model of a body part to the vertices and indices: one batch per texture, the strips and fans cut into triangles,
 * equal vertices shared.  keys: what the vertices were made of; sorted: their numbers in the order of the keys. */
void StudioMesh_BuildModel(int bodypart, const studiohdr_t *header, int model, studiomesh_t *mesh, StudioVertexVector *vertices, IndexVector *indices, StudioVertexKeyVector *keys, const studiovertexkeyless_t *less, IntVector *sorted)
{
    const byte *base = (const byte *)header;
    const mstudiotexture_t *textures = (const mstudiotexture_t *)(base + header->textureindex);
    const short *skinref = (const short *)(base + header->skinindex);
    const int numtextures = header->numtextures;
    const mstudiomodel_t *submodel = StudioModel(header, bodypart, model);
    int texture, i, j, k;
    mesh->firstBatch = VECTOR_SIZE(&g_studioBatches);
    for (texture = 0; texture < numtextures; texture++) {
        const int firstIndex = VECTOR_SIZE(indices);
        int boneSlot[256], bones[256], numBones = 0;     /* bone -> place in the constants, and back */
        memset(boneSlot, 0xFF, sizeof(boneSlot));
        const int nummesh = submodel->nummesh;
        const mstudiomesh_t *meshes = (const mstudiomesh_t *)(base + submodel->meshindex);
        const byte *vertbone = base + submodel->vertinfoindex;
        const vec3_t *positions = (const vec3_t *)(base + submodel->vertindex), *normals = (const vec3_t *)(base + submodel->normindex);
        const mstudiotexture_t *ptexture = &textures[texture];
        const float scaleS = (xreal)1.0 / ptexture->width, scaleT = (xreal)1.0 / ptexture->height;
        float scale[5];                         /* 1 / size of the bounds */
        for (k = 0; k < 5; k++) {
            xreal size = (xreal)mesh->maxs[k] - mesh->mins[k];
            scale[k] = size > 1e-7 ? 1.0 / size : 0.0;
        }
        for (i = 0; i < nummesh; i++) {
            if (skinref[meshes[i].skinref] != texture)
                continue;
            const short *cmd = (const short *)(base + meshes[i].triindex);
            int count;
            while ((count = *cmd++) != 0) {
                const int fan = count < 0;
                int first = 0, previous = 0;    /* the two earlier vertices of the next triangle */
                if (fan)
                    count = -count;
                for (j = 0; j < count; j++, cmd += 4) {
                    studiovertexkey_t key, *found;
                    int *where;
                    key.vert = *(const mstudiotrivert_t *)cmd;
                    key.texture = texture;
                    key.bone = vertbone[key.vert.vertindex];
                    key.index = VECTOR_SIZE(vertices);
                    StudioVertexKey_LowerBound(&where, sorted->begin, sorted->end, less->keys, &key);
                    if (where != sorted->end && SameVertex(&key, &less->keys->begin[*where]))
                        found = &keys->begin[*where];
                    else {                      /* a new vertex */
                        int number = VECTOR_SIZE(keys), constant;
                        PtrVector_InsertN(sorted, where, 1, &number);
                        StudioVertexKeyVector_PushBack(keys, &key);
                        found = keys->end - 1;
                        if (boneSlot[key.bone] == -1) {
                            boneSlot[key.bone] = numBones;
                            bones[numBones++] = key.bone;
                        }
                        constant = boneSlot[key.bone] * 3;
                        if (boneSlot[key.bone] >= BONES_BEFORE_VIEWPORT)
                            constant += 3;
                        const float *position = positions[key.vert.vertindex], *normal = normals[key.vert.normindex];
                        const float *maxs = mesh->maxs, *mins = mesh->mins;
                        studiomeshvertex_t vertex;
                        int x, y, z;
                        y = (int)(((xreal)position[1] * 2 - ((xreal)mins[1] + maxs[1])) * scale[1] * 1023.0);
                        z = (int)(((xreal)position[2] * 2 - ((xreal)mins[2] + maxs[2])) * scale[2] * 511.0);
                        x = (int)(((xreal)position[0] * 2 - ((xreal)mins[0] + maxs[0])) * scale[0] * 1023.0);
                        vertex.position = PACK_NORMAL3(x, y, z);
                        y = (int)((xreal)normal[1] * 1023.0);
                        z = (int)((xreal)normal[2] * 511.0);
                        x = (int)((xreal)normal[0] * 1023.0);
                        vertex.normal = PACK_NORMAL3(x, y, z);
                        y = (int)(((xreal)key.vert.t * scaleT * 2 - ((xreal)mins[4] + maxs[4])) * scale[4] * 1023.0);
                        x = (int)(((xreal)key.vert.s * scaleS * 2 - ((xreal)mins[3] + maxs[3])) * scale[3] * 1023.0);
                        vertex.st = PACK_NORMAL3(x, y, constant);
                        StudioVertexVector_PushBack(vertices, &vertex);
                    }
                    const int index = found->index;
                    if (j == 0)
                        first = index;
                    else if (j == 1)
                        previous = index;
                    else {
                        const int swap = !fan && (j & 1);   /* every other triangle of a strip is wound the other way */
                        IndexVector_PushBack(indices, swap ? &previous : &first);
                        IndexVector_PushBack(indices, swap ? &first : &previous);
                        IndexVector_PushBack(indices, &index);
                        if (!fan)
                            first = previous;
                        previous = index;
                    }
                }
            }
        }
        studiobatch_t batch;
        batch.firstIndex = firstIndex;
        batch.numIndices = VECTOR_SIZE(indices) - firstIndex;
        if (batch.numIndices) {
            batch.texture = ptexture->index;
            batch.flags = ptexture->flags;
            batch.firstBone = VECTOR_SIZE(&g_studioBatchBones);
            batch.numBones = numBones;
            IntVector_InsertRange(&g_studioBatchBones, g_studioBatchBones.end, bones, bones + numBones, numtextures);
            StudioBatchVector_PushBack(&g_studioBatches, &batch);
            mesh->numBatches++;
        }
    }
}

static inline int StudioMeshKeyLess(const studiomeshkey_t *a, const studiomeshkey_t *b)
{
    if (a->bodypart != b->bodypart)
        return a->bodypart < b->bodypart;
    if (a->model != b->model)
        return a->model < b->model;
    return (DWORD)a->header < (DWORD)b->header;
}

/* 1948C0: StudioMesh_Build
 * makes the vertex buffer, the index buffer and the g_studioMeshes entries of a studio model that was just loaded */
void StudioMesh_Build(const studiohdr_t *header)
{
    studiomesh_t mesh;
    StudioVertexKeyVector keys;
    IntVector sorted;
    StudioVertexVector vertices;
    IndexVector indices;
    studiovertexkeyless_t less;
    int k, bodypart, model;
    mesh.vertexBuffer = NULL;
    mesh.indexBuffer = NULL;
    mesh.numBatches = 0;
    for (k = 0; k < 5; k++) {
        mesh.maxs[k] = -1e20f;
        mesh.mins[k] = 1e20f;
    }
    /* all models of the file share the bounds */
    for (bodypart = 0; bodypart < header->numbodyparts; bodypart++)
        for (model = 0; model < NumModels(header, bodypart); model++)
            StudioMesh_ExpandBounds(header, bodypart, model, &mesh);
    less.keys = &keys;
    keys.begin = keys.end = keys.capacity = NULL;
    sorted.begin = sorted.end = sorted.capacity = NULL;
    vertices.begin = vertices.end = vertices.capacity = NULL;
    indices.begin = indices.end = indices.capacity = NULL;
    StudioVertexVector_Reserve(&vertices, 256);
    IndexVector_Reserve(&indices, 256);

    const int numSorted = VECTOR_SIZE(&g_studioMeshes);     /* the entries added here come behind them, sorted at the end */
    for (bodypart = 0; bodypart < header->numbodyparts; bodypart++)
        for (model = 0; model < NumModels(header, bodypart); model++) {
            studiomeshkey_t key = {bodypart, model, header};
            studiomeshentry_t *entry, *end = g_studioMeshes.begin + numSorted;
            StudioMesh_LowerBound(&entry, g_studioMeshes.begin, end, &key);
            if (entry == end || StudioMeshKeyLess(&key, &entry->key)) {
                studiomeshentry_t added;
                int number = VECTOR_SIZE(&g_studioMeshes);
                added.key = key;
                added.mesh = mesh;
                StudioMeshVector_InsertN(&g_studioMeshes, g_studioMeshes.end, 1, &added);
                entry = g_studioMeshes.begin + number;
            } else
                entry->mesh = mesh;          /* loaded again at the same address */
            StudioMesh_BuildModel(bodypart, header, model, &entry->mesh, &vertices, &indices, &keys, &less, &sorted);
        }
    StudioMesh_Sort(g_studioMeshes.begin, g_studioMeshes.end, g_studioMeshes.end - g_studioMeshes.begin);

    const int numVertices = VECTOR_SIZE(&vertices), numIndices = VECTOR_SIZE(&indices);
    if (numVertices) {
        g_studioVertexBytes += numVertices * sizeof(studiomeshvertex_t);
        g_studioIndexBytes += numIndices * sizeof(unsigned short);
        mesh.vertexBuffer = CreateVertexBuffer(numVertices * sizeof(studiomeshvertex_t));
        memcpy(VertexBuffer_Lock(mesh.vertexBuffer), vertices.begin, numVertices * sizeof(studiomeshvertex_t));
        mesh.indexBuffer = CreateIndexBuffer(numIndices * sizeof(unsigned short));
        memcpy((void *)mesh.indexBuffer->Data, indices.begin, numIndices * sizeof(unsigned short));
    }
    for (bodypart = 0; bodypart < header->numbodyparts; bodypart++)
        for (model = 0; model < NumModels(header, bodypart); model++) {
            studiomeshkey_t key = {bodypart, model, header};
            studiomeshentry_t *entry;
            StudioMesh_LowerBound(&entry, g_studioMeshes.begin, g_studioMeshes.end, &key);
            entry->mesh.vertexBuffer = mesh.vertexBuffer;
            entry->mesh.indexBuffer = mesh.indexBuffer;
        }
    if (indices.begin)
        free(indices.begin);
    if (vertices.begin)
        free(vertices.begin);
    if (sorted.begin)
        free(sorted.begin);
    if (keys.begin)
        free(keys.begin);
}

/* what the vertex shaders need to know about the model: the registers from VSC_MODEL on */
typedef struct {
    vec4_t center, extent;                      /* of the bounds; w = 0, 1 */
    float centerST[2], extentST[2];
    D3DMATRIX worldViewProjection;              /* transposed */
    float ambientAndShade, ambient, twoThirds, oneThird;   /* light 0 .. 1; the constants wrap the light around the model (lambert) */
    vec4_t color, lightDirection;               /* w = 1 */
    struct { vec3_t origin; float radius2; vec3_t color; float zero; } lights[MAXLOCALLIGHTS];
} studioconstants_t;
_Static_assert(sizeof(studioconstants_t) == 0x100, "studioconstants_t");

/* 194E80: StudioMesh_Draw
 * draws one model of a body part with the bones and the lighting that the renderer has set up; FALSE: it has no mesh */
bool_t StudioMesh_Draw(int bodypart, int model, const studiohdr_t *header)
{
    studiomeshkey_t key = {bodypart, model, header};
    studiomeshentry_t *entry, *end = g_studioMeshes.end;
    D3DMATRIX inverse;
    float view[2][4];
    studioconstants_t c;
    int i, k;
    unsigned n, j;
    StudioMesh_LowerBound(&entry, g_studioMeshes.begin, end, &key);
    if (entry == end || StudioMeshKeyLess(&key, &entry->key))
        return FALSE;
    const studiomesh_t *mesh = &entry->mesh;
    D3DXMatrixInverse(inverse, NULL, D3D__pDevice->m_Transform[D3DTS_WORLD]);   /* the model view matrix: bones are in world space */
    TransposedWorldViewProjection(c.worldViewProjection);

    D3DDevice_SetShaderConstantMode(D3DSCM_192CONSTANTS);
    for (k = 0; k < 3; k++) {
        view[0][k] = inverse[3][k];          /* position of the eye */
        view[1][k] = inverse[k][0];          /* for the chrome coordinates */
    }
    view[0][3] = view[1][3] = 1.0f;
    SetVertexShaderConstant(VSC_VIEW, view, 2);
    if (!(s_shaderConstantsReady & 1)) {
        s_shaderConstantsReady |= 1;
        s_shaderConstants[0][0] = 1.04f;
        s_shaderConstants[0][1] = -1.88f;
        s_shaderConstants[0][2] = 1.84f;
        s_shaderConstants[0][3] = 0.0f;
        s_shaderConstants[1][0] = 0.0f;
        s_shaderConstants[1][1] = 1.0f;
        s_shaderConstants[1][2] = 0.5f;
        s_shaderConstants[1][3] = 511.0f;
    }
    SetVertexShaderConstant(VSC_NUMBERS, s_shaderConstants, 2);
    D3DDevice_SelectVertexShaderDirect(g_vafStudio, 0);

    for (k = 0; k < 3; k++) {
        c.center[k] = ((xreal)mesh->maxs[k] + mesh->mins[k]) * 0.5;
        c.extent[k] = ((xreal)mesh->maxs[k] - mesh->mins[k]) * 0.5;
        c.color[k] = r_colormix[k];
        c.lightDirection[k] = r_plightvec[k];
    }
    c.center[3] = 0.0f;
    c.extent[3] = c.color[3] = c.lightDirection[3] = 1.0f;
    for (k = 0; k < 2; k++) {
        c.centerST[k] = ((xreal)mesh->maxs[3 + k] + mesh->mins[3 + k]) * 0.5;
        c.extentST[k] = ((xreal)mesh->maxs[3 + k] - mesh->mins[3 + k]) * 0.5;
    }
    c.ambientAndShade = ((xreal)r_ambientlight + r_shadelight) * 0.003921568859368563f;   /* 1 / 255 */
    c.ambient = r_ambientlight * 0.003921568859368563f;
    c.twoThirds = 0.6666667f;
    c.oneThird = 0.33333334f;
    memset(c.lights, 0, sizeof(c.lights));
    for (i = 0; i < numlights; i++) {
        VectorCopy(locallight[i], c.lights[i].origin);
        c.lights[i].radius2 = locallightR2[i];
        for (k = 0; k < 3; k++)
            c.lights[i].color[k] = (xreal)locallightcolor[i][k] * 0.0009775171056389809f;   /* 1 / 1023 */
        c.lights[i].zero = 0.0f;
    }
    SetVertexShaderConstant(VSC_MODEL, &c, sizeof(c) / sizeof(vec4_t));
    D3DDevice_SetStreamSource(0, mesh->vertexBuffer, sizeof(studiomeshvertex_t));
    D3DDevice_SetIndices(mesh->indexBuffer, 0);

    GL_SelectTexture(TEXTURE1_SGIS);
    glDisable(GL_TEXTURE_2D);
    for (n = 0; n < (unsigned)mesh->numBatches; n++) {
        const studiobatch_t *batch = &g_studioBatches.begin[mesh->firstBatch + n];
        if (!batch->numIndices)
            continue;
        const int flags = batch->flags | g_ForcedFaceFlags;
        D3DDevice_LoadVertexShaderProgram(flags & STUDIO_NF_CHROME ? g_vsStudioChrome : g_vsStudio, 0);
        for (j = 0; j < (unsigned)batch->numBones; j++) {
            int bone = g_studioBatchBones.begin[batch->firstBone + j];
            SetVertexShaderConstant(j < BONES_BEFORE_VIEWPORT ? VSC_BONES + 3 * j : VSC_BONES_2 + 3 * (j - BONES_BEFORE_VIEWPORT), g_bonetransform[bone], 3);
        }
        GL_SelectTexture(TEXTURE0_SGIS);
        glEnable(GL_TEXTURE_2D);
        GL_Bind(batch->texture);
        XGL_ApplyTextureStages();
        const unsigned triangles = (unsigned)batch->numIndices / 3;
        c_polys += triangles;
        if (flags & STUDIO_NF_MASKED) {
            if (!r_onlyClientDraws)
                XGL_SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
            XGL_SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
            XGL_SetRenderState(D3DRS_ALPHAREF, 127);
        } else
            glDisable(GL_ALPHA_TEST);
        if (!r_onlyClientDraws)
            XGL_SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLELIST, triangles * 3, D3D__IndexData + batch->firstIndex * 2);
    }
    D3DDevice_SetShaderConstantMode(D3DSCM_96CONSTANTS);
    D3DDevice_SetVertexShader(D3DFVF_XYZ);
    GL_SelectTexture(TEXTURE0_SGIS);
    XGL_InvalidateState();
    return TRUE;
}
