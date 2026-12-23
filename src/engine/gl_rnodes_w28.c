/* gl_rnodes_w28.c - R_DrawWorldNodes, agent w28: a file of its own so that its test calls the original
 * R_WalkLeafSurfaces and R_RecursiveWorldNode */
#define W28_DEFINES_R_DrawWorldNodes
#include "r_w28.h"

/* 051ED0: R_DrawWorldNodes (esi = node): with jcab_render_bsp the world is first drawn as the prebuilt mesh (built
 * on the first frame from every leaf surface: bounds, then the surface list), then the BSP walk */
void R_DrawWorldNodes(mnode_t *node)
{
    if (jcab_render_bsp_value != 0) {
        if (!r_worldMeshBuilt) {
            r_leafSurfaceFunc = WorldMesh_ExpandBounds;
            R_WalkLeafSurfaces(node);
            WorldMesh_ClearSurfaces();
            r_leafSurfaceFunc = WorldMesh_AddSurface;
            R_WalkLeafSurfaces(node);
            WorldMesh_Build();
            r_worldMeshBuilt = 1;
        }
        WorldMesh_Draw();
    }
    R_RecursiveWorldNode(node);
}
