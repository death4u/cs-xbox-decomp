#ifndef EFFECTS_C2_H
#define EFFECTS_C2_H
/* effects_c2.h: smoke, sparks, debris and glass, made of the particles of particleman_c2.h (effects_c2.c, glass_c2.c) */
#include "hud_elements_c2.h"
#include "particleman_c2.h"
#include "materials_c2.h"
#define MAX_GLASS_PANES 40
#define GLASS_PANE_SIZE 40                       /* shards in each direction */
#define GLASS_SHARD_SIZE 10                      /* units */
extern CBaseParticle *g_GlassPanes[MAX_GLASS_PANES][GLASS_PANE_SIZE][GLASS_PANE_SIZE];       /* 57F0A8 */
void VectorAngles(const float *forward, float *angles);
void GlassPane_Clear(CBaseParticle *(*pane)[GLASS_PANE_SIZE]);
material_info_t *MaterialInfo_Copy(material_info_t *dst, const material_info_t *src);
void CreateGlass(float x, float y, float z, float normalX, float normalY, float normalZ, float width, float height, int pane);
void BreakGlass(int pane, float x, float y, int radius, float dirX, float dirY, float dirZ);
void CreateWallPuff(float x, float y, float z, float dirX, float dirY, float dirZ, float r, float g, float b, int bDirt, int num);
void CreateExploSmoke(float x, float y, float z, float velX, float velY, float velZ, float size, float life);
void CreateGasSmoke(float x, float y, float z, float dirX, float dirY, float dirZ, int bDark, float life);
void CreateFlare(float x, float y, float z, int num);
void CreateExploSpark(float x, float y, float z);
void CreateSpark(float x, float y, float z, float dirX, float dirY, float dirZ, const char *sprite);
void CreateDebris(const material_info_t *info, const char *sprite, float x, float y, float z, float dirX, float dirY, float dirZ, float scale);
void CreateSmokeGrenadePuff(float x, float y, float z, float velX, float velY, float velZ, int bSecond, int bSpread, int bFar);
void CreateSmokeRings(float x, float y, float z);
static inline float RandomFloat_(float low, float high) { return gEngfuncs.pfnRandomFloat(low, high); }
static inline void SetVec(float *v, float x, float y, float z) { v[0] = x; v[1] = y; v[2] = z; }
static inline void ScaleVec(float *v, xreal f) { v[0] = v[0] * f; v[1] = v[1] * f; v[2] = v[2] * f; }
/* VectorNormalize, inlined everywhere */
static inline void NormalizeVec(float *v)
{
    xreal length = sqrtl((xreal)v[2] * v[2] + (xreal)v[1] * v[1] + (xreal)v[0] * v[0]);

    if (length != 0)
        ScaleVec(v, 1 / length);
}
#endif
