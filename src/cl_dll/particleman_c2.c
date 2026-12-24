/* particleman_c2.c: the particle manager: a pool of particles, their default behaviour and drawing */
#include "particleman_c2.h"
#include "d3d8_xbox_c2.h"
typedef struct IParticleMan_s { void **vtbl; float m_flBaseGravity, m_flGravity; } particleman_t;
_Static_assert(sizeof(particleman_t) == 0xC, "CParticleMan");
/* a force that pushes the particles for some time */
typedef struct ForceMember_s {
    int m_iIndex;
    struct ForceMember_s *next, *prev;
    vec3_t m_vOrigin, m_vDirection;              /* 0C, 18 */
    float m_flRadius, m_flStrength, m_flDieTime; /* 24 */
} ForceMember;
typedef struct { int m_iCount; ForceMember *m_pHead, *m_pTail, *m_pLast; } CForceList;
#define MAX_FORCES 128
/* one particle's place in the pool */
typedef struct MemoryBlock_s { void **vtbl; void *m_pData; struct MemoryBlock_s *next, *prev; } MemoryBlock;
typedef struct { void **vtbl; int m_iTotalParticles, m_iParticlesDrawn; CBaseParticle **m_pVisibleParticles; } CMiniMem;
typedef struct { int m_alloc; MemoryBlock **begin, **end, **cap; } BlockVector;      /* std::vector<MemoryBlock *> */
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);
#define PARTICLE_POOL_SIZE 30000
#define MEMORY_BLOCK_SIZE 0x10                   /* what the pool size is divided by: 1875 particles */
typedef float frustum_t[6][4];
GLOBAL(CForceList, g_ForceList);                 /* 5BD8B4 */
GLOBAL(vec3_t, g_vParticleViewAngles);           /* 5BD8A8 */
GLOBAL(frustum_t, g_cFrustum);                   /* 551798 */
GLOBAL(cvar_t *, cl_pmanstats);                  /* 552CDC */
GLOBAL(int, g_lMaxParticleClassSize);            /* 552CE0 */
GLOBAL(CMiniMem *, CMiniMem_instance);           /* 552CE4 */
GLOBAL(float, g_flOldParticleTime);              /* 552CE8 */
GLOBAL(int, m_lMemoryBlockSize);                 /* 5517F8 */
GLOBAL(void *, m_pMemoryPool);                   /* 5517FC */
GLOBAL(unsigned, m_lMemoryPoolSize);             /* 551800 */
GLOBAL(int, m_lMaxBlocks);                       /* 551804 */
GLOBAL(double, g_flParticleArea);                /* 551808: what the particles drawn so far cover, the whole screen being 4 */
GLOBAL(MemoryBlock *, g_FreeList);               /* 5BD8C4 */
GLOBAL(BlockVector, m_vecMemoryPool);              /* 5BD8C8 */
GLOBAL(MemoryBlock *, g_UsedList);               /* 5BD8D8 */
GLOBAL(D3DMATRIX, g_ParticleProjection);         /* 5BD8E0 */
GLOBAL(D3DMATRIX, g_ParticleWorldView);          /* 5BD920 */
GLOBAL(float, g_flMaxParticleOverdraw);          /* 377214 */
extern void *IParticleMan_vtbl[], *CParticleMan_vtbl[], *MemoryBlock_vtbl[], *CMiniMem_vtbl[], *vtbl_IBaseInterface[];
void Sys_Error(const char *format, ...);
void qsort(void *base, unsigned count, unsigned size, int (*compare)(const void *, const void *));
void *D3DXVec3Transform(float *out, const float *v, const D3DMATRIX m);
void *D3DXVec4Transform(float *out, const float *v, const D3DMATRIX m);
void D3DDevice_SetRenderState_Simple(int method, int value);
GLOBAL(int, D3D__RenderState[]);
float *Vector_Normalize(const float *v, float *result);
float Vector_Length(const float *v);
xreal VectorNormalize(float *v);
enum { GL_MODELVIEW_MATRIX = 0xBA6, GL_PROJECTION_MATRIX = 0xBA7 };
static inline int IsZero(const float *v) { return v[0] == 0 && v[1] == 0 && v[2] == 0; }

/* ---- forces ---- */
static inline ForceMember *NewForce(void)
{
    ForceMember *force = malloc(sizeof(ForceMember));

    if (force) {
        force->next = force->prev = NULL;
        force->m_flRadius = force->m_flStrength = force->m_flDieTime = 0;
    }
    return force;
}

/* 1F8B90: CForceList_AddForce - NULL when there are too many */
ForceMember *CForceList_AddForce(CForceList *self)
{
    ForceMember *force;

    if (self->m_iCount >= MAX_FORCES)
        return NULL;
    self->m_iCount++;
    force = NewForce();
    if (!self->m_pHead) {
        self->m_pHead = force;
        force->m_iIndex = self->m_iCount;
    } else {
        self->m_pTail->next = force;
        force->m_iIndex = self->m_iCount;
        force->prev = self->m_pTail;
    }
    self->m_pTail = self->m_pLast = force;
    return force;
}

/* 1F8C40: CForceList_Clear */
void CForceList_Clear(CForceList *self)
{
    ForceMember *force, *next;

    if (!self->m_pHead)
        return;
    for (force = self->m_pHead->next; force; force = next) {
        next = force->next;
        if (self->m_pTail == force)
            self->m_pTail = NULL;
        free(force);
        self->m_iCount--;
    }
    if (self->m_pHead) {
        free(self->m_pHead);
        self->m_pHead = NULL;
        self->m_iCount--;
    }
}

int CMiniMem_ApplyForce(float x, float y, float z, float dirX, float dirY, float dirZ, float radius, float strength);

/* 1F8CA0: CForceList_Update - forget the forces whose time is over (without freeing them) and apply the others */
void CForceList_Update(CForceList *self, float time)
{
    ForceMember *force = self->m_pHead;

    while (force) {
        if (force->m_flDieTime == 0 || !(force->m_flDieTime < time)) {
            force = force->next;
            continue;
        }
        if (force == self->m_pHead) {
            if (force == self->m_pLast) {
                force = NULL;
                self->m_pHead = self->m_pTail = self->m_pLast = NULL;
            } else {
                force = force->next;
                force->prev = NULL;
                self->m_pHead = force;
                if (force == self->m_pLast) {
                    force->next = NULL;
                    self->m_pTail = self->m_pLast;
                }
            }
        } else if (force == self->m_pLast) {
            force = force->prev;
            force->next = NULL;
            self->m_pTail = self->m_pLast = force;
        } else {
            force->next->prev = force->prev;
            force->prev->next = force->next;
            force = force->next;
        }
        self->m_iCount--;
    }
    for (force = self->m_pHead; force; force = force->next)
        CMiniMem_ApplyForce(VEC(force->m_vOrigin), VEC(force->m_vDirection), force->m_flRadius, force->m_flStrength);
}

/* ---- the pool ---- */
static inline void MemList_Push(MemoryBlock **list, MemoryBlock *block)
{
    MemoryBlock *old = *list;

    *list = block;
    block->next = old;
    block->prev = NULL;
    if (old)
        old->prev = block;
}

static inline void MemList_Delete(MemoryBlock **list, MemoryBlock *block)
{
    if (*list == block) {
        *list = block->next;
        if (*list)
            (*list)->prev = NULL;
    } else {
        if (block->prev)
            block->prev->next = block->next;
        if (block->next)
            block->next->prev = block->prev;
    }
    block->next = block->prev = NULL;
}

/* 1F9B30: MemoryBlock_ScalarDeletingDtor */
void *MemoryBlock_ScalarDeletingDtor(MemoryBlock *self, int flags)
{
    self->vtbl = MemoryBlock_vtbl;
    if (self->m_pData)
        free(self->m_pData);
    if (flags & 1)
        free(self);
    return self;
}

/* 1F9B60: MemList_Reset */
void MemList_Reset(MemoryBlock **list)
{
    while (*list)
        MemList_Delete(list, *list);
}

/* 1F9B90: CMiniMem_CMiniMem - one allocation holds the block records, the particles and the list of the visible ones */
CMiniMem *CMiniMem_CMiniMem(CMiniMem *self, int blockSize, unsigned poolSize)
{
    int i;

    m_lMemoryBlockSize = blockSize;
    m_lMemoryPoolSize = poolSize;
    self->vtbl = CMiniMem_vtbl;
    m_lMaxBlocks = poolSize / MEMORY_BLOCK_SIZE;
    m_pMemoryPool = malloc((blockSize + sizeof(MemoryBlock) + sizeof(CBaseParticle *)) * m_lMaxBlocks);
    self->m_pVisibleParticles = (CBaseParticle **)((byte *)m_pMemoryPool + (m_lMemoryBlockSize + sizeof(MemoryBlock)) * m_lMaxBlocks);
    for (i = 0; i < m_lMaxBlocks; i++) {
        MemoryBlock *block = (MemoryBlock *)m_pMemoryPool + i;

        if (block) {
            block->vtbl = MemoryBlock_vtbl;
            block->next = block->prev = NULL;
            block->m_pData = (byte *)((MemoryBlock *)m_pMemoryPool + m_lMaxBlocks) + m_lMemoryBlockSize * i;
        }
        if (m_vecMemoryPool.begin && m_vecMemoryPool.end < m_vecMemoryPool.cap)
            *m_vecMemoryPool.end++ = block;
        else
            PtrVector_InsertN(&m_vecMemoryPool, m_vecMemoryPool.end, 1, &block);
        MemList_Push(&g_FreeList, block);
    }
    return self;
}

/* 1F9D10: CMiniMem_dtor */
void CMiniMem_dtor(CMiniMem *self)
{
    MemoryBlock *block, *next;
    int i;

    self->vtbl = CMiniMem_vtbl;
    for (block = g_FreeList; block; block = next) {
        next = block->next;
        MemList_Delete(&g_FreeList, block);
    }
    for (i = 0; i < m_lMaxBlocks; i++)
        V_Deletable_ScalarDeletingDtor((MemoryBlock *)m_pMemoryPool + i, 0);
    if (m_vecMemoryPool.begin)
        free(m_vecMemoryPool.begin);
    m_vecMemoryPool.begin = m_vecMemoryPool.end = m_vecMemoryPool.cap = NULL;
    if (m_pMemoryPool)
        free(m_pMemoryPool);
}

/* 1F9CE0: CMiniMem_ScalarDeletingDtor */
void *CMiniMem_ScalarDeletingDtor(CMiniMem *self, int flags)
{
    CMiniMem_dtor(self);
    if ((flags & 1) && self)
        free(self);
    return self;
}

/* 1F9DE0: CMiniMem_newBlock - memory for one particle, NULL when all are in use */
void *CMiniMem_newBlock(void)
{
    MemoryBlock *block = g_FreeList;

    if (!block)
        return NULL;
    MemList_Delete(&g_FreeList, block);
    MemList_Push(&g_UsedList, block);
    return block->m_pData;
}

/* 1F9E40: CMiniMem_deleteBlock */
void CMiniMem_deleteBlock(MemoryBlock *block)
{
    MemList_Delete(&g_UsedList, block);
    MemList_Push(&g_FreeList, block);
}

/* 1F9EC0: CMiniMem_Instance */
CMiniMem *CMiniMem_Instance(void)
{
    if (!CMiniMem_instance) {
        CMiniMem *mem = malloc(sizeof(CMiniMem));

        CMiniMem_instance = mem ? CMiniMem_CMiniMem(mem, g_lMaxParticleClassSize, PARTICLE_POOL_SIZE) : NULL;
    }
    return CMiniMem_instance;
}

/* 1F9F40: CompareParticleDistance - the farthest first */
int CompareParticleDistance(const void *a, const void *b)
{
    const CBaseParticle *p = *(CBaseParticle *const *)a, *q = *(CBaseParticle *const *)b;

    if (p->m_flPlayerDistance > q->m_flPlayerDistance)
        return -1;
    return p->m_flPlayerDistance != q->m_flPlayerDistance;
}


/* ---- p4 (round 5, docs/cpu_p4.md): the rain drops' collision traces, computed ahead on the job workers.
 * Every rain drop (CEnvironment_CreateRainDrop: TRI_COLLIDEWORLD | TRI_COLLIDEKILL | TRI_WATERTRACE, no gravity)
 * traces its last frame's motion through the world in CCoreTriangleEffect_CheckCollision: EV_SetTraceHull(2),
 * EV_PlayerTrace(m_vPrevOrigin, m_vOrigin, 10, -1). Its new origin is CCoreTriangleEffect_CalculateVelocity's,
 * which this predicts by running that function on a copy of the drop. The segments go to EV_TracePrefetchWorldHull;
 * EV_PlayerTrace then uses a result only when its inputs are bit-identical to a prefetched segment's and the context
 * (world physent, hull, flags, generation) is unchanged, so a wrong prediction only costs the trace (exact either way) */
extern int g_evPrefetch;
extern void *CPartRainDrop_vtbl[], *CPartSnowFlake_vtbl[];
int CPartSnowFlake_PredictOrigin(void *self, float time, float *out);   /* environment_c2.c */
void EV_TracePrefetchWorldHull(int n, const float (*starts)[3], const float (*ends)[3], int traceFlags, int ignore_pe, int hull);
void CCoreTriangleEffect_CalculateVelocity(CBaseParticle *self, float time);
static float s_rainFrom[1024][3], s_rainTo[1024][3];
void RainDropPrefetch(float time)   /* (not static: test_prefetch_hits_p4 calls it) */
{
    MemoryBlock *block;
    int n = 0;
    union { CBaseParticle p; unsigned char bytes[PARTICLE_CLASS_SIZE + 0x40]; } copy;
    if (!g_evPrefetch) return;
    for (block = g_UsedList; block && n < 1024; block = block->next) {
        CBaseParticle *p = block->m_pData;
        int how;
        if (p->vtbl == CPartRainDrop_vtbl) {
            const int f = p->m_iCollisionFlags;
            if (!(f & TRI_COLLIDEWORLD) || (f & TRI_COLLIDEALL)) continue;
            how = 2;
        } else if (p->vtbl == CPartSnowFlake_vtbl) {   /* (round 6) the snow flakes: same collision trace */
            if (!(how = CPartSnowFlake_PredictOrigin(p, time, s_rainTo[n]))) continue;
        } else continue;
        if (how == 2) {
            memcpy(&copy, p, sizeof(CBaseParticle));
            CCoreTriangleEffect_CalculateVelocity(&copy.p, time);
            memcpy(s_rainTo[n], copy.p.m_vOrigin, sizeof(vec3_t));
        }
        memcpy(s_rainFrom[n], p->m_vPrevOrigin, sizeof(vec3_t));
        n++;
    }
    if (n >= 8) EV_TracePrefetchWorldHull(n, (const float (*)[3])s_rainFrom, (const float (*)[3])s_rainTo, 10, -1, 2);
}

/* 1F9F80: CMiniMem_ProcessAll - think for all particles, delete the dead ones, draw the visible ones sorted by distance */
void CMiniMem_ProcessAll(CMiniMem *self)
{
    float time = gEngfuncs.GetClientTime();
    MemoryBlock *block = g_UsedList;
    D3DMATRIX world, view;
    int i;

    self->m_iTotalParticles = 0;
    self->m_iParticlesDrawn = 0;
    memset(self->m_pVisibleParticles, 0, m_lMaxBlocks * sizeof(CBaseParticle *));
    if (g_flOldParticleTime != time) RainDropPrefetch(time);    /* p4: their world traces, ahead on the job workers */
    while (block) {
        CBaseParticle *particle = block->m_pData;

        self->m_iTotalParticles++;
        if (V_CBaseParticle_CheckVisibility(particle) == TRUE) {
            const float *origin = gEngfuncs.GetLocalPlayer()->origin;
            xreal dy = (xreal)origin[1] - particle->m_vOrigin[1], dz = (xreal)origin[2] - particle->m_vOrigin[2], dx = (xreal)origin[0] - particle->m_vOrigin[0];
            float xx = dx * dx;

            particle->m_flPlayerDistance = xx + dy * dy + dz * dz;
            self->m_pVisibleParticles[self->m_iParticlesDrawn] = particle;
            CMiniMem_Instance()->m_iParticlesDrawn++;
        }
        if (g_flOldParticleTime != time)
            V_CBaseParticle_Think(particle, time);
        if (particle->m_flDieTime != 0 && particle->m_flDieTime <= time) {
            MemoryBlock *dead = block;

            V_CBaseParticle_Die(particle);
            block = block->next;
            CMiniMem_deleteBlock(dead);
        } else
            block = block->next;
    }
    qsort(self->m_pVisibleParticles, self->m_iParticlesDrawn, sizeof(CBaseParticle *), CompareParticleDistance);
    memcpy(world, DEVICE_TRANSFORM(D3DTS_WORLD), sizeof(D3DMATRIX));
    memcpy(view, DEVICE_TRANSFORM(D3DTS_VIEW), sizeof(D3DMATRIX));
    memcpy(g_ParticleProjection, DEVICE_TRANSFORM(D3DTS_PROJECTION), sizeof(D3DMATRIX));
    D3DXMatrixMultiply(g_ParticleWorldView, world, view);
    g_flParticleArea = 0;
    D3DDevice_SetRenderState_Simple(0x4033C, D3DCMP_GREATER);
    D3D__RenderState[D3DRS_ALPHAFUNC] = D3DCMP_GREATER;
    D3DDevice_SetRenderState_Simple(0x40340, 8);
    D3D__RenderState[D3DRS_ALPHAREF] = 8;
    for (i = 0; i < self->m_iParticlesDrawn; i++)
        V_CBaseParticle_Draw(self->m_pVisibleParticles[i]);
    g_flOldParticleTime = time;
}

/* 1FA180: CMiniMem_ApplyForce - push the particles within the radius; without a direction, away from the origin */
int CMiniMem_ApplyForce(float x, float y, float z, float dirX, float dirY, float dirZ, float radius, float strength)
{
    vec3_t origin = { x, y, z }, direction = { dirX, dirY, dirZ };
    float radiusSquared = radius * radius;
    MemoryBlock *block;

    for (block = g_UsedList; block; block = block->next) {
        CBaseParticle *particle = block->m_pData;
        vec3_t mins, maxs, push, pushDir, velocityDir;
        xreal half, distance = 0, dist;
        float power, sumZ;
        int i, away;

        if (!particle->m_bAffectedByForce)
            continue;
        half = (xreal)particle->m_flSize * 0.2f;
        for (i = 0; i < 3; i++) {
            mins[i] = particle->m_vOrigin[i] - half;
            maxs[i] = particle->m_vOrigin[i] + half;
        }
        for (i = 0; i < 3 && !(distance > radiusSquared); i++) {
            xreal d = 0;

            if (origin[i] < mins[i])
                d = (xreal)origin[i] - mins[i];
            else if (origin[i] > maxs[i])
                d = (xreal)origin[i] - maxs[i];
            distance += d * d;
        }
        if (distance > radiusSquared)
            continue;
        for (i = 0; i < 3; i++)
            push[i] = origin[i] - particle->m_vOrigin[i];
        {
            xreal dx = (xreal)origin[0] - particle->m_vOrigin[0], dy = (xreal)origin[1] - particle->m_vOrigin[1], dz = (xreal)origin[2] - particle->m_vOrigin[2];

            dist = sqrtl(dx * dx + dy * dy + dz * dz);
        }
        power = strength - strength / ((xreal)radiusSquared * 0.5f) * dist;
        if (power < 0)
            power = 0;
        away = IsZero(direction);
        Vector_Normalize(away ? push : direction, pushDir);
        Vector_Normalize(particle->m_vVelocity, velocityDir);
        sumZ = pushDir[2] + velocityDir[2];
        power = (xreal)power / particle->m_flMass;
        if (away)
            power = -power;
        particle->m_vVelocity[0] = ((xreal)pushDir[0] + velocityDir[0]) * power;
        particle->m_vVelocity[1] = ((xreal)pushDir[1] + velocityDir[1]) * power;
        particle->m_vVelocity[2] = (xreal)sumZ * power;
        V_CBaseParticle_Force(particle);
    }
    return TRUE;
}

/* 1FA4E0: CMiniMem_Reset - all particles are free again */
void CMiniMem_Reset(void)
{
    int i;

    MemList_Reset(&g_UsedList);
    MemList_Reset(&g_FreeList);
    for (i = 0; i < (m_vecMemoryPool.begin ? m_vecMemoryPool.end - m_vecMemoryPool.begin : 0); i++)
        MemList_Push(&g_FreeList, m_vecMemoryPool.begin[i]);
}

/* ---- view frustum ---- */
/* 1F92D0: CFrustum_CalculateFrustum - the six planes of the view, from OpenGL's matrices */
void CFrustum_CalculateFrustum(frustum_t planes)
{
    float modelview[4][4], projection[4][4];
    float clip[4][4];
    int i, j;

    gEngfuncs.pTriAPI->GetMatrix(GL_PROJECTION_MATRIX, &projection[0][0]);
    gEngfuncs.pTriAPI->GetMatrix(GL_MODELVIEW_MATRIX, &modelview[0][0]);
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            clip[i][j] = (xreal)modelview[i][3] * projection[3][j] + (xreal)modelview[i][2] * projection[2][j] + (xreal)modelview[i][1] * projection[1][j] + (xreal)modelview[i][0] * projection[0][j];
    for (i = 0; i < 4; i++) {
        planes[0][i] = clip[i][3] - clip[i][0];      /* right, left, bottom, top, far, near */
        planes[1][i] = clip[i][3] + clip[i][0];
        planes[2][i] = clip[i][3] + clip[i][1];
        planes[3][i] = clip[i][3] - clip[i][1];
        planes[4][i] = clip[i][3] - clip[i][2];
        planes[5][i] = clip[i][3] + clip[i][2];
    }
    for (i = 0; i < 6; i++) {
        float *p = planes[i];
        xreal scale = 1 / sqrtl((xreal)p[0] * p[0] + (xreal)p[1] * p[1] + (xreal)p[2] * p[2]);

        for (j = 0; j < 4; j++)
            p[j] *= scale;
    }
}

/* 1F9920: CFrustum_PointInFrustum */
bool_t CFrustum_PointInFrustum(frustum_t planes, float x, float y, float z)
{
    int i;

    for (i = 0; i < 6; i++)
        if ((xreal)x * planes[i][0] + (xreal)y * planes[i][1] + (xreal)z * planes[i][2] + planes[i][3] <= 0)
            return FALSE;
    return TRUE;
}

/* 1F9960: CFrustum_SphereInFrustum */
bool_t CFrustum_SphereInFrustum(frustum_t planes, float x, float y, float z, float radius)
{
    int i;

    for (i = 0; i < 6; i++)
        if ((xreal)x * planes[i][0] + (xreal)y * planes[i][1] + (xreal)z * planes[i][2] + planes[i][3] <= -radius)
            return FALSE;
    return TRUE;
}

/* 1F99B0: CFrustum_CubeInFrustum - a cube is out when all its corners are behind one plane */
bool_t CFrustum_CubeInFrustum(frustum_t planes, float x, float y, float z, float size)
{
    int i, corner;

    for (i = 0; i < 6; i++) {
        for (corner = 0; corner < 8; corner++) {
            float a = (corner & 1 ? (xreal)x + size : (float)((xreal)x - size)) * planes[i][0];
            xreal b = (corner & 2 ? (xreal)y + size : (float)((xreal)y - size)) * planes[i][1];
            float c = (corner & 4 ? (xreal)z + size : (float)((xreal)z - size)) * planes[i][2];

            if (a + b + c + planes[i][3] > 0)
                break;
        }
        if (corner == 8)
            return FALSE;
    }
    return TRUE;
}

/* ---- the default behaviour of a particle ---- */
/* 1FA550: CCoreTriangleEffect_InitializeSprite */
void CCoreTriangleEffect_InitializeSprite(CBaseParticle *self, float x, float y, float z, float normalX, float normalY, float normalZ, void *sprite, float size, float brightness)
{
    vec3_t normal = { normalX, normalY, normalZ }, forward, right, up, halfUp, halfRight, corner;
    int i;

    if (!sprite)
        Sys_Error("Initializing sprite with no texture\n");
    self->m_flScaleSpeed = 0;
    self->m_flContractSpeed = 0;
    self->m_flStretchX = 1;
    self->m_flStretchY = 1;
    self->m_flNextPVSCheck = gEngfuncs.GetClientTime();
    self->m_bInPVS = TRUE;
    self->m_flFadeSpeed = -1;
    self->m_flDieTime = 0;
    self->m_iFramerate = 0;
    self->m_iNumFrames = 0;
    self->m_iFrame = 0;
    self->m_flDampingTime = 0;
    self->m_flGravity = 0;
    self->m_iCollisionFlags = 0;
    self->m_flNextCollisionTime = 0;
    strcpy_(self->m_szClassname, "particle");
    self->m_iRendermode = kRenderNormal;
    self->m_iRenderFlags = 0;
    self->m_flBounceFactor = 1;
    self->m_bInWater = FALSE;
    self->m_bAffectedByForce = FALSE;
    VectorSet(self->m_vVelocity, 0, 0, 0);
    VectorSet(self->m_vAVelocity, 0, 0, 0);
    VectorSet(self->m_vColor, 255, 255, 255);
    self->m_flTimeCreated = gEngfuncs.GetClientTime();
    VectorSet(self->m_vOrigin, x, y, z);
    VectorSet(self->m_vPrevOrigin, x, y, z);
    VectorSet(self->m_vAngles, normalX, normalY, normalZ);
    self->m_flSize = self->m_flOriginalSize = size;
    self->m_flBrightness = self->m_flOriginalBrightness = brightness;
    self->m_pTexture = sprite;
    gEngfuncs.pfnAngleVectors(normal, forward, right, up);
    for (i = 0; i < 3; i++) {
        halfUp[i] = (xreal)up[i] * size * 0.5f;
        halfRight[i] = (xreal)right[i] * size * 0.5f;
        corner[i] = self->m_vOrigin[i] - halfRight[i];
        self->m_vLowLeft[i] = corner[i] - halfUp[i];
        self->m_vLowRight[i] = self->m_vLowLeft[i] + (float)((xreal)right[i] * size * 2);
        self->m_vTopLeft[i] = self->m_vLowLeft[i] + (float)((xreal)up[i] * size * 2);
    }
    VectorCopy(self->m_vAngles, self->m_vOriginalAngles);
}

/* 1FA8B0: CCoreTriangleEffect_CheckVisibility */
bool_t CCoreTriangleEffect_CheckVisibility(CBaseParticle *self)
{
    float size = self->m_flSize;
    vec3_t mins, maxs;
    int i;

    if (gEngfuncs.GetClientTime() >= self->m_flNextPVSCheck) {
        for (i = 0; i < 3; i++) {
            mins[i] = self->m_vOrigin[i] - (xreal)size * 0.2f;
            maxs[i] = self->m_vOrigin[i] + (xreal)size * 0.2f;
        }
        self->m_bInPVS = gEngfuncs.pTriAPI->BoxInPVS(mins, maxs) != 0;
        self->m_flNextPVSCheck = gEngfuncs.GetClientTime() + 0.1f;
    }
    if (self->m_iRenderFlags & CULL_FRUSTUM_SPHERE) {
        if (!CFrustum_SphereInFrustum(g_cFrustum, VEC(self->m_vOrigin), size * 0.2f))
            return FALSE;
    } else if (self->m_iRenderFlags & CULL_FRUSTUM_PLANE) {
        if (!CFrustum_CubeInFrustum(g_cFrustum, VEC(self->m_vOrigin), size * 0.2f))
            return FALSE;
    } else if (self->m_iRenderFlags & CULL_FRUSTUM_POINT) {
        if (!CFrustum_PointInFrustum(g_cFrustum, VEC(self->m_vOrigin)))
            return FALSE;
    }
    return self->m_bInPVS || !(self->m_iRenderFlags & CULL_PVS);
}

static inline xreal ClampToScreen(xreal x) { return x < -1 ? -1 : x > 1 ? 1 : x; }

/* 1FAA40: CCoreTriangleEffect_Draw - new on the Xbox: once the particles cover several times the screen, further ones fade away */
void CCoreTriangleEffect_Draw(CBaseParticle *self)
{
    float size = self->m_flSize;
    vec3_t origin, forward, right, up, light, color, lowLeft, lowRight, topLeft, topRight;
    vec4_t eye, extent, center, halfSize;
    float scale, left, bottom, farRight, intensity;
    xreal top, halfWidth, halfHeight, area, total;
    int i;

    if (self->m_flBrightness < 0 || gEngfuncs.GetClientTime() >= self->m_flDieTime)
        return;
    VectorCopy(self->m_vOrigin, origin);
    D3DXVec3Transform(eye, origin, g_ParticleWorldView);
    if (!(eye[2] < 0))
        return;                                  /* behind the viewer */
    extent[0] = extent[1] = 0.5f;
    extent[2] = eye[2];
    extent[3] = eye[3];
    D3DXVec4Transform(halfSize, extent, g_ParticleProjection);
    D3DXVec4Transform(center, eye, g_ParticleProjection);
    halfWidth = (xreal)halfSize[0] * self->m_flStretchX * size;
    scale = 1 / (xreal)center[3];
    left = ClampToScreen((center[0] - halfWidth) * scale);
    farRight = ClampToScreen((center[0] + halfWidth) * scale);
    halfHeight = (xreal)halfSize[1] * self->m_flStretchY * size;
    bottom = ClampToScreen((center[1] - halfHeight) * scale);
    top = ClampToScreen((center[1] + halfHeight) * scale);
    area = ((xreal)bottom - top) * ((xreal)farRight - left);
    if (area < 0)
        area = -area;
    if (area == 0)
        return;
    total = area + g_flParticleArea;
    g_flParticleArea = total;
    if (total < (xreal)g_flMaxParticleOverdraw * 4) {
        xreal fade = (xreal)self->m_flDrawFade + 0.1f;

        self->m_flDrawFade = fade;
        if (!(fade < 1))
            self->m_flDrawFade = 1;
    } else {
        xreal fade = (xreal)self->m_flDrawFade - 0.1f;

        self->m_flDrawFade = fade;
        if (fade <= 0) {
            self->m_flDrawFade = 0;
            return;
        }
    }
    if (self->m_iRenderFlags & (RENDER_FACEPLAYER | RENDER_FACEPLAYER_ROTATEZ)) {
        self->m_vAngles[0] = g_vParticleViewAngles[0];
        self->m_vAngles[1] = g_vParticleViewAngles[1];
        if (!(self->m_iRenderFlags & RENDER_FACEPLAYER_ROTATEZ))
            self->m_vAngles[2] = g_vParticleViewAngles[2];
    }
    gEngfuncs.pfnAngleVectors(self->m_vAngles, forward, right, up);
    for (i = 0; i < 3; i++) {
        float halfUp = (xreal)up[i] * size * 0.5f, halfRight = (xreal)right[i] * ((xreal)size * self->m_flStretchX) * 0.5f;
        float width = (xreal)right[i] * ((xreal)size * self->m_flStretchX), height = (xreal)up[i] * ((xreal)size * self->m_flStretchY);

        lowLeft[i] = self->m_vOrigin[i] - halfRight - halfUp;
        lowRight[i] = lowLeft[i] + width;
        topLeft[i] = lowLeft[i] + height;
        topRight[i] = lowRight[i] + height;
    }
    gEngfuncs.pTriAPI->LightAtPoint(self->m_vOrigin, light);
    intensity = ((xreal)light[2] + light[1] + light[0]) * 0.333333f;
    for (i = 0; i < 3; i++) {
        color[i] = self->m_vColor[i];            /* LIGHT_NONE; without any of the flags the original left it undefined */
        if (!(self->m_iRenderFlags & LIGHT_NONE)) {
            if (self->m_iRenderFlags & LIGHT_COLOR)
                color[i] = (xreal)light[i] / self->m_vColor[i] * 255;
            else if (self->m_iRenderFlags & LIGHT_INTENSITY)
                color[i] = (xreal)intensity / self->m_vColor[i] * 255;
        }
        if (color[i] > 255)
            color[i] = 255;
        if (color[i] < 0)
            color[i] = 0;
    }
    gEngfuncs.pTriAPI->SpriteTexture(self->m_pTexture, self->m_iFrame);
    gEngfuncs.pTriAPI->RenderMode(self->m_iRendermode);
    gEngfuncs.pTriAPI->CullFace(TRI_NONE);
    gEngfuncs.pTriAPI->Begin(TRI_QUADS);
    gEngfuncs.pTriAPI->Color4f(color[0] * (1 / 255.0f), color[1] * (1 / 255.0f), color[2] * (1 / 255.0f), (xreal)self->m_flBrightness * self->m_flDrawFade * (1 / 255.0f));
    gEngfuncs.pTriAPI->TexCoord2f(0, 0);
    gEngfuncs.pTriAPI->Vertex3fv(topLeft);
    gEngfuncs.pTriAPI->TexCoord2f(0, 1);
    gEngfuncs.pTriAPI->Vertex3fv(lowLeft);
    gEngfuncs.pTriAPI->TexCoord2f(1, 1);
    gEngfuncs.pTriAPI->Vertex3fv(lowRight);
    gEngfuncs.pTriAPI->TexCoord2f(1, 0);
    gEngfuncs.pTriAPI->Vertex3fv(topRight);
    gEngfuncs.pTriAPI->End();
    gEngfuncs.pTriAPI->CullFace(TRI_FRONT);
    gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
}

/* 1FB1A0: CCoreTriangleEffect_Animate */
void CCoreTriangleEffect_Animate(CBaseParticle *self, float time)
{
    xreal frame;
    float numFrames;

    if (!self->m_iFramerate || !self->m_iNumFrames)
        return;
    frame = ((xreal)time - self->m_flTimeCreated) * self->m_iFramerate;
    numFrames = self->m_iNumFrames;
    while (frame >= numFrames)
        frame -= numFrames;
    self->m_iFrame = (int)frame;
}

/* 1FB210: CCoreTriangleEffect_AnimateAndDie */
void CCoreTriangleEffect_AnimateAndDie(CBaseParticle *self, float time)
{
    xreal frame;

    if (!self->m_iFramerate || !self->m_iNumFrames)
        return;
    frame = ((xreal)time - self->m_flTimeCreated) * self->m_iFramerate;
    if (frame > self->m_iNumFrames)
        self->m_flDieTime = time;
    else
        self->m_iFrame = (int)frame;
}

/* 1FB270: CCoreTriangleEffect_Fade - fade speed 0: fade out over the whole life; -1: do not fade */
void CCoreTriangleEffect_Fade(CBaseParticle *self, float time)
{
    if (self->m_flFadeSpeed < -0.5f)
        return;
    if (self->m_flFadeSpeed == 0)
        self->m_flBrightness = (1 - ((xreal)time - self->m_flTimeCreated) / ((xreal)self->m_flDieTime - self->m_flTimeCreated)) * self->m_flOriginalBrightness;
    else
        self->m_flBrightness = self->m_flOriginalBrightness - ((xreal)time - self->m_flTimeCreated) * self->m_flFadeSpeed * TRIANGLE_FPS;
    if (self->m_flBrightness < 1)
        self->m_flDieTime = time;
}

/* 1FB2E0: CCoreTriangleEffect_Spin */
void CCoreTriangleEffect_Spin(CBaseParticle *self, float time)
{
    vec3_t axis;
    xreal scale;
    int i;

    if (IsZero(self->m_vAVelocity))
        return;
    VectorCopy(self->m_vAVelocity, axis);
    scale = VectorNormalize(axis) * ((xreal)time - self->m_flTimeCreated) * TRIANGLE_FPS;
    for (i = 0; i < 3; i++)
        self->m_vAngles[i] = self->m_vOriginalAngles[i] + (i ? (float)(scale * self->m_vAVelocity[i]) : scale * self->m_vAVelocity[i]);
}

/* 1FB3E0: CCoreTriangleEffect_CalculateVelocity */
void CCoreTriangleEffect_CalculateVelocity(CBaseParticle *self, float time)
{
    float frametime = time - g_flOldParticleTime;
    xreal gravity = -(V_IParticleMan_GetGravity(g_pParticleMan) * (xreal)frametime) * self->m_flGravity;
    int i;

    if (IsZero(self->m_vVelocity) && gravity == 0)
        return;
    if (self->m_iCollisionFlags & TRI_SPIRAL) {
        self->m_vOrigin[0] += 2 * sinl((xreal)time * 5 + (int)self) + (xreal)frametime * self->m_vVelocity[0];
        self->m_vOrigin[1] += sinl((xreal)time * 7.5 + (int)self) + (xreal)frametime * self->m_vVelocity[1];
        self->m_vOrigin[2] += (xreal)frametime * self->m_vVelocity[2];
    } else
        for (i = 0; i < 3; i++)
            self->m_vOrigin[i] += (xreal)frametime * self->m_vVelocity[i];
    self->m_vVelocity[2] += gravity;
}

/* 1FB510: CCoreTriangleEffect_CheckCollision */
void CCoreTriangleEffect_CheckCollision(CBaseParticle *self, float time)
{
    vec3_t normal = { 0, 0, 0 };
    float fraction = 1;
    pmtrace_t tr;
    int i;

    if (!self->m_iCollisionFlags)
        return;
    self->m_flNextCollisionTime = time;
    if (!(self->m_iCollisionFlags & (TRI_COLLIDEWORLD | TRI_COLLIDEALL | TRI_WATERTRACE)))
        return;
    if (self->m_iCollisionFlags & TRI_COLLIDEALL) {
        gEngfuncs.pEventAPI->EV_SetTraceHull(2);
        gEngfuncs.pEventAPI->EV_PlayerTrace(self->m_vPrevOrigin, self->m_vOrigin, 2, -1, &tr);
        if (tr.fraction != 1) {
            gEngfuncs.pEventAPI->EV_GetPhysent(tr.ent);
            if (tr.ent == 0) {                   /* entities do not stop it, only the world does */
                fraction = tr.fraction;
                VectorCopy(tr.plane.normal, normal);
            }
        }
    } else if (self->m_iCollisionFlags & TRI_COLLIDEWORLD) {
        gEngfuncs.pEventAPI->EV_SetTraceHull(2);
        gEngfuncs.pEventAPI->EV_PlayerTrace(self->m_vPrevOrigin, self->m_vOrigin, 10, -1, &tr);
        if (tr.fraction != 1) {
            for (i = 0; i < 3; i++)
                self->m_vVelocity[i] *= 0.6f;
            fraction = tr.fraction;
            VectorCopy(tr.plane.normal, normal);
            if (Vector_Length(self->m_vVelocity) < 10) {      /* it comes to rest */
                self->m_iCollisionFlags = 0;
                VectorCopy(g_vecZero, self->m_vVelocity);
                VectorCopy(g_vecZero, self->m_vAVelocity);
                VectorCopy(tr.endpos, self->m_vOrigin);
            }
        }
    }
    if (fraction != 1) {
        float frametime = time - g_flOldParticleTime;
        float gravity = -(V_IParticleMan_GetGravity(g_pParticleMan) * (xreal)self->m_flGravity * frametime);
        xreal hitTime = (xreal)frametime * fraction, damp;

        for (i = 0; i < 3; i++)
            self->m_vOrigin[i] = hitTime * self->m_vVelocity[i] + self->m_vPrevOrigin[i];
        damp = (xreal)self->m_flBounceFactor * 0.5f;
        if (normal[2] > 0.9f && self->m_vVelocity[2] <= 0 && (xreal)gravity * 3 <= self->m_vVelocity[2]) {
            damp = 0;
            VectorSet(self->m_vVelocity, 0, 0, 0);
            VectorSet(self->m_vAVelocity, 0, 0, 0);
            self->m_iCollisionFlags = 0;
        }
        if (self->m_iCollisionFlags & TRI_COLLIDEKILL)
            self->m_flDieTime = gEngfuncs.GetClientTime();
        else {
            if (damp != 0) {
                xreal backoff = ((xreal)normal[2] * self->m_vVelocity[2] + (xreal)normal[1] * self->m_vVelocity[1] + (xreal)normal[0] * self->m_vVelocity[0]) * -2;

                for (i = 0; i < 3; i++)
                    self->m_vVelocity[i] += normal[i] * backoff;
                self->m_vAngles[1] = -self->m_vAngles[1];
            }
            if (damp != 1)
                for (i = 0; i < 3; i++) {
                    self->m_vVelocity[i] *= damp;
                    self->m_vAngles[i] *= 0.9f;
                }
        }
        V_CBaseParticle_Touch(self, VEC(tr.endpos), VEC(normal), tr.ent);
    } else if ((self->m_iCollisionFlags & TRI_WATERTRACE) && gEngfuncs.PM_PointContents(self->m_vOrigin, NULL) == CONTENTS_WATER && !self->m_bInWater) {
        V_CBaseParticle_Touch(self, VEC(self->m_vOrigin), 0, 0, 1, 0);
        self->m_bInWater = TRUE;
        if (self->m_iCollisionFlags & TRI_COLLIDEKILL)
            self->m_flDieTime = gEngfuncs.GetClientTime();
    }
    VectorCopy(self->m_vOrigin, self->m_vPrevOrigin);
}

/* 1FB990: CCoreTriangleEffect_Think */
void CCoreTriangleEffect_Think(CBaseParticle *self, float time)
{
    if (self->m_iCollisionFlags & TRI_ANIMATEDIE)
        V_CBaseParticle_AnimateAndDie(self, time);
    else
        V_CBaseParticle_Animate(self, time);
    V_CBaseParticle_Contract(self, time);
    V_CBaseParticle_Expand(self, time);
    V_CBaseParticle_Fade(self, time);
    V_CBaseParticle_Spin(self, time);
    V_CBaseParticle_CalculateVelocity(self, time);
    V_CBaseParticle_CheckCollision(self, time);
}

/* ---- the interface ---- */
/* 1F8DA0: IBaseInterface_dtor */
void IBaseInterface_dtor(particleman_t *self) { self->vtbl = vtbl_IBaseInterface; }
/* 1F8DB0: IParticleMan_GetGravity */
float IParticleMan_GetGravity(particleman_t *self) { return self->m_flBaseGravity; }
/* 1F92A0: IParticleMan_IParticleMan */
void IParticleMan_IParticleMan(particleman_t *self) { self->vtbl = IParticleMan_vtbl; }
/* 1F9290: CParticleMan_CParticleMan */
void *CParticleMan_CParticleMan(void *memory)
{
    IParticleMan_IParticleMan(memory);
    ((particleman_t *)memory)->vtbl = CParticleMan_vtbl;
    return memory;
}

/* 1F8DC0: CParticleMan_ScalarDeletingDtor */
void *CParticleMan_ScalarDeletingDtor(particleman_t *self, int flags)
{
    IBaseInterface_dtor(self);
    if ((flags & 1) && self)
        free(self);
    return self;
}

/* 1F92B0: create_particleman */
void *create_particleman(void)
{
    void *memory = malloc(sizeof(particleman_t));

    return memory ? CParticleMan_CParticleMan(memory) : NULL;
}

/* 1F8E00: CParticleMan_SetUp */
void CParticleMan_SetUp(particleman_t *self, const cl_enginefunc_t *pEnginefuncs)
{
    memcpy(&gEngfuncs, pEnginefuncs, sizeof(cl_enginefunc_t));
    cl_pmanstats = gEngfuncs.pfnRegisterVariable("cl_pmanstats", "0", 0);
    g_lMaxParticleClassSize = PARTICLE_CLASS_SIZE;
}

/* 1F8E40: CParticleMan_Update - think and draw all particles */
void CParticleMan_Update(particleman_t *self)
{
    MemoryBlock *block;
    int nFree = 0;

    g_pParticleMan = self;
    CForceList_Update(&g_ForceList, gEngfuncs.GetClientTime());
    CFrustum_CalculateFrustum(g_cFrustum);
    CMiniMem_ProcessAll(CMiniMem_Instance());
    if (!cl_pmanstats || cl_pmanstats->value != 1)
        return;
    gEngfuncs.Con_NPrintf(15, "Number of Particles: %d", CMiniMem_Instance()->m_iTotalParticles);
    gEngfuncs.Con_NPrintf(16, "Particles Drawn: %d", CMiniMem_Instance()->m_iParticlesDrawn);
    CMiniMem_Instance();
    for (block = g_FreeList; block; block = block->next)
        nFree++;
    gEngfuncs.Con_NPrintf(17, "CMiniMem Free: %d%%", nFree * 100 / m_lMaxBlocks);
}

/* 1F8DF0: CParticleMan_GetGravity */
float CParticleMan_GetGravity(particleman_t *self) { return self->m_flGravity; }

/* 1F8EF0: CParticleMan_SetVariables */
void CParticleMan_SetVariables(particleman_t *self, float gravity, float viewX, float viewY, float viewZ)
{
    self->m_flGravity = gravity;
    VectorSet(g_vParticleViewAngles, viewX, viewY, viewZ);
}

/* 1F8F20: CParticleMan_ResetParticles */
void CParticleMan_ResetParticles(particleman_t *self)
{
    CMiniMem_Instance();
    CMiniMem_Reset();
    CForceList_Clear(&g_ForceList);
}

/* 1F8F40: CParticleMan_CreateParticle */
void *CParticleMan_CreateParticle(particleman_t *self, float x, float y, float z, float normalX, float normalY, float normalZ, void *sprite, float size, float brightness, const char *classname)
{
    CBaseParticle *particle = NewParticle(PARTICLE_CLASS_SIZE, CBaseParticle_vtbl);

    if (!particle)
        return NULL;
    V_CBaseParticle_InitializeSprite(particle, x, y, z, normalX, normalY, normalZ, sprite, size, brightness);
    strcpy_(particle->m_szClassname, classname);
    return particle;
}

/* 1F8FE0: CParticleMan_ApplyForce */
void CParticleMan_ApplyForce(particleman_t *self, float x, float y, float z, float dirX, float dirY, float dirZ, float radius, float strength, float duration)
{
    ForceMember *force = CForceList_AddForce(&g_ForceList);

    if (!force)
        return;
    VectorSet(force->m_vOrigin, x, y, z);
    VectorSet(force->m_vDirection, dirX, dirY, dirZ);
    force->m_flRadius = radius;
    force->m_flStrength = strength;
    force->m_flDieTime = gEngfuncs.GetClientTime() + duration;
}

/* 1F9040: CParticleMan_AddCustomParticleClassSize */
void CParticleMan_AddCustomParticleClassSize(particleman_t *self, unsigned size)
{
    if (size && (int)size > g_lMaxParticleClassSize)
        g_lMaxParticleClassSize = size;
    else if ((unsigned)g_lMaxParticleClassSize < PARTICLE_CLASS_SIZE)
        g_lMaxParticleClassSize = PARTICLE_CLASS_SIZE;
}

/* 1F9070: CParticleMan_RequestNewMemBlock */
void *CParticleMan_RequestNewMemBlock(particleman_t *self, int size)
{
    void *block;

    CMiniMem_Instance();
    block = CMiniMem_newBlock();
    if (!block)
        gEngfuncs.Con_DPrintf("Particleman is out of memory, too many particles");
    return block;
}

/* 1F90A0: CParticleMan_CoreInitializeSprite */
void CParticleMan_CoreInitializeSprite(particleman_t *self, CBaseParticle *particle, float x, float y, float z, float normalX, float normalY, float normalZ, void *sprite, float size, float brightness)
{
    CCoreTriangleEffect_InitializeSprite(particle, x, y, z, normalX, normalY, normalZ, sprite, size, brightness);
}

/* 1F90F0: CParticleMan_CoreThink */
void CParticleMan_CoreThink(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_Think(particle, time); }
/* 1F9110: CParticleMan_CoreDraw */
void CParticleMan_CoreDraw(particleman_t *self, CBaseParticle *particle) { CCoreTriangleEffect_Draw(particle); }
/* 1F9120: CParticleMan_CoreAnimate */
void CParticleMan_CoreAnimate(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_Animate(particle, time); }
/* 1F9140: CParticleMan_CoreAnimateAndDie */
void CParticleMan_CoreAnimateAndDie(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_AnimateAndDie(particle, time); }

/* 1F9160: CParticleMan_CoreExpand */
void CParticleMan_CoreExpand(particleman_t *self, CBaseParticle *particle, float time)
{
    xreal size;

    if (particle->m_flScaleSpeed == 0)
        return;
    size = ((xreal)time - particle->m_flTimeCreated) * particle->m_flScaleSpeed * TRIANGLE_FPS + particle->m_flOriginalSize;
    particle->m_flSize = size;
    if (size < 0.0001f)
        particle->m_flDieTime = time;
}

/* 1F91B0: CParticleMan_CoreContract */
void CParticleMan_CoreContract(particleman_t *self, CBaseParticle *particle, float time)
{
    xreal size;

    if (particle->m_flContractSpeed == 0)
        return;
    size = particle->m_flOriginalSize - ((xreal)time - particle->m_flTimeCreated) * particle->m_flContractSpeed * TRIANGLE_FPS;
    particle->m_flSize = size;
    if (size < 0.0001f)
        particle->m_flDieTime = time;
}

/* 1F9200: CParticleMan_CoreFade */
void CParticleMan_CoreFade(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_Fade(particle, time); }
/* 1F9220: CParticleMan_CoreSpin */
void CParticleMan_CoreSpin(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_Spin(particle, time); }
/* 1F9240: CParticleMan_CoreCalculateVelocity */
void CParticleMan_CoreCalculateVelocity(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_CalculateVelocity(particle, time); }
/* 1F9260: CParticleMan_CoreCheckCollision */
void CParticleMan_CoreCheckCollision(particleman_t *self, CBaseParticle *particle, float time) { CCoreTriangleEffect_CheckCollision(particle, time); }
/* 1F9280: CParticleMan_CoreCheckVisibility */
bool_t CParticleMan_CoreCheckVisibility(particleman_t *self, CBaseParticle *particle) { return CCoreTriangleEffect_CheckVisibility(particle); }
