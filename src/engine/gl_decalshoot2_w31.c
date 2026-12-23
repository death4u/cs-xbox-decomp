/* gl_decalshoot2_w31.c - R_DecalShoot and the scaled variant (GoldSrc r_decal.c), agent w31: a file of its own so that
 * their tests call the original R_DecalShoot_ and R_DecalNode (tests/w31_thunks.py FORCE) */
#include "r_w31.h"

/* 053D30: R_DecalShoot: a decal by its index in the decal WAD */
void R_DecalShoot(int textureIndex, int entity, int modelIndex, float *position, int flags)
{
    R_DecalShoot_(Draw_DecalTexture(textureIndex), textureIndex, entity, modelIndex, position, flags);
}

/* 053D60: R_DecalShootScaled: as R_DecalShoot_, at a given scale (texels per world unit; -1: the surface's own) */
void R_DecalShootScaled(int textureIndex, int entity, int modelIndex, float *position, int flags, float scale)
{
    texture_t *ptexture = Draw_DecalTexture(textureIndex);
    cl_entity_t *pEnt = &cl_entities[entity];
    mnode_t *pnodes;
    vec3_t forward, right, up;

    gDecalPos[0] = position[0];
    gDecalPos[1] = position[1];
    gDecalPos[2] = position[2];
    if (!pEnt) {
        gDecalModel = 0;
        return;
    }
    gDecalModel = pEnt->model;
    if (!gDecalModel && modelIndex)
        gDecalModel = CL_GetModelByIndex(modelIndex);
    if (!gDecalModel) {
        if (sv_active)
            gDecalModel = sv_models[*(int *)(sv_edicts + entity * EDICT_SIZE + EDICT_MODELINDEX)];
        if (!gDecalModel)
            return;
    }
    if (gDecalModel->type != mod_brush || !ptexture)
        return;

    pnodes = gDecalModel->nodes;
    if (entity) {
        if (gDecalModel->firstmodelsurface) {
            gDecalPos[0] = position[0] - gDecalModel->hulls[0].clip_mins[0];
            gDecalPos[1] = position[1] - gDecalModel->hulls[0].clip_mins[1];
            gDecalPos[2] = position[2] - gDecalModel->hulls[0].clip_mins[2];
            gDecalPos[0] -= pEnt->origin[0];
            gDecalPos[1] -= pEnt->origin[1];
            gDecalPos[2] -= pEnt->origin[2];
            pnodes += gDecalModel->hulls[0].firstclipnode;
        }
        if (pEnt->angles[0] != 0 || pEnt->angles[1] != 0 || pEnt->angles[2] != 0) {
            float p0 = gDecalPos[0], p1 = gDecalPos[1], p2;
            AngleVectors(pEnt->angles, forward, right, up);
            p2 = gDecalPos[2];
            gDecalPos[0] = (xreal)p2 * forward[2] + (xreal)p1 * forward[1] + (xreal)p0 * forward[0];
            gDecalPos[1] = -((xreal)p2 * right[2] + (xreal)p1 * right[1] + (xreal)right[0] * p0);
            gDecalPos[2] = (xreal)p2 * up[2] + (xreal)up[1] * p1 + (xreal)up[0] * p0;
        }
    }

    gDecalIndex = textureIndex;
    gDecalTexture = ptexture;
    if (!(flags & FDECAL_CUSTOM))
        flags |= FDECAL_NOCLIP;
    gDecalFlags = flags;
    gDecalEntity = entity;
    gDecalSize = ptexture->width >> 1;
    if ((int)(ptexture->height >> 1) > gDecalSize)
        gDecalSize = ptexture->height >> 1;
    R_DecalNode(pnodes, scale);
}
