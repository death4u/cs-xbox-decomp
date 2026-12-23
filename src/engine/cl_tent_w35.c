/* cl_tent_w35.c - client temp entities (cl_tent.c 0x033DE0..0x03B260), agent w35 */
#include <stddef.h>
#include "cl_w35.h"

#define I32(p, o) EF(p, o, int)
#define F32(p, o) EF(p, o, float)

/* 03A8A0: CL_TempEntInit - clears the temp entity pool and links its free list */
void CL_TempEntInit(void)
{
    int i;

    memset(gTempEnts, 0, sizeof(gTempEnts));
    for (i = 0; i < MAX_TEMP_ENTITIES_W35 - 1; i++)
        EF(gTempEnts + i * TE_SIZE, TE_NEXT, byte *) = gTempEnts + (i + 1) * TE_SIZE;
    EF(gTempEnts + i * TE_SIZE, TE_NEXT, byte *) = NULL;
    gpTempEntFree = gTempEnts;
    gpTempEntActive = NULL;
}

/* 03A8F0: CL_PrepareTEnt (esi = ent) - a fresh temp entity showing model */
void CL_PrepareTEnt(byte *ent, model_t *model)
{
    memset(ent + TE_ENTITY, 0, ENT_SIZE_W35);
    I32(ent, TE_FLAGS) = 0;
    EF(ent, 0x252, short) = 0;
    EF(ent, TE_ENTITY + ENT_MODEL_W35, model_t *) = model;
    F32(ent, TE_DIE) = (float)(cl_time + 0.75);
    I32(ent, 0x26A) = 0;
    I32(ent, 0x26E) = 0;
    F32(ent, TE_FADESPEED) = 0.5f;
    I32(ent, TE_HITSOUND) = 0;
    EF(ent, TE_CLIENTINDEX, short) = -1;
    F32(ent, TE_BOUNCEFACTOR) = 1.0f;
    EF(ent, TE_HITCALLBACK, void *) = NULL;
    EF(ent, TE_CALLBACK, void *) = NULL;
}

/* 03A950: CL_TempEntAlloc - a temp entity at org from the free list (NULL when none is free or without model) */
byte *CL_TempEntAlloc(const float *org, model_t *model)
{
    byte *ent = gpTempEntFree;

    if (!ent || !model)
        return NULL;
    gpTempEntFree = EF(ent, TE_NEXT, byte *);
    CL_PrepareTEnt(ent, model);
    I32(ent, TE_PRIORITY) = 0;
    memcpy(ent + TE_ENTITY + ENT_ORIGIN_W35, org, 12);
    EF(ent, TE_NEXT, byte *) = gpTempEntActive;
    gpTempEntActive = ent;
    return ent;
}

/* 03A9C0: CL_TempEntAllocNoModel - the same without a model (FTENT_NOMODEL) */
byte *CL_TempEntAllocNoModel(const float *org)
{
    byte *ent = gpTempEntFree;

    if (!ent)
        return NULL;
    gpTempEntFree = EF(ent, TE_NEXT, byte *);
    CL_PrepareTEnt(ent, NULL);
    I32(ent, TE_FLAGS) |= FTENT_NOMODEL;
    I32(ent, TE_PRIORITY) = 0;
    memcpy(ent + TE_ENTITY + ENT_ORIGIN_W35, org, 12);
    EF(ent, TE_NEXT, byte *) = gpTempEntActive;
    gpTempEntActive = ent;
    return ent;
}

/* 03AA30: CL_TempEntAllocHigh - a high priority temp entity: when none is free, it takes over the first active
 * low priority one */
byte *CL_TempEntAllocHigh(const float *org, model_t *model)
{
    byte *ent;

    if (!model)
        return NULL;
    ent = gpTempEntFree;
    if (!ent) {
        for (ent = gpTempEntActive; ent; ent = EF(ent, TE_NEXT, byte *))
            if (!I32(ent, TE_PRIORITY))
                break;
        if (!ent)
            return NULL;
    } else {
        gpTempEntFree = EF(ent, TE_NEXT, byte *);
        EF(ent, TE_NEXT, byte *) = gpTempEntActive;
        gpTempEntActive = ent;
    }
    CL_PrepareTEnt(ent, model);
    I32(ent, TE_PRIORITY) = TENTPRIORITY_HIGH;
    memcpy(ent + TE_ENTITY + ENT_ORIGIN_W35, org, 12);
    return ent;
}

/* 03AAB0: CL_TempEntPlaySound - the bounce sound of a temp entity hitting something (hitSound: the material) */
void CL_TempEntPlaySound(byte *pTemp, float damp)
{
    void *sounds[6] = { 0 };
    int n, zvel, isshell = 0, pitch;
    float fvol;
    xreal x;

    switch (I32(pTemp, TE_HITSOUND)) {
    case 1:     /* BOUNCE_GLASS */
        sounds[0] = TRES(0x74872C); sounds[1] = TRES(0x7486DC); sounds[2] = TRES(0x74871C);
        n = 3; fvol = 0.8f;
        break;
    case 2:     /* BOUNCE_METAL */
        sounds[0] = TRES(0x7486FC); sounds[1] = TRES(0x7486D8); sounds[2] = TRES(0x748734);
        n = 3; fvol = 0.8f;
        break;
    case 4:     /* BOUNCE_FLESH */
        sounds[0] = TRES(0x748718); sounds[1] = TRES(0x7486A0); sounds[2] = TRES(0x748694);
        sounds[3] = TRES(0x7486B8); sounds[4] = TRES(0x748720); sounds[5] = TRES(0x748684);
        n = 6; fvol = 0.8f;
        break;
    case 8:     /* BOUNCE_WOOD */
        sounds[0] = TRES(0x7486E0); sounds[1] = TRES(0x748680); sounds[2] = TRES(0x7486B0);
        n = 3; fvol = 0.8f;
        break;
    case 0x10:  /* BOUNCE_SHRAP: ricochets */
        sounds[0] = TRES(0x7486A4); sounds[1] = TRES(0x7486CC); sounds[2] = TRES(0x748700);
        sounds[3] = TRES(0x7486BC); sounds[4] = TRES(0x748724);
        n = 5; fvol = 0.8f;
        break;
    case 0x20:  /* BOUNCE_SHELL */
        isshell = 1;
        sounds[0] = TRES(0x748674); sounds[1] = TRES(0x7486A8); sounds[2] = TRES(0x74870C);
        n = 3; fvol = 0.8f;
        break;
    case 0x40:  /* BOUNCE_CONCRETE */
        sounds[0] = TRES(0x748688); sounds[1] = TRES(0x7486C4); sounds[2] = TRES(0x748710);
        n = 3; fvol = 0.8f;
        break;
    case 0x80:  /* BOUNCE_SHOTSHELL */
        sounds[0] = TRES(0x74869C); sounds[1] = TRES(0x748730); sounds[2] = TRES(0x748714);
        n = 3; fvol = 0.5f; isshell = 1;
        break;
    default:
        return;
    }

    zvel = Q_ftol(F32(pTemp, TE_ENTITY + ENT_BASEVEL + 8));
    if (zvel < 0)
        zvel = -zvel;
    if (isshell) {
        /* the first bounce, then one in four */
        if (zvel < 200 && RandomLong(0, 3))
            return;
    } else if (RandomLong(0, 5)) {
        return;
    }
    if (n <= 0 || !(damp > 0.0))
        return;
    x = zvel * (isshell ? (double)(1.0 / 350.0) : (double)(1.0 / 450.0));
    if (1.0 < x)
        x = 1.0;
    fvol = (float)(fvol * x);
    if (RandomLong(0, 3) == 0 && !isshell)
        pitch = RandomLong(90, 124);
    else
        pitch = 100;
    S_StartDynamicSound(-1, 0, (const char *)sounds[RandomLong(0, n - 1)], (float *)(pTemp + TE_ENTITY + ENT_ORIGIN_W35),
                        fvol, 1.0f, pitch, 1);
}

/* 03AE00: CL_TEntAddVisible - a temp entity's cl_entity_t into the visible list when its box is in the PVS and the
 * client dll wants it */
int CL_TEntAddVisible(byte *ent)
{
    float mins[3], maxs[3];
    byte *model = EF(ent, ENT_MODEL_W35, byte *);
    int i;

    if (!model)
        return 0;
    for (i = 0; i < 3; i++) {
        mins[i] = F32(model, MOD_MINS_W35 + 4 * i) + F32(ent, ENT_ORIGIN_W35 + 4 * i);
        maxs[i] = F32(model, MOD_MAXS_W35 + 4 * i) + F32(ent, ENT_ORIGIN_W35 + 4 * i);
    }
    if (!PVSNode(EF(cl_worldmodel, MOD_NODES_W35, void *), mins, maxs))
        return 0;
    memcpy(ent + ENT_CURANGLES, ent + ENT_ANGLES_W35, 12);
    memcpy(ent + ENT_PREVANGLES, ent + ENT_ANGLES_W35, 12);
    model = EF(ent, ENT_MODEL_W35, byte *);   /* model->name */
    if (cl_funcs_pAddEntity && cl_funcs_pAddEntity(ET_TEMPENTITY, ent, model ? (const char *)model : g_szEmpty)) {
        g_pfnHook378620();
        if (cl_numvisedicts < MAX_VISEDICTS)
            g_worldEntities[cl_numvisedicts++] = ent;
    }
    return 1;
}

/* 03AF20: CL_TempEntUpdate - the client dll moves, animates and adds the temp entities */
void CL_TempEntUpdate(void)
{
    if (cl_worldmodel && cl_funcs_pTempEntUpdate)
        cl_funcs_pTempEntUpdate(cl_time - cl_oldtime, cl_time, movevars.gravity, &gpTempEntFree, &gpTempEntActive,
                                (int (*)(byte *))W35FN(CL_TEntAddVisible), (void (*)(byte *, float))W35FN(CL_TempEntPlaySound));
}

/* S_PrecacheSound's test, inlined by the original: no sound when the sound system is off */
static void *w35_precachesound(const char *name)
{
    if (!sound_started || nosound.value != 0)
        return NULL;
    return S_FindName(name, NULL);
}

static model_t *w35_loadmodel(const char *name)
{
    model_t *mod;

    mod = Mod_FindName(name, 0);
    mod = Mod_LoadModel(mod, 1, 0);
    EF(mod, 0x40, int) = 3;               /* needload: keep it loaded */
    return mod;
}

/* 033DE0: CL_InitTEnts - the tracer cvars, the temp entities' sounds and models, the pool */
void CL_InitTEnts(void)
{
    static const struct { const char *name; int addr; } sounds[] = {
        { "weapons/ric1.wav", 0x7486A4 }, { "weapons/ric2.wav", 0x7486CC }, { "weapons/ric3.wav", 0x748700 },
        { "weapons/ric4.wav", 0x7486BC }, { "weapons/ric5.wav", 0x748724 },
        { "weapons/explode3.wav", 0x74868C }, { "weapons/explode4.wav", 0x748708 }, { "weapons/explode5.wav", 0x7486AC },
        { "player/pl_shell1.wav", 0x748674 }, { "player/pl_shell2.wav", 0x7486A8 }, { "player/pl_shell3.wav", 0x74870C },
        { "weapons/sshell1.wav", 0x74869C }, { "weapons/sshell2.wav", 0x748730 }, { "weapons/sshell3.wav", 0x748714 },
        { "debris/wood1.wav", 0x7486E0 }, { "debris/wood2.wav", 0x748680 }, { "debris/wood3.wav", 0x7486B0 },
        { "debris/metal1.wav", 0x7486FC }, { "debris/metal2.wav", 0x7486D8 }, { "debris/metal3.wav", 0x748734 },
        { "debris/glass1.wav", 0x74872C }, { "debris/glass2.wav", 0x7486DC }, { "debris/glass3.wav", 0x74871C },
        { "debris/concrete1.wav", 0x748688 }, { "debris/concrete2.wav", 0x7486C4 }, { "debris/concrete3.wav", 0x748710 },
        { "debris/flesh1.wav", 0x748718 }, { "debris/flesh2.wav", 0x7486A0 }, { "debris/flesh3.wav", 0x748694 },
        { "debris/flesh5.wav", 0x7486B8 }, { "debris/flesh6.wav", 0x748720 }, { "debris/flesh7.wav", 0x748684 },
        { "player/geiger1.wav", 0x748690 }, { "player/geiger2.wav", 0x74867C }, { "player/geiger3.wav", 0x748698 },
        { "player/geiger4.wav", 0x7486B4 }, { "player/geiger5.wav", 0x748678 }, { "player/geiger6.wav", 0x7486D0 },
    };
    static const struct { const char *name; int addr; } models[] = {
        { "sprites/dot.spr", 0x7486D4 }, { "sprites/white.spr", 0x748728 }, { "sprites/animglow01.spr", 0x7486C8 },
        { "sprites/muzzleflash1.spr", 0x7486F0 }, { "sprites/muzzleflash2.spr", 0x7486F4 },
        { "sprites/muzzleflash3.spr", 0x7486F8 }, { "sprites/richo1.spr", 0x7486C0 }, { "sprites/shellchrome.spr", 0x748704 },
    };
    unsigned i;

    Cvar_RegisterVariable(&tracerspeed);
    Cvar_RegisterVariable(&traceroffset);
    Cvar_RegisterVariable(&tracerlength);
    Cvar_RegisterVariable(&tracerred);
    Cvar_RegisterVariable(&tracergreen);
    Cvar_RegisterVariable(&tracerblue);
    Cvar_RegisterVariable(&traceralpha);
    for (i = 0; i < sizeof(sounds) / sizeof(sounds[0]); i++)
        TRES(sounds[i].addr) = w35_precachesound(sounds[i].name);
    XPR_LoadBundle("launcher_common");
    for (i = 0; i < sizeof(models) / sizeof(models[0]); i++)
        TRES(models[i].addr) = w35_loadmodel(models[i].name);
    CL_TempEntInit();
}

/* 034740: R_RicochetSound - one of the five ricochet sounds at pos */
void R_RicochetSound(float *pos)
{
    void *sfx;

    switch (RandomLong(0, 4)) {
    case 0: sfx = TRES(0x7486A4); break;
    case 1: sfx = TRES(0x7486CC); break;
    case 2: sfx = TRES(0x748700); break;
    case 3: sfx = TRES(0x7486BC); break;
    case 4: sfx = TRES(0x748724); break;
    default: return;
    }
    S_StartDynamicSound(-1, 0, (const char *)sfx, pos, 1.0f, 1.0f, 100, 1);
}

/* 034810: R_TracerEffect - a tracer particle from start toward end (tracerspeed, traceroffset); start moves along */
void R_TracerEffect(float *start, float *end)
{
    float dz, len, inv, t0, s1, s2, vel[3];
    xreal a, b, ib, idz, r;

    if (tracerspeed.value <= 0)
        tracerspeed.value = 3;
    a = (xreal)end[0] - start[0];
    b = (xreal)end[1] - start[1];
    dz = end[2] - start[2];
    len = (float)w33_sqrt(a * a + b * b + (xreal)dz * dz);
    r = 1.0f / (xreal)len;                /* the unrounded quotient for x, its float for y and z */
    inv = (float)r;
    t0 = (float)(r * a);
    ib = inv * b;
    idz = (xreal)inv * dz;
    r = RandomLong(-10, 9) + (xreal)traceroffset.value;
    s1 = (float)(r * ib);
    s2 = (float)(r * idz);
    start[0] = (float)(t0 * r + start[0]);
    start[1] = s1 + start[1];
    start[2] = s2 + start[2];
    vel[0] = tracerspeed.value * t0;
    vel[1] = (float)(tracerspeed.value * ib);
    vel[2] = (float)(tracerspeed.value * idz);
    efx_R_TracerParticles(start, vel, len / tracerspeed.value);
}
