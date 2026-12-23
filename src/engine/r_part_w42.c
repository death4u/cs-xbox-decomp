/* r_part_w42.c - particles (GoldSrc r_part.c), agent w42 */
#define W42_DEFINES_R_RunParticleEffect
#define W42_DEFINES_R_SparkStreaks
#include "r_w42.h"

/* 082E60: R_InitBeams: the MAX_BEAMS beams, one zeroed hunk block */
void R_InitBeams(void)
{
    memblock_t *blk = malloc(sizeof(memblock_t) + MAX_BEAMS * sizeof(BEAM));
    if (blk) {
        blk->user = 0;
        blk->next = 0;
        blk->size = MAX_BEAMS * sizeof(BEAM);
        blk->prev = 0;
    }
    memset(blk + 1, 0, MAX_BEAMS * sizeof(BEAM));
    X_AddBlockToListTail(blk, &g_surfacePolyBlocks);
    cl_beams = (BEAM *)(blk + 1);
}

/* 082EB0: R_InitParticles: -particles N (at least 512), else 2048 particles; then the beams */
void R_InitParticles(void)
{
    int i = COM_CheckParm("-particles");
    unsigned size;
    memblock_t *blk;

    if (i) {
        r_numparticles = Q_atoi(com_argv[i + 1]);
        if (r_numparticles < 512)
            r_numparticles = 512;
    } else
        r_numparticles = 2048;
    size = r_numparticles * sizeof(particle_t);
    blk = malloc(size + sizeof(memblock_t));
    if (blk) {
        blk->user = 0;
        blk->next = 0;
        blk->size = size;
        blk->prev = 0;
    }
    memset(blk + 1, 0, size);
    X_AddBlockToListTail(blk, &g_surfacePolyBlocks);
    r_particles = (particle_t *)(blk + 1);
    R_InitBeams();
}

/* 082F40: R_EntityParticles: a sphere of particles around the entity, each on its own rotating normal */
void R_EntityParticles(cl_entity_t *ent)
{
    int i;
    particle_t *p;
    xreal angle, sy, cy, sp, cpx;
    float pitch, cp, f0, f2;
    xreal f1;

    if (r_avelocities[0][0] == 0.0f) {
        float *v = &r_avelocities[0][0];
        for (i = 0; i < 162 * 3; i++)
            W42_RAND(v[i], 0.0f, 2.55f);
    }
    for (i = 0; i < 162; i++) {
        angle = r_avelocities[i][0] * cl_time;
        sy = R_sin(angle);
        cy = R_cos(angle);
        angle = r_avelocities[i][1] * cl_time;
        pitch = angle;
        cpx = R_cos(angle);
        cp = cpx;
        f0 = cpx * cy;
        f1 = sy * cp;
        sp = R_sin(pitch);
        f2 = -sp;
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        p->color = 111;
        p->packedColor = 0;
        p->die = cl_time + 0.01;
        p->type = pt_explode;
        p->org[0] = (xreal)r_avertexnormals[i][0] * 64.0f + r_beamlength * f0 + ent->origin[0];
        p->org[1] = (xreal)r_avertexnormals[i][1] * 64.0f + r_beamlength * f1 + ent->origin[1];
        p->org[2] = (xreal)r_avertexnormals[i][2] * 64.0f + r_beamlength * f2 + ent->origin[2];
    }
}

/* 0830F0: R_ClearParticles: every particle and beam free */
void R_ClearParticles(void)
{
    int i;
    BEAM *b;

    free_particles = r_particles;
    active_particles = 0;
    r_active_tracers = 0;
    for (i = 0; i < r_numparticles; i++)
        r_particles[i].next = &r_particles[i + 1];
    r_particles[r_numparticles - 1].next = 0;
    b = cl_beams;
    memset(b, 0, MAX_BEAMS * sizeof(BEAM));
    cl_free_beams = b;
    cl_active_beams = 0;
    for (i = 0; i < MAX_BEAMS; i++)
        b[i].next = &b[i + 1];
    b[MAX_BEAMS - 1].next = 0;
}

/* 083170: R_FreeDeadParticles (eax = ppparticles): unlink the particles past their time (deathfunc first) */
void R_FreeDeadParticles(particle_t **ppparticles)
{
    particle_t *p, *kill;

    while ((kill = *ppparticles) != 0 && kill->die < cl_time) {
        if (kill->deathfunc)
            kill->deathfunc(kill);
        kill->deathfunc = 0;
        *ppparticles = kill->next;
        kill->next = free_particles;
        free_particles = kill;
    }
    for (p = *ppparticles; p; p = p->next) {
        while ((kill = p->next) != 0 && kill->die < cl_time) {
            if (kill->deathfunc)
                kill->deathfunc(kill);
            kill->deathfunc = 0;
            p->next = kill->next;
            kill->next = free_particles;
            free_particles = kill;
        }
    }
}

/* 0833D0: R_RunParticleEffect: count particles around org moving along dir; count 1024 is an explosion */
void R_RunParticleEffect(const float *org, const float *dir, int color, int count)
{
    int i, j;
    particle_t *p;

    for (i = 0; i < count; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        if (count == 1024) {
            p->die = cl_time + 5.0;
            p->color = r_ramp1_0;
            p->packedColor = 0;
            p->ramp = RandomLong(0, 3);
            if (i & 1) {
                p->type = pt_explode;
                for (j = 0; j < 3; j++) {
                    W42_RANDADD(p->org[j], org[j], -16.0f, 16.0f);
                    W42_RAND(p->vel[j], -256.0f, 256.0f);
                }
            } else {
                p->type = pt_explode2;
                for (j = 0; j < 3; j++) {
                    W42_RANDADD(p->org[j], org[j], -16.0f, 16.0f);
                    W42_RAND(p->vel[j], -256.0f, 256.0f);
                }
            }
        } else {
            W42_RANDPLUS(p->die, 0.0f, 0.4f, cl_time);
            p->packedColor = 0;
            p->color = (color & ~7) + RandomLong(0, 7);
            p->type = pt_slowgrav;
            for (j = 0; j < 3; j++) {
                W42_RANDADD(p->org[j], org[j], -8.0f, 8.0f);
                p->vel[j] = dir[j] * 15.0f;
            }
        }
    }
}

/* 083920: R_ParticleExplosion: 1024 particles in a sphere of radius 512 / 4 */
void R_ParticleExplosion(const float *org)
{
    int i, j;
    particle_t *p;

    for (i = 0; i < 1024; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        p->die = cl_time + 5.0;
        p->color = r_ramp1_0;
        p->packedColor = 0;
        p->ramp = RandomLong(0, 3);
        p->type = (i & 1) ? pt_explode : pt_explode2;
        do {
            for (j = 0; j < 3; j++)
                W42_RAND(p->vel[j], -512.0f, 512.0f);
        } while (p->vel[2] * p->vel[2] + p->vel[1] * p->vel[1] + p->vel[0] * p->vel[0] > 262144.0f);
        p->org[0] = p->vel[0] * 0.25f + org[0];
        p->org[1] = p->vel[1] * 0.25f + org[1];
        p->org[2] = p->vel[2] * 0.25f + org[2];
    }
}

/* 083A90: R_ParticleExplosion2: 512 blob particles cycling through colorLength colours */
void R_ParticleExplosion2(const float *org, int colorStart, int colorLength)
{
    int i, j, colorMod = 0;
    particle_t *p;

    for (i = 0; i < 512; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        p->packedColor = 0;
        p->die = cl_time + 0.3;
        p->type = pt_blob;
        p->color = colorStart + colorMod % colorLength;
        colorMod++;
        for (j = 0; j < 3; j++) {
            W42_RANDADD(p->org[j], org[j], -16.0f, 16.0f);
            W42_RAND(p->vel[j], -256.0f, 256.0f);
        }
    }
}

/* 083BF0: R_BlobExplosion: 1024 particles, alternately pt_blob2 (colours 150..155) and pt_blob (66..71) */
void R_BlobExplosion(const float *org)
{
    int i, j;
    particle_t *p;

    for (i = 0; i < 1024; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        W42_RANDPLUS(p->die, 1.0f, 1.4f, cl_time);
        if (i & 1) {
            p->type = pt_blob;
            p->color = RandomLong(66, 71);
        } else {
            p->type = pt_blob2;
            p->color = RandomLong(150, 155);
        }
        p->packedColor = 0;
        for (j = 0; j < 3; j++) {
            W42_RANDADD(p->org[j], org[j], -16.0f, 16.0f);
            W42_RAND(p->vel[j], -256.0f, 256.0f);
        }
    }
}

/* 083EB0: R_TracerParticles: one tracer (colour 4, length tracerlength) on the tracer list */
particle_t *R_TracerParticles(const float *org, const float *vel, float life)
{
    particle_t *p = free_particles;

    if (!p)
        return 0;
    free_particles = p->next;
    p->next = r_active_tracers;
    r_active_tracers = p;
    p->color = 4;
    p->die = life + cl_time;
    p->packedColor = 255;
    p->type = pt_static;
    p->ramp = tracerlength.value;
    VectorCopy(org, p->org);
    VectorCopy(vel, p->vel);
    return p;
}

/* 083F30: R_UserTracerParticle: a tracer of colour colorIndex (0..12) with a death callback */
void R_UserTracerParticle(const float *org, const float *vel, float life, int colorIndex, float length, byte deathcontext,
                          void (*deathfunc)(particle_t *p))
{
    particle_t *p = free_particles;

    if (colorIndex < 0) {
        Con_Printf("UserTracer with color < 0\n");
        return;
    }
    if (colorIndex > 12) {
        Con_Printf("UserTracer with color > %d\n", 12);
        return;
    }
    if (!p)
        return;
    free_particles = p->next;
    p->next = r_active_tracers;
    r_active_tracers = p;
    p->color = colorIndex;
    p->die = life + cl_time;
    p->ramp = length;
    p->packedColor = 255;
    p->type = pt_static;
    VectorCopy(org, p->org);
    VectorCopy(vel, p->vel);
    p->deathfunc = deathfunc;
    p->context = deathcontext;
}

/* 083FE0: R_SparkStreaks: count yellow (colour 5) streak tracers with speeds velocityMin..velocityMax */
void R_SparkStreaks(const float *pos, int count, int velocityMin, int velocityMax)
{
    int i, j;
    particle_t *p;
    xreal t;
    float vmin, vmax;

    for (i = 0; i < count; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = r_active_tracers;
        r_active_tracers = p;
        W42_RAND(t, 0.1f, 0.5f);
        p->color = 5;
        p->packedColor = 255;
        p->type = pt_grav;
        p->die = t + cl_time;
        p->ramp = 0.5f;
        vmax = velocityMax;
        vmin = velocityMin;
        for (j = 0; j < 3; j++) {
            p->org[j] = pos[j];
            W42_RAND(p->vel[j], vmin, vmax);
        }
    }
}

/* 084420: R_FlickerParticles: 15 rising blob particles (colour 254) */
void R_FlickerParticles(const float *org)
{
    int i, j;
    particle_t *p;

    for (i = 0; i < 15; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        for (j = 0; j < 3; j++) {
            p->org[j] = org[j];
            W42_RAND(p->vel[j], -32.0f, 32.0f);
        }
        W42_RAND(p->vel[2], 80.0f, 143.0f);
        p->ramp = 0;
        p->packedColor = 0;
        p->die = cl_time + 2.0;
        p->color = 254;
        p->type = pt_blob2;
    }
}

/* 084570: R_StreakSplash: count tracers along dir * speed, each with a random extra speed */
void R_StreakSplash(const float *pos, const float *dir, int color, int count, float speed, int velocityMin, int velocityMax)
{
    int i, j;
    particle_t *p;
    vec3_t initialVelocity;
    xreal t;
    float vmin, vmax;

    initialVelocity[0] = speed * dir[0];
    initialVelocity[1] = speed * dir[1];
    initialVelocity[2] = speed * dir[2];
    for (i = 0; i < count; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = r_active_tracers;
        r_active_tracers = p;
        W42_RAND(t, 0.1f, 0.5f);
        p->color = color;
        p->packedColor = 255;
        p->type = pt_grav;
        p->die = t + cl_time;
        p->ramp = 1.0f;
        vmax = velocityMax;
        vmin = velocityMin;
        for (j = 0; j < 3; j++) {
            p->org[j] = pos[j];
            W42_RANDADD(p->vel[j], initialVelocity[j], vmin, vmax);
        }
    }
}
