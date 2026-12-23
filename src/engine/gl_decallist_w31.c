/* gl_decallist_w31.c - the decal list of a saved game (GoldSrc r_decal.c), agent w31 */
#define W31_DEFINES_DecalListAdd
#include "r_w31.h"

/* 053640: DecalListAdd (eax = pList, esi = count): the new entry pList[count] kept unless an entry of the same
 * texture and entity lies within 2 units; returns the new count */
int DecalListAdd(decallist_t *pList, int count)
{
    decallist_t *pdecal = pList + count;
    int i;

    for (i = 0; i < count; i++) {
        if (pdecal->name == pList[i].name && pdecal->entityIndex == pList[i].entityIndex) {
            xreal dx = (xreal)pdecal->position[0] - pList[i].position[0];
            xreal dy = (xreal)pdecal->position[1] - pList[i].position[1];
            xreal dz = (xreal)pdecal->position[2] - pList[i].position[2];
            if (R_sqrt(dx * dx + dy * dy + dz * dz) < 2.0f)
                return count;
        }
    }
    return count + 1;
}

/* 0536B0: DecalDepthCompare: qsort order, the deepest first */
int DecalDepthCompare(const void *a, const void *b)
{
    const decallist_t *d1 = a, *d2 = b;

    if (d1->depth > d2->depth)
        return -1;
    if (d1->depth < d2->depth)
        return 1;
    return 0;
}

/* 0536D0: DecalListCreate: every saveable decal of the pool (texture, entity, position, depth in its surface's list),
 * duplicates dropped, sorted by depth; returns the count */
int DecalListCreate(decallist_t *pList)
{
    int total = 0, depth;
    decal_t *pdecal, *pd;

    if (cl_worldmodel) {
        for (pdecal = gDecalPool; pdecal < &gDecalPool[MAX_DECALS]; pdecal++) {
            if (!pdecal->psurface || (pdecal->flags & FDECAL_DONTSAVE))
                continue;
            depth = 0;
            for (pd = pdecal->psurface->pdecals; pd && pd != pdecal; pd = pd->pnext)
                depth++;
            pList[total].depth = depth;
            pList[total].flags = (byte)pdecal->flags;
            pList[total].entityIndex = R_DecalGetPosition(pdecal, pList[total].position);
            pList[total].name = Draw_DecalTexture(pdecal->texture);
            total = DecalListAdd(pList, total);
        }
    }
    qsort(pList, total, sizeof(decallist_t), DecalDepthCompare);
    return total;
}
