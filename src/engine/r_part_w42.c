/* r_part_w42.c - particles (GoldSrc r_part.c), agent w42 */
#define W42_DEFINES_R_RunParticleEffect
#define W42_DEFINES_R_SparkStreaks
#define W42_DEFINES_R_FreeDeadParticles
#define W42_DEFINES_R_TracerParticles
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
            p->color = (short)ramp1[0];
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
        p->color = (short)ramp1[0];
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

/* 084710: R_ParticleBurst: a 32 x 32 shell of particles flying out to size units in life seconds */
void R_ParticleBurst(const float *org, int size, int color, float life)
{
    int i, j, k;
    particle_t *p;
    float dest0, dest1, lo, hi, speed;
    xreal dest2, dz, len, il;
    vec3_t dir;

    for (i = -16; i < 16; i++)
        for (j = -16; j < 16; j++)
            for (k = 0; k < 1; k++) {
                p = free_particles;
                if (!p)
                    return;
                free_particles = p->next;
                p->next = active_particles;
                active_particles = p;
                p->color = color + RandomLong(0, 10);
                p->packedColor = 0;
                p->type = pt_static;
                VectorCopy(org, p->org);
                hi = size;
                lo = -size;
                W42_RANDADD(dest0, org[0], lo, hi);
                W42_RANDADD(dest1, org[1], lo, hi);
                W42_RANDPLUS(dest2, lo, hi, org[2]);
                dir[0] = dest0 - p->org[0];
                dir[1] = dest1 - p->org[1];
                dz = dest2 - p->org[2];
                dir[2] = dz;
                len = R_sqrt(dz * dir[2] + (xreal)dir[1] * dir[1] + (xreal)dir[0] * dir[0]);
                if (len != 0.0f) {
                    il = 1.0f / len;
                    dir[0] = dir[0] * il;
                    dir[1] = dir[1] * il;
                    dir[2] = dir[2] * il;
                }
                speed = len / life;
                {
                    float _lo = -0.5f, _hi = 0.5f;
                    xreal _f = w42_frac(&_lo, &_hi);
                    p->die = ((xreal)_hi - _lo) * _f + _lo + life + cl_time;
                }
                p->vel[0] = speed * dir[0];
                p->vel[1] = speed * dir[1];
                p->vel[2] = speed * dir[2];
            }
}

/* 084A60: R_LavaSplash: a 32 x 32 grid of lava particles (colours 224..231) thrown up */
void R_LavaSplash(const float *org)
{
    int i, j, k;
    particle_t *p;
    float dir0, dir1, dir2;
    xreal len, il, vel;

    for (j = -128; j < 128; j += 8)
        for (i = -128; i < 128; i += 8)
            for (k = 0; k < 1; k++) {
                p = free_particles;
                if (!p)
                    return;
                free_particles = p->next;
                p->next = active_particles;
                active_particles = p;
                W42_RANDPLUS(p->die, 2.0f, 2.62f, cl_time);
                p->color = RandomLong(224, 231);
                p->packedColor = 0;
                p->type = pt_slowgrav;
                W42_RANDADD(dir0, i, 0.0f, 7.0f);
                W42_RANDADD(dir1, j, 0.0f, 7.0f);
                dir2 = 256.0f;
                p->org[0] = dir0 + org[0];
                p->org[1] = dir1 + org[1];
                W42_RANDADD(p->org[2], org[2], 0.0f, 63.0f);
                len = R_sqrt((xreal)dir1 * dir1 + (xreal)dir0 * dir0 + 65536.0f);
                if (len != 0.0f) {
                    il = 1.0f / len;
                    dir0 = dir0 * il;
                    dir1 = dir1 * il;
                    dir2 = il * 256.0f;
                }
                W42_RAND(vel, 50.0f, 113.0f);
                p->vel[0] = dir0 * vel;
                p->vel[1] = dir1 * vel;
                p->vel[2] = vel * dir2;
            }
}

/* 084DE0: R_LargeFunnel: a 17 x 17 grid of particles flying into org (or out of it, reverse) */
void R_LargeFunnel(const float *org, int reverse)
{
    int i, j;
    particle_t *p;
    vec3_t dir;
    float dest0, dest1, vel, dist;
    xreal z, total;

    for (i = -256; i <= 256; i += 32)
        for (j = -256; j <= 256; j += 32) {
            p = free_particles;
            if (!p)
                return;
            free_particles = p->next;
            p->next = active_particles;
            active_particles = p;
            if (reverse) {
                VectorCopy(org, p->org);
                dest0 = i + org[0];
                dest1 = j + org[1];
                W42_RANDADD(z, org[2], 100.0f, 800.0f);
                dir[0] = dest0 - p->org[0];
                dir[1] = dest1 - p->org[1];
                dir[2] = z - p->org[2];
            } else {
                p->org[0] = i + org[0];
                p->org[1] = j + org[1];
                W42_RANDADD(z, org[2], 100.0f, 800.0f);
                p->org[2] = z;
                dir[0] = org[0] - p->org[0];
                dir[1] = org[1] - p->org[1];
                dir[2] = org[2] - z;
            }
            p->color = 244;
            p->packedColor = 0;
            vel = z * 0.125f;
            p->type = pt_static;
            dist = R_sqrt((xreal)dir[2] * dir[2] + (xreal)dir[1] * dir[1] + (xreal)dir[0] * dir[0]);
            if (dist != 0.0f) {
                xreal il = 1.0f / (xreal)dist;
                dir[0] = dir[0] * il;
                dir[1] = dir[1] * il;
                dir[2] = il * dir[2];
            }
            if (vel < 64.0f)
                vel = 64.0f;
            W42_RANDPLUS(total, 64.0f, 128.0f, vel);
            p->vel[0] = dir[0] * total;
            p->vel[1] = dir[1] * total;
            p->vel[2] = dir[2] * total;
            p->die = dist / total + cl_time;
        }
}

/* 0850B0: R_TeleportSplash: an 8 x 8 x 14 block of particles flying out of org */
void R_TeleportSplash(const float *org)
{
    int i, j, k;
    particle_t *p;
    float dir0, dir1, dir2;
    xreal len, il, vel;

    for (i = -16; i < 16; i += 4)
        for (j = -16; j < 16; j += 4)
            for (k = -24; k < 32; k += 4) {
                p = free_particles;
                if (!p)
                    return;
                free_particles = p->next;
                p->next = active_particles;
                active_particles = p;
                W42_RANDPLUS(p->die, 0.2f, 0.34f, cl_time);
                p->color = RandomLong(7, 14);
                p->packedColor = 0;
                p->type = pt_slowgrav;
                dir0 = j * 8;
                dir1 = i * 8;
                dir2 = k * 8;
                {
                    float _lo = 0.0f, _hi = 3.0f;
                    xreal _f = w42_frac(&_lo, &_hi);
                    p->org[0] = ((xreal)_hi - _lo) * _f + i + org[0] + _lo;
                }
                {
                    float _lo = 0.0f, _hi = 3.0f;
                    xreal _f = w42_frac(&_lo, &_hi);
                    p->org[1] = ((xreal)_hi - _lo) * _f + org[1] + j + _lo;
                }
                {
                    float _lo = 0.0f, _hi = 3.0f;
                    xreal _f = w42_frac(&_lo, &_hi);
                    p->org[2] = ((xreal)_hi - _lo) * _f + org[2] + k + _lo;
                }
                len = R_sqrt((xreal)dir2 * dir2 + (xreal)dir1 * dir1 + (xreal)dir0 * dir0);
                if (len != 0.0f) {
                    il = 1.0f / len;
                    dir0 = dir0 * il;
                    dir1 = dir1 * il;
                    dir2 = il * dir2;
                }
                W42_RAND(vel, 50.0f, 113.0f);
                p->vel[0] = dir0 * vel;
                p->vel[1] = dir1 * vel;
                p->vel[2] = vel * dir2;
            }
}

/* 085470: R_ShowLine: a dotted line of particles (colour 75, 30 seconds) every 5 units; moves start to the end */
void R_ShowLine(float *start, const float *end)
{
    vec3_t dir;
    xreal len;
    particle_t *p;

    dir[0] = end[0] - start[0];
    dir[1] = end[1] - start[1];
    dir[2] = end[2] - start[2];
    len = VectorNormalize(dir);
    dir[0] = dir[0] * 5.0f;
    dir[1] = dir[1] * 5.0f;
    dir[2] = dir[2] * 5.0f;
    while (len > 0.0f) {
        len -= 5.0f;
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        VectorCopy(vec3_origin, p->vel);
        p->color = 75;
        p->packedColor = 0;
        p->type = pt_static;
        p->die = cl_time + 30.0;
        VectorCopy(start, p->org);
        start[0] = dir[0] + start[0];
        start[1] = dir[1] + start[1];
        start[2] = dir[2] + start[2];
    }
}

/* 085590: R_BloodStream: a stream of 100 blood drops along ndir (normalised in place) bending down, then speed / 5
 * clumps of three slower drops */
void R_BloodStream(const float *org, float *ndir, int pcolor, int speed)
{
    int i, j, accel, count;
    particle_t *p;
    xreal arcx, num, v0, v1, v2, af;
    float arc, t, a, numf, accelf, d0, d1, v0f;

    VectorNormalize(ndir);
    accel = speed;
    arcx = 0.05f;
    for (i = 0; i < 100; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        p->die = cl_time + 2.0;
        p->color = RandomLong(0, 9) + pcolor;
        p->packedColor = 0;
        p->type = pt_vox_grav;
        VectorCopy(org, p->org);
        t = ndir[2] - arcx;
        arcx -= 0.005;
        a = accel;
        p->vel[0] = (xreal)accel * ndir[0];
        p->vel[1] = a * ndir[1];
        p->vel[2] = a * t;
        accel = Q_ftol(accel - 0.00001);
    }
    count = speed / 5;
    arc = 0.075f;
    for (i = 0; i < count; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        p->die = cl_time + 3.0;
        p->color = RandomLong(0, 9) + pcolor;
        p->packedColor = 0;
        p->type = pt_vox_slowgrav;
        VectorCopy(org, p->org);
        t = ndir[2] - arc;
        d0 = ndir[0];
        d1 = ndir[1];
        arc = arc - 0.005;
        W42_RAND(num, 0.0f, 1.0f);
        accel = Q_ftol(speed * num);
        num = num * 1.7;
        numf = num;
        v0 = num * d0;
        v1 = numf * d1;
        t = numf * t;
        accelf = accel;
        p->vel[0] = (xreal)accel * v0;
        p->vel[1] = accelf * v1;
        p->vel[2] = accelf * t;
        for (j = 0; j < 2; j++) {
            p = free_particles;
            if (!p)
                return;
            free_particles = p->next;
            p->next = active_particles;
            active_particles = p;
            p->die = cl_time + 3.0;
            p->color = RandomLong(0, 9) + pcolor;
            p->packedColor = 0;
            p->type = pt_vox_slowgrav;
            W42_RANDADD(p->org[0], org[0], -1.0f, 1.0f);
            W42_RANDADD(p->org[1], org[1], -1.0f, 1.0f);
            W42_RANDPLUS(p->org[2], -1.0f, 1.0f, org[2]);
            t = ndir[2] - arc;
            v0f = numf * ndir[0];
            v1 = numf * ndir[1];
            v2 = numf * t;
            af = accelf;
            p->vel[0] = af * v0f;
            p->vel[1] = af * v1;
            p->vel[2] = af * v2;
        }
    }
}

/* 085AB0: R_Blood: speed / 2 bursts of 8 blood drops around org along ndir (normalised in place), each burst slower */
void R_Blood(const float *org, float *ndir, int pcolor, int speed)
{
    int i, j, count, pspeed;
    particle_t *p;
    vec3_t pos, vec;
    xreal s;

    pspeed = speed * 3;
    VectorNormalize(ndir);
    count = speed / 2;
    for (i = 0; i < count; i++) {
        W42_RANDADD(pos[0], org[0], -3.0f, 3.0f);
        W42_RANDADD(pos[1], org[1], -3.0f, 3.0f);
        W42_RANDADD(pos[2], org[2], -3.0f, 3.0f);
        W42_RANDADD(vec[0], ndir[0], -0.06f, 0.06f);
        W42_RANDADD(vec[1], ndir[1], -0.06f, 0.06f);
        W42_RANDPLUS(vec[2], -0.06f, 0.06f, ndir[2]);
        for (j = 0; j < 8; j++) {
            p = free_particles;
            if (!p)
                return;
            free_particles = p->next;
            p->next = active_particles;
            active_particles = p;
            p->die = cl_time + 1.5;
            p->color = RandomLong(0, 9) + pcolor;
            p->packedColor = 0;
            p->type = pt_vox_grav;
            W42_RANDPLUS(p->org[0], -1.0f, 1.0f, pos[0]);
            W42_RANDPLUS(p->org[1], -1.0f, 1.0f, pos[1]);
            W42_RANDPLUS(p->org[2], -1.0f, 1.0f, pos[2]);
            s = pspeed;
            p->vel[0] = vec[0] * s;
            p->vel[1] = vec[1] * s;
            p->vel[2] = s * vec[2];
        }
        pspeed -= speed;
    }
}

/* 085FA0: R_RocketTrail: particles every 3 units (1 for types >= 128, which mean type - 128, and for 7) from start to
 * end; start is moved along.  0 rocket, 1 smoke, 2 blood, 3 / 5 tracers, 4 slight blood, 6 voor trail, 7 a spiral
 * (type 135 = 7 skips VectorVectors: the original reads uninitialised right / up) */
void R_RocketTrail(float *start, const float *end, int type)
{
    vec3_t vec, right, up;
    float len, decf, s;
    int dec, j;
    particle_t *p;
    xreal c, angle, rad, rf;

    vec[0] = end[0] - start[0];
    vec[1] = end[1] - start[1];
    vec[2] = end[2] - start[2];
    len = VectorNormalize(vec);
    if (type == 7) {
        dec = 1;
        VectorVectors(vec, right, up);
    } else if (type < 128)
        dec = 3;
    else {
        type -= 128;
        dec = 1;
    }
    decf = dec;
    vec[0] = vec[0] * (xreal)dec;
    vec[1] = vec[1] * (xreal)dec;
    vec[2] = (xreal)dec * vec[2];
    while (len > 0.0f) {
        len = len - decf;
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        VectorCopy(vec3_origin, p->vel);
        p->die = cl_time + 2.0;
        switch ((unsigned)type) {
        case 0:     /* rocket trail */
            p->ramp = RandomLong(0, 3);
            p->color = ramp3[Q_ftol(p->ramp)];
            p->type = pt_fire;
            for (j = 0; j < 3; j++)
                W42_RANDADD(p->org[j], start[j], -3.0f, 3.0f);
            break;
        case 1:     /* smoke smoke */
            p->ramp = RandomLong(2, 5);
            p->color = ramp3[Q_ftol(p->ramp)];
            p->type = pt_fire;
            for (j = 0; j < 3; j++)
                W42_RANDADD(p->org[j], start[j], -3.0f, 3.0f);
            break;
        case 2:     /* blood */
            p->type = pt_grav;
            p->color = RandomLong(67, 74);
            for (j = 0; j < 3; j++)
                W42_RANDADD(p->org[j], start[j], -3.0f, 3.0f);
            break;
        case 3:
        case 5:     /* tracers */
            p->die = cl_time + 0.5;
            p->type = pt_static;
            if (type == 3)
                p->color = 52 + ((byte)r_tracercount & 4) * 2;
            else
                p->color = 230 + ((byte)r_tracercount & 4) * 2;
            VectorCopy(start, p->org);
            r_tracercount++;
            if (r_tracercount & 1) {
                p->vel[0] = vec[1] * 30.0f;
                p->vel[1] = vec[0] * -30.0f;
            } else {
                p->vel[0] = vec[1] * -30.0f;
                p->vel[1] = vec[0] * 30.0f;
            }
            break;
        case 4:     /* slight blood */
            p->type = pt_grav;
            p->color = RandomLong(67, 70);
            for (j = 0; j < 3; j++)
                W42_RANDADD(p->org[j], start[j], -3.0f, 3.0f);
            len -= 3.0f;
            break;
        case 6:     /* voor trail */
            p->ramp = RandomLong(0, 3);
            p->color = ramp3[Q_ftol(p->ramp)];
            p->type = pt_fire;
            VectorCopy(start, p->org);
            break;
        case 7:     /* a spiral around the line */
            angle = RandomLong(0, 0xFFFF);
            rad = RandomLong(8, 16);
            s = rad * R_sin(angle);
            c = R_cos(angle) * rad;
            p->org[0] = up[0] * c + right[0] * s + start[0];
            p->org[1] = up[1] * c + right[1] * s + start[1];
            p->org[2] = up[2] * c + right[2] * s + start[2];
            p->vel[0] = start[0] - p->org[0];
            p->vel[1] = start[1] - p->org[1];
            p->vel[2] = start[2] - p->org[2];
            p->vel[0] = p->vel[0] + p->vel[0];
            p->vel[1] = p->vel[1] + p->vel[1];
            p->vel[2] = p->vel[2] + p->vel[2];
            {   /* RandomFloat(96, 111) (07AAF0, called), its st0 result unrounded */
                float lo = 96.0f, hi = 111.0f;
                rf = w42_frac(&lo, &hi) * ((xreal)hi - lo) + lo;
            }
            p->vel[0] = vec[0] * rf + p->vel[0];
            p->vel[1] = vec[1] * rf + p->vel[1];
            p->vel[2] = rf * vec[2] + p->vel[2];
            p->type = pt_explode2;
            p->die = cl_time + 2.0;
            p->ramp = RandomLong(0, 3);
            p->color = ramp3[Q_ftol(p->ramp)];
            break;
        }
        p->packedColor = 0;
        start[0] = vec[0] + start[0];
        start[1] = vec[1] + start[1];
        start[2] = vec[2] + start[2];
    }
}
