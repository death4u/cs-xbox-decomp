/* world_mesh_c2.c: the world as one mesh in a push buffer (cvar jcab_render_bsp; decompiled from default.xbe).
 * WorldMesh_Build runs once per map after all surfaces were added: it merges the triangles and records the draw calls.
 * WorldMesh_Draw plays the record back; only the matrix changes from frame to frame.
 * Vertex shader constants, numbered as the registers are used (GPU register = number + 96):
 *   -93 .. -90   world * view * projection, transposed
 *   -89          scale of the detail texture coordinates
 *   -88 .. -83   centre and scale that unpack the 16 bit position, texture and lightmap coordinates
 *   95           0, 1, 0.5, 255 */
#include "world_mesh_c2.h"
enum { VSC_TRANSFORM = -93, VSC_DETAILSCALE = -89, VSC_UNPACK = -88, VSC_NUMBERS = 95 };
#define SHORT_TO_UNIT 1.5259255e-05f         /* 1 / 65534 */

/* nothing bound: no shaders, no textures */
static void UnbindShadersAndTextures(void)
{
    D3DDevice_SetVertexShader(0);
    D3DDevice_SetPixelShader(NULL);
    D3DDevice_SetTexture(0, NULL);
    D3DDevice_SetTexture(1, NULL);
    D3DDevice_SetTexture(2, NULL);
    D3DDevice_SetTexture(3, NULL);
}

/* every render state that the world depends on gets a known value; leaves the 192 constant mode on */
static void SetDefaultRenderStates(void)
{
    static const struct { short state, method; int value; } simple[] = {
        {D3DRS_ALPHABLENDENABLE, 0x304, FALSE}, {D3DRS_ALPHATESTENABLE, 0x300, FALSE}, {D3DRS_SRCBLEND, 0x344, D3DBLEND_ONE}, {D3DRS_DESTBLEND, 0x348, D3DBLEND_ZERO},
        {D3DRS_ZWRITEENABLE, 0x35C, TRUE}, {D3DRS_DITHERENABLE, 0x310, FALSE}, {D3DRS_SHADEMODE, 0x37C, D3DSHADE_GOURAUD}, {D3DRS_COLORWRITEENABLE, 0x358, 0x1010101},
        {D3DRS_STENCILZFAIL, 0x374, D3DSTENCILOP_KEEP}, {D3DRS_STENCILPASS, 0x378, D3DSTENCILOP_KEEP}, {D3DRS_STENCILFUNC, 0x364, D3DCMP_ALWAYS}, {D3DRS_STENCILREF, 0x368, 0},
        {D3DRS_STENCILMASK, 0x36C, -1}, {D3DRS_STENCILWRITEMASK, 0x360, -1}, {D3DRS_STIPPLEENABLE, 0x147C, FALSE}
    };
    unsigned i;
    D3DDevice_SetShaderConstantMode(D3DSCM_96CONSTANTS);
    for (i = 0; i < sizeof(simple) / sizeof(simple[0]); i++) {
        D3DDevice_SetRenderState_Simple(0x40000 | simple[i].method, simple[i].value);     /* one argument */
        D3D__RenderState[simple[i].state] = simple[i].value;
    }
    D3D__RenderState[D3DRS_FOGENABLE] = FALSE;
    D3D__RenderState[D3DRS_WRAP0] = 0;
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    D3D__RenderState[D3DRS_SPECULARENABLE] = FALSE;
    D3D__RenderState[D3DRS_LOCALVIEWER] = TRUE;
    D3D__RenderState[D3DRS_COLORVERTEX] = TRUE;
    D3D__DirtyFlags |= DIRTY_FIXED_FUNCTION;
    D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
    D3DDevice_SetRenderState_ZEnable(TRUE);
    D3DDevice_SetRenderState_StencilEnable(FALSE);
    D3DDevice_SetRenderState_CullMode(D3DCULL_CCW);
    D3DDevice_SetRenderState_TextureFactor(0);
    D3DDevice_SetRenderState_ZBias(0);
    D3DDevice_SetRenderState_LogicOp(0);
    D3DDevice_SetRenderState_ShadowFunc(D3DCMP_NEVER);
    D3DDevice_SetRenderState_LineWidth(0);
    D3DDevice_SetRenderState_YuvEnable(FALSE);
    for (i = 0; i < 4; i++) {
        D3D__TextureState[i][D3DTSS_COLOROP] = D3DTOP_DISABLE;
        D3D__TextureState[i][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    }
    /* texture, lightmap, detail texture */
    D3D__TextureState[0][D3DTSS_ADDRESSU] = D3D__TextureState[0][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    D3D__TextureState[1][D3DTSS_ADDRESSU] = D3D__TextureState[1][D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
    D3D__TextureState[2][D3DTSS_ADDRESSU] = D3D__TextureState[2][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    D3D__DirtyFlags |= DIRTY_COMBINERS | 7;
    UnbindShadersAndTextures();
    D3DDevice_SetShaderConstantMode(D3DSCM_192CONSTANTS);
}

/* a triangle without area: makes the library send all states that it has put off */
static void DrawNothing(void)
{
    D3DDevice_SetVertexShader(D3DFVF_XYZ);
    D3DDevice_DrawVerticesUP(D3DPT_TRIANGLELIST, 3, g_zeroTriangle, sizeof(vec3_t));
    D3DDevice_KickOff(D3D__pDevice);
}

/* 1970D0: WorldMesh_Build (all world triangles into one vertex and one index buffer, a batch for every texture and lightmap;
 * then record the batches into a push buffer) */
void WorldMesh_Build(void)
{
    SurfaceNode *surfaces = g_worldSurfaces.head;
    TextureNode *textures, *texture;
    LightmapNode *lightmap;
    int numVertices = 0, numIndices = 0, numBatches = 0, firstVertex = 0, firstIndex = 0;

    SurfaceSet_EraseSubtree(&g_worldSurfaces, surfaces->parent);       /* clear() */
    surfaces->parent = surfaces;
    g_worldSurfaces.size = 0;
    surfaces->left = surfaces;
    surfaces->right = surfaces;

    textures = g_worldMeshes.head;
    for (texture = textures->left; texture != textures; WorldMeshMap_Increment(&texture)) {
        LightmapNode *lightmaps = texture->lightmaps.head;
        for (lightmap = lightmaps->left; lightmap != lightmaps; LightmapMap_Increment(&lightmap)) {
            numVertices += VECTOR_SIZE(&lightmap->mesh.vertices);
            numIndices += VECTOR_SIZE(&lightmap->mesh.indices);
            numBatches++;
        }
    }
    g_worldVertexBuffer = CreateVertexBuffer(numVertices * sizeof(brushvertex_t));
    g_worldIndexBuffer = CreateIndexBuffer(numIndices * sizeof(unsigned short));
    brushvertex_t *vertex = VertexBuffer_Lock(g_worldVertexBuffer);
    unsigned short *index = (unsigned short *)g_worldIndexBuffer->Data;
    StudioBatchVector_Reserve(&g_worldBatches, numBatches);

    for (texture = textures->left; texture != textures; WorldMeshMap_Increment(&texture)) {
        LightmapNode *lightmaps = texture->lightmaps.head;
        for (lightmap = lightmaps->left; lightmap != lightmaps; LightmapMap_Increment(&lightmap)) {
            const worldmesh_t *mesh = &lightmap->mesh;
            worldbatch_t batch;
            int i;
            if (VECTOR_SIZE(&mesh->vertices) == 0) continue;
            batch.texture = texture->texture;
            batch.lightmap = lightmap->lightmap;
            batch.firstVertex = firstVertex;
            batch.numVertices = VECTOR_SIZE(&mesh->vertices);
            batch.firstIndex = firstIndex;
            batch.numIndices = VECTOR_SIZE(&mesh->indices);
            memcpy(vertex, mesh->vertices.begin, batch.numVertices * sizeof(brushvertex_t));
            for (i = 0; i < batch.numIndices; i++)
                index[i] = mesh->indices.begin[i] + firstVertex;
            StudioBatchVector_PushBack(&g_worldBatches, (const studiobatch_t *)&batch);
            vertex += batch.numVertices;
            index += batch.numIndices;
            firstVertex += batch.numVertices;
            firstIndex += batch.numIndices;
        }
    }
    WorldMeshMap_EraseSubtree(&g_worldMeshes, textures->parent);       /* clear() */
    textures->parent = textures;
    g_worldMeshes.size = 0;
    textures->left = textures;
    textures->right = textures;

    DrawNothing();
    if (g_worldPushBuffer) return;

    /* record into a buffer that is surely large enough; only its length is used */
    SetDefaultRenderStates();
    g_worldPushBuffer = D3DDevice_CreatePushBuffer(0x80000, TRUE);
    D3DDevice_BeginPushBuffer(g_worldPushBuffer);
    WorldMesh_DrawBatches();
    D3DDevice_EndPushBuffer();
    D3DDevice_SetShaderConstantMode(D3DSCM_96CONSTANTS);
    UnbindShadersAndTextures();
    unsigned size = g_worldPushBuffer->Size + 0x4000;
    for (;;) {                               /* record again in GPU memory of that size, until everything fits */
        D3DResource_Release(g_worldPushBuffer);
        g_worldPushBuffer = NULL;
        g_worldPushBuffer = D3DDevice_CreatePushBuffer(size, FALSE);
        SetDefaultRenderStates();
        D3DDevice_KickOff(D3D__pDevice);
        D3DDevice_BeginPushBuffer(g_worldPushBuffer);
        WorldMesh_DrawBatches();
        D3DDevice_EndPushBuffer();
        if (g_worldPushBuffer->Size + 0x4000 <= size) break;
        size = g_worldPushBuffer->Size + 0x4000;
    }
    UnbindShadersAndTextures();
    D3DDevice_SetShaderConstantMode(D3DSCM_96CONSTANTS);
}

/* 197A50: VertexShader_AssembleFile (read a shader source and assemble it; *shader stays as it is if there are errors.
 * The source text is never freed) */
void VertexShader_AssembleFile(const char *filename, XGBuffer **shader)
{
    void *file = fopen(filename, "rb");
    fseek(file, 0, 2);
    int length = ftell(file);
    fseek(file, 0, 0);
    char *source = malloc(length);
    fread(source, 1, length, file);
    fclose(file);

    XGBuffer *errors = NULL, *code = NULL;
    XGAssembler assembler;
    if (XGAssembler_Assemble(&assembler, filename, source, length, NULL, &code, &errors, NULL, NULL, NULL, NULL, 0) != 0) {
        /* go through the lines of the message; whatever printed them is not in this build */
        const char *line = errors->data, *end;
        while (*line) {
            if ((end = strstr(line, "\r\n")) != NULL) line = end + 2;
            else if ((end = strstr(line, "\n\r")) != NULL) line = end + 2;
            else if ((end = strstr(line, "\n")) != NULL) line = end + 1;
            else if ((end = strstr(line, "\r")) != NULL) line = end + 1;
            else line += strlen_(line);
        }
    } else {
        if (*shader) XGBuffer_Release(&(*shader)->refCount);
        *shader = code;
    }
    if (errors) XGBuffer_Release(&errors->refCount);
}

/* the engine's lookup with its cvar: the detail texture of a texture and how often it repeats, NULL if there is none */
static void *GetDetailTexture(int texture, float *scaleS, float *scaleT)
{
    if (r_detailtextures.value != 0)
        return DetailTexture_Find(texture, scaleS, scaleT);
    if (g_detailTextureBound) {
        g_detailTextureBound = FALSE;
        g_detailTextureLast = -1;
    }
    return NULL;
}

static void SetPixelShaderProgram(const D3DPIXELSHADERDEF *def)
{
    D3DPixelShader *shader = DEVICE_PIXELSHADER(D3D__pDevice);
    shader->def = def;
    shader->_x4 = 0;
    shader->refCount = 1;
    D3DDevice_SetPixelShader(shader);
}

/* the constants that turn the packed components back: centre + component * scale */
static void SetUnpackConstants(void)
{
    const float *maxs = g_worldMaxs, *mins = g_worldMins;
    vec4_t unpack[6];
    int i;
    for (i = VERT_X; i <= VERT_Z; i++) {
        unpack[0][i] = (mins[i] + maxs[i]) * 0.5f;
        unpack[1][i] = (maxs[i] - mins[i]) * SHORT_TO_UNIT;
    }
    unpack[0][3] = 0;
    unpack[1][3] = 1;
    for (i = 0; i < 2; i++) {
        unpack[2][i] = (mins[VERT_S + i] + maxs[VERT_S + i]) * 0.5f;
        unpack[3][i] = (maxs[VERT_S + i] - mins[VERT_S + i]) * SHORT_TO_UNIT;
        unpack[4][i] = (mins[VERT_LIGHT_S + i] + maxs[VERT_LIGHT_S + i]) * 0.5f;
        unpack[5][i] = (maxs[VERT_LIGHT_S + i] - mins[VERT_LIGHT_S + i]) * SHORT_TO_UNIT;
        unpack[2][2 + i] = 0;
        unpack[3][2 + i] = 1;
        unpack[4][2 + i] = 0;
        unpack[5][2 + i] = 1;
    }
    SetVertexShaderConstant(VSC_UNPACK, unpack, 6);
}

/* 197BD0: WorldMesh_DrawBatches (one indexed triangle list per texture and lightmap; called while a push buffer is recorded) */
void WorldMesh_DrawBatches(void)
{
    vec4_t numbers = {0, 1, 0.5f, 255};
    XGL_InvalidateState();
    if (g_loadWorldShader) {
        VertexShader_AssembleFile("D:\\BSPShader.vsh", &g_worldShaderBuffer);
        g_worldShader = g_worldShaderBuffer ? g_worldShaderBuffer->data : NULL;
        g_loadWorldShader = FALSE;
    } else if (!g_worldShader)
        g_worldShader = g_BSPShader;
    if (g_worldShader) {
        D3DDevice_LoadVertexShaderProgram(g_worldShader, 0);
        D3DDevice_SelectVertexShaderDirect(g_worldVertexFormat, 0);
        D3DDevice_SetVertexShaderConstant1(VSC_NUMBERS + 96, numbers);
        SetUnpackConstants();
    } else
        D3DDevice_SetVertexShader(D3DFVF_XYZ | D3DFVF_TEX2);

    /* texture 0 times the alpha of the lightmap; the final combiner passes r0 on */
    D3DPIXELSHADERDEF lightmapped = {
        .PSAlphaInputs = {PS_COMBINERINPUTS(PS_T0 | PS_ALPHA, PS_ONE, PS_ZERO, PS_ZERO)},           /* r0.a = t0.a */
        .PSAlphaOutputs = {PS_COMBINEROUTPUTS(PS_R0, 0)},
        .PSRGBInputs = {PS_COMBINERINPUTS(PS_T0, PS_T1, PS_ZERO, PS_ZERO),                          /* r0 = t0 * t1 */
                        PS_COMBINERINPUTS(PS_R0, PS_T1 | PS_ALPHA, PS_ZERO, PS_ZERO)},              /* r0 = r0 * t1.a */
        .PSRGBOutputs = {PS_COMBINEROUTPUTS(PS_R0, 0), PS_COMBINEROUTPUTS(PS_R0, 0)},
        .PSFinalCombinerInputsABCD = PS_COMBINERINPUTS(PS_ZERO, PS_ZERO, PS_ZERO, PS_R0),
        .PSFinalCombinerInputsEFG = PS_COMBINERINPUTS(PS_ZERO, PS_ZERO, PS_R0 | PS_ALPHA, 0),
        .PSCombinerCount = 2,
        .PSTextureModes = PS_PROJECT2D | PS_PROJECT2D << 5
    };
    /* the same, then times twice the detail texture */
    D3DPIXELSHADERDEF detailed = {
        .PSAlphaInputs = {PS_COMBINERINPUTS(PS_T0 | PS_ALPHA, PS_ONE, PS_ZERO, PS_ZERO)},
        .PSAlphaOutputs = {PS_COMBINEROUTPUTS(PS_R0, 0)},
        .PSRGBInputs = {PS_COMBINERINPUTS(PS_T0, PS_T1, PS_ZERO, PS_ZERO), PS_COMBINERINPUTS(PS_R0, PS_T1 | PS_ALPHA, PS_ZERO, PS_ZERO),
                        PS_COMBINERINPUTS(PS_R0, PS_T2, PS_ZERO, PS_ZERO)},                         /* r0 = 2 * r0 * t2 */
        .PSRGBOutputs = {PS_COMBINEROUTPUTS(PS_R0, 0), PS_COMBINEROUTPUTS(PS_R0, 0), PS_COMBINEROUTPUTS(PS_R0, PS_SHIFTLEFT1)},
        .PSFinalCombinerInputsABCD = PS_COMBINERINPUTS(PS_ZERO, PS_ZERO, PS_ZERO, PS_R0),
        .PSFinalCombinerInputsEFG = PS_COMBINERINPUTS(PS_ZERO, PS_ZERO, PS_R0 | PS_ALPHA, 0),
        .PSCombinerCount = 3,
        .PSTextureModes = PS_PROJECT2D | PS_PROJECT2D << 5 | PS_PROJECT2D << 10
    };

    GL_SelectTexture(TEXTURE0_SGIS);
    xgl_texEnvMode[xgl_activeTexture] = GL_MODULATE;
    xgl_textureStagesValid = FALSE;
    GL_EnableMultitexture();
    xgl_texEnvMode[xgl_activeTexture] = GL_MODULATE;
    xgl_textureStagesValid = FALSE;
    D3DDevice_SetRenderState_Simple(0x40304, FALSE);
    D3D__RenderState[D3DRS_ALPHABLENDENABLE] = FALSE;
    D3DDevice_SetRenderState_Simple(0x40300, FALSE);
    D3D__RenderState[D3DRS_ALPHATESTENABLE] = FALSE;
    /* stage 2: the detail texture */
    DWORD *detail = D3D__TextureState[2];
    detail[D3DTSS_COLOROP] = D3DTOP_DISABLE;
    detail[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
    detail[D3DTSS_COLORARG2] = D3DTA_CURRENT;
    detail[D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    detail[D3DTSS_ALPHAARG1] = D3DTA_CURRENT;
    detail[D3DTSS_ADDRESSU] = D3DTADDRESS_WRAP;
    detail[D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    detail[D3DTSS_MAGFILTER] = D3DTEXF_ANISOTROPIC;
    detail[D3DTSS_MINFILTER] = D3DTEXF_ANISOTROPIC;
    detail[D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
    detail[D3DTSS_MAXMIPLEVEL] = 0;
    detail[D3DTSS_MAXANISOTROPY] = 4;
    D3D__DirtyFlags |= DIRTY_COMBINERS | 4;
    D3DDevice_SetStreamSource(0, g_worldVertexBuffer, sizeof(brushvertex_t));
    D3DDevice_SetIndices(g_worldIndexBuffer, 0);
    xgl_useTextureStages = FALSE;

    int texture = -1, lightmap = -1, i, numBatches = VECTOR_SIZE(&g_worldBatches);
    void *detailTexture = (void *)-1;
    for (i = 0; i < numBatches; i++) {
        const worldbatch_t *batch = (const worldbatch_t *)g_worldBatches.begin + i;
        int changed = FALSE;
        if (batch->texture != texture) {
            GL_SelectTexture(TEXTURE0_SGIS);
            GL_Bind(batch->texture);
            changed = TRUE;
        }
        if (batch->lightmap != lightmap) {
            GL_EnableMultitexture();
            GL_Bind(batch->lightmap);
            lightmap = batch->lightmap;
            changed = TRUE;
        }
        if (changed)
            XGL_ApplyTextureStages();
        if (batch->texture != texture) {
            vec4_t scale = {0, 0, 1, 1};
            void *found = GetDetailTexture(batch->texture, &scale[0], &scale[1]);
            if (found != detailTexture) {
                D3DDevice_SetTexture(2, found);
                if (found) {
                    scale[0] = (g_worldMaxs[VERT_S] - g_worldMins[VERT_S]) * scale[0] * SHORT_TO_UNIT;
                    scale[1] = (g_worldMaxs[VERT_T] - g_worldMins[VERT_T]) * scale[1] * SHORT_TO_UNIT;
                    D3DDevice_SetVertexShaderConstant1(VSC_DETAILSCALE + 96, scale);
                    SetPixelShaderProgram(&detailed);
                } else
                    SetPixelShaderProgram(&lightmapped);
                detailTexture = found;
            }
        }
        texture = batch->texture;
        D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLELIST, (unsigned)batch->numIndices / 3 * 3, (const unsigned short *)D3D__IndexData + batch->firstIndex);
    }
    xgl_useTextureStages = TRUE;
}

/* 1986E0: WorldMesh_Draw (play the recorded push buffer with the current matrix) */
void WorldMesh_Draw(void)
{
    D3DMATRIX world, view, projection, viewProjection, transform, transposed;
    int i, j;
    SetDefaultRenderStates();
    memcpy(world, D3D__pDevice->m_Transform[D3DTS_WORLD], sizeof(D3DMATRIX));
    memcpy(view, D3D__pDevice->m_Transform[D3DTS_VIEW], sizeof(D3DMATRIX));
    memcpy(projection, D3D__pDevice->m_Transform[D3DTS_PROJECTION], sizeof(D3DMATRIX));
    D3DXMatrixMultiply(viewProjection, view, projection);
    D3DXMatrixMultiply(transform, world, viewProjection);
    D3DDevice_SetShaderConstantMode(D3DSCM_192CONSTANTS);
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            transposed[i][j] = transform[j][i];
    D3DDevice_SetVertexShaderConstant4(VSC_TRANSFORM + 96, transposed[0]);
    D3DDevice_KickOff(D3D__pDevice);
    D3DDevice_RunPushBuffer(g_worldPushBuffer, NULL);
    UnbindShadersAndTextures();
    /* the push buffer has changed states without the library knowing: draw nothing with the plain position format to set them again */
    D3DDevice_LoadVertexShaderProgram(g_worldShader, 0);
    D3DDevice_SelectVertexShaderDirect(g_positionFormat, 0);
    D3DDevice_SetShaderConstantMode(D3DSCM_96CONSTANTS);
    DrawNothing();
    XGL_InvalidateState();
}
