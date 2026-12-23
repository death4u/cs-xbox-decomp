/* gl_refrag_w16.c - entity fragments and light styles of the renderer (GoldSrc gl_refrag.c / gl_rlight.c),
 * from 0x04B4D0, agent w16. */
#include "model_w10.h"
#include "w16_test_redirect.h"

#define MAX_VISEDICTS 512
#define MAX_LIGHTSTYLES 64
#define ET_FRAGMENTED 4
/* the client's entity: only the fields used here (cl_entity_c2.h has the client DLL's view of the same struct) */
typedef struct {
    byte _x0[0x70C];
    model_t *model;                 /* +70C */
    byte _x710[0x71C - 0x710];
    int visframe;                   /* +71C */
    byte _x720[0x74C - 0x720];
} cl_entity_w16_t;
_Static_assert(sizeof(cl_entity_w16_t) == 0x74C, "cl_entity_t");
typedef struct efrag_s {
    mleaf_t *leaf;
    struct efrag_s *leafnext;       /* +04 */
    cl_entity_w16_t *entity;        /* +08 */
    struct efrag_s *entnext;        /* +0C */
} efrag_t;
typedef struct { int length; char map[64]; } lightstyle_t;   /* 0x44 */

GLOBAL(int, r_framecount);                      /* 6E7FA0 */
GLOBAL(int, cl_numvisedicts);                   /* 749D20 */
GLOBAL(double, cl_time);                        /* 74A290: cl.time */
GLOBAL(lightstyle_t, cl_lightstyle[MAX_LIGHTSTYLES]);   /* 7863E0 */
GLOBAL(int, d_lightstylevalue[256]);            /* 6E7BA0 */
void Sys_Error(const char *fmt, ...);           /* 0AC090 */
int CL_AddVisibleEntity(int entityType, cl_entity_w16_t *ent);   /* 01C910 (edi = type, esi = ent): the game's AddEntity */
void R_StoreEfrags(efrag_t **ppefrag);
void R_AnimateLight(void);

/* 04B4D0: R_StoreEfrags (eax = ppefrag): the entities of a visible leaf become visible entities once per frame */
void R_StoreEfrags(efrag_t **ppefrag)
{
    efrag_t *pefrag;
    cl_entity_w16_t *pent;
    while ((pefrag = *ppefrag) != 0) {
        pent = pefrag->entity;
        switch (pent->model->type) {
        case mod_brush:
        case mod_sprite:
        case mod_alias:
            if (pent->visframe != r_framecount && cl_numvisedicts < MAX_VISEDICTS && CL_AddVisibleEntity(ET_FRAGMENTED, pent))
                pent->visframe = r_framecount;
            ppefrag = &pefrag->leafnext;
            break;
        default:
            Sys_Error("R_StoreEfrags: Bad entity type %d\n", pent->model->type);
        }
    }
}

/* 04B550: R_AnimateLight: the light style values for this time, 10 steps a second ('a' = 0, 'm' = 264) */
void R_AnimateLight(void)
{
    int i = Q_ftol(cl_time * 10.0), j, k;
    for (j = 0; j < MAX_LIGHTSTYLES; j++) {
        if (!cl_lightstyle[j].length) {
            d_lightstylevalue[j] = 256;
            continue;
        }
        k = i % cl_lightstyle[j].length;
        k = cl_lightstyle[j].map[k] - 'a';
        d_lightstylevalue[j] = k * 22;
    }
}
