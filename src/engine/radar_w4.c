/* radar_w4.c - model entities near a point (decompiled from default.xbe, 0x012000) */
#include "engine_w4.h"

GLOBAL(int, g_numWorldEntities);          /* 749D20 */
GLOBAL(unsigned char *, g_worldEntities[]); /* 785BC0: entity pointers (+0x6C0 origin, +0x70C model name) */
extern const char *g_specialModels[2];    /* 370F00: "models/hostage", "models/w_c4.mdl" */
extern const char *g_weaponModels[26];    /* 370F08: "models/w_ak47.mdl" ... "models/w_shield.mdl" */

#define ENT_ORIGIN(e) ((float *)((e) + 0x6C0))
#define ENT_MODEL(e) (*(char **)((e) + 0x70C))
#define ENT_F(e, o) (*(float *)((e) + (o)))

/* 012000: FindModelEntityInSphere - from entity *index on, the next entity whose model is a hostage, the C4 or a
 * weapon and whose box (20 units, a hostage 22x22x64) comes within radius of point.  On a hit returns 1 with *index past
 * it; the box, the model name and the squared distance are written even for an entity that is too far. */
int FindModelEntityInSphere(int *index, const float *point, float radius, float *origin, float *maxs, float *mins,
                            unsigned char *isWeapon, char *modelOut, float *distSq)
{
    if (*index < 0) *index = 0;
    for (int e = *index; e < g_numWorldEntities; e++) {
        unsigned char *ent = g_worldEntities[e];
        if (!ent) continue;
        char *model = ENT_MODEL(ent);
        if (!model || !strstr(model, ".mdl")) continue;
        int special = -1;
        for (int i = 0; i < 2; i++)
            if (!strncmp(model, g_specialModels[i], strlen(g_specialModels[i]))) { special = i; break; }
        if (special >= 0) {
            *isWeapon = 0;
            origin[0] = ENT_ORIGIN(ent)[0]; origin[1] = ENT_ORIGIN(ent)[1]; origin[2] = ENT_ORIGIN(ent)[2];
            if (!strncmp(model, "models/hostage", 14)) {
                if (ENT_F(ent, 0x285) - ENT_F(ent, 0x279) == 0.0f) continue;
                mins[0] = origin[0] - 11.0f; mins[1] = origin[1] - 11.0f; mins[2] = origin[2];
                maxs[0] = origin[0] + 11.0f; maxs[1] = origin[1] + 11.0f; maxs[2] = origin[2] + 64.0f;
                goto found;
            }
        } else {
            int w;
            for (w = 0; w < 26; w++) if (!strcmp(model, g_weaponModels[w])) break;
            if (w == 26) continue;
            *isWeapon = 1;
            origin[0] = ENT_ORIGIN(ent)[0]; origin[1] = ENT_ORIGIN(ent)[1]; origin[2] = ENT_ORIGIN(ent)[2];
        }
        mins[0] = origin[0] - 10.0f; mins[1] = origin[1] - 10.0f; mins[2] = origin[2];
        maxs[0] = origin[0] + 10.0f; maxs[1] = origin[1] + 10.0f; maxs[2] = origin[2] + 10.0f;
    found:
        *index = e + 1;
        { char *d = modelOut; const char *s = model; while ((*d++ = *s++)) ; }
        xreal r2 = (xreal)radius * radius;
        *distSq = 0.0f;
        for (int i = 0; i < 3; i++) {
            if (r2 < *distSq) break;
            xreal d;
            if (point[i] < mins[i]) d = (xreal)point[i] - mins[i];
            else if (!(point[i] > maxs[i])) d = 0.0f;
            else d = (xreal)point[i] - maxs[i];
            *distSq = d * d + *distSq;
        }
        if (!(r2 < *distSq)) return 1;
    }
    return 0;
}
