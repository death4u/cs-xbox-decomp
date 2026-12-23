#ifndef PARTICLEMAN_C2_H
#define PARTICLEMAN_C2_H
/* particleman_c2.h: the particle manager that Condition Zero and later clients load from particleman.dll, linked into the
 * Xbox client (common/particleman.h, pman_particlemem.h and pman_triangleffect.h of the Half-Life SDK).  The class layout of
 * CBaseParticle and the virtual functions are in src/dlls/fields_c24.txt */
#include "cl_dll_c2.h"
enum {                                       /* m_iCollisionFlags; the SDK writes the last two in hex by mistake */
    TRI_COLLIDEWORLD = 0x20, TRI_COLLIDEALL = 0x1000, TRI_COLLIDEKILL = 0x4000, TRI_SPIRAL = 0x8000,
    TRI_ANIMATEDIE = 0x16000, TRI_WATERTRACE = 0x32000
};
enum {                                       /* m_iRenderFlags */
    CULL_FRUSTUM_POINT = 1, CULL_FRUSTUM_SPHERE = 2, CULL_FRUSTUM_PLANE = 4, CULL_PVS = 8,
    LIGHT_NONE = 0x10, LIGHT_COLOR = 0x20, LIGHT_INTENSITY = 0x40, RENDER_FACEPLAYER = 0x80, RENDER_FACEPLAYER_ROTATEZ = 0x100
};
enum { TRI_FRONT, TRI_NONE };
enum { TRI_TRIANGLES, TRI_TRIANGLE_FAN, TRI_QUADS };
#define TRIANGLE_FPS 30
#define PARTICLE_CLASS_SIZE 0x118            /* sizeof(CBaseParticle) */
#define VEC(v) (v)[0], (v)[1], (v)[2]        /* a Vector passed by value */
GLOBAL(void *, g_pParticleMan);              /* 552B8C: IParticleMan */
extern void *CBaseParticle_vtbl[];           /* 363794 */
static inline void SetLightFlag(CBaseParticle *p, int flag) { p->m_iRenderFlags = (p->m_iRenderFlags & ~(LIGHT_NONE | LIGHT_INTENSITY | LIGHT_COLOR)) | flag; }
static inline void SetCullFlag(CBaseParticle *p, int flag) { p->m_iRenderFlags = (p->m_iRenderFlags & ~(CULL_PVS | CULL_FRUSTUM_POINT | CULL_FRUSTUM_PLANE | CULL_FRUSTUM_SPHERE)) | flag; }
typedef struct { char name[64]; int needload, type, numframes; } spritemodel_t;      /* the head of model_t */
#define SPRITE_NUMFRAMES(sprite) (((const spritemodel_t *)(sprite))->numframes)
#define GetSpriteModel(name) ((void *)gEngfuncs.GetSpritePointer(gEngfuncs.pfnSPR_Load(name)))
/* `new Class`: a block of the particle pool; NULL when it is used up */
static inline void *NewParticle(int size, void **vtbl)
{
    CBaseParticle *p = V_IParticleMan_RequestNewMemBlock(g_pParticleMan, size);

    if (p)
        p->vtbl = vtbl;
    return p;
}
#endif
