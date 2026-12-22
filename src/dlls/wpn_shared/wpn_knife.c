/* wpn_knife.c - CKnife (decompiled from default.xbe; regamedll wpn_knife.cpp, without the shield) */
#include "cs_weapons_w7.h"

typedef struct CKnife {
    CBasePlayerWeapon base;
    TraceResult m_trHit;        /* 160 */
    unsigned short m_usKnife;   /* 198 */
} CKnife;
#define WEAPON_KNIFE 29
#define KNIFE_WEIGHT 4
#define KNIFE_BODYHIT_VOLUME 128
#define KNIFE_WALLHIT_VOLUME 512
enum { KNIFE_IDLE, KNIFE_ATTACK1HIT, KNIFE_ATTACK2HIT, KNIFE_DRAW, KNIFE_STABHIT, KNIFE_STABMISS, KNIFE_MIDATTACK1HIT,
       KNIFE_MIDATTACK2HIT };
GLOBAL(void *, CKnife_vtable[]);    /* 35B1A8 */
void CKnife_Smack(void);            /* 1141E0: the think that decals the hit (not decompiled here) */

static float VEC_DUCK_HULL_MIN[3] = { -16, -16, -18 };
static float VEC_DUCK_HULL_MAX[3] = { 16, 16, 32 };

/* 1C90C0: CKnife_Spawn */
void CKnife_Spawn(CKnife *this)
{
    CBasePlayerWeapon *w = &this->base;
    Precache(w);
    w->pev->classname = MAKE_STRING("weapon_knife");
    w->m_iId = WEAPON_KNIFE;
    SET_MODEL(w->pev->pContainingEntity, "models/w_knife.mdl");
    w->m_iClip = -1;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C9120: CKnife_Precache */
void CKnife_Precache(CKnife *this)
{
    PRECACHE_MODEL("models/v_knife.mdl");
    PRECACHE_MODEL("models/w_knife.mdl");
    PRECACHE_SOUND("weapons/knife_deploy1.wav");
    PRECACHE_SOUND("weapons/knife_hit1.wav");
    PRECACHE_SOUND("weapons/knife_hit2.wav");
    PRECACHE_SOUND("weapons/knife_hit3.wav");
    PRECACHE_SOUND("weapons/knife_hit4.wav");
    PRECACHE_SOUND("weapons/knife_slash1.wav");
    PRECACHE_SOUND("weapons/knife_slash2.wav");
    PRECACHE_SOUND("weapons/knife_stab.wav");
    PRECACHE_SOUND("weapons/knife_hitwall1.wav");
    this->m_usKnife = PRECACHE_EVENT(1, "events/knife.sc");
}

/* 1C9280: CKnife_GetItemInfo (iFlags is left as it is) */
int CKnife_GetItemInfo(CKnife *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = 0;
    p->iMaxAmmo1 = -1;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = -1;
    p->iSlot = 2;
    p->iPosition = 1;
    p->iId = WEAPON_KNIFE;
    p->iWeight = KNIFE_WEIGHT;
    return 1;
}

/* 1C92D0: CKnife_Deploy */
int CKnife_Deploy(CKnife *this)
{
    CBasePlayerWeapon *w = &this->base;
    EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_ITEM, "weapons/knife_deploy1.wav", 0.3f, 2.4f, 0, PITCH_NORM);
    w->m_iSwing = 0;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_knife.mdl", "models/p_knife.mdl", KNIFE_DRAW, "knife", UseDecrement(w) != 0);
}

/* 1C9350: CKnife_DeployViewModel */
int CKnife_DeployViewModel(CKnife *this)
{
    CBasePlayerWeapon *w = &this->base;
    EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_ITEM, "weapons/knife_deploy1.wav", 0.3f, 2.4f, 0, PITCH_NORM);
    w->m_iSwing = 0;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_knife.mdl", KNIFE_DRAW, UseDecrement(w) != 0);
}

/* 1C93C0: FindHullIntersection: the hull trace hit something; find the nearest of the box corners' line traces */
void FindHullIntersection(const float *vecSrc, TraceResult *tr, float *mins, float *maxs, edict_t *pEntity)
{
    int i, j, k;
    float distance = 1e6f;
    float *minmaxs[2] = { mins, maxs };
    TraceResult tmpTrace;
    float vecHullEnd[3], vecEnd[3];
    float dx = (float)(((xreal)tr->vecEndPos[0] - vecSrc[0]) * 2);
    float dy = (float)(((xreal)tr->vecEndPos[1] - vecSrc[1]) * 2);
    xreal dz = ((xreal)tr->vecEndPos[2] - vecSrc[2]) * 2;
    vecHullEnd[0] = vecSrc[0] + dx;
    vecHullEnd[1] = vecSrc[1] + dy;
    vecHullEnd[2] = (float)(dz + vecSrc[2]);
    vecEnd[0] = vecHullEnd[0]; vecEnd[1] = vecHullEnd[1]; vecEnd[2] = vecHullEnd[2];
    W_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, pEntity, &tmpTrace);
    if (tmpTrace.flFraction < 1.0) {
        *tr = tmpTrace;
        return;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 2; k++) {
                vecEnd[0] = vecHullEnd[0] + minmaxs[i][0];
                vecEnd[1] = vecHullEnd[1] + minmaxs[j][1];
                vecEnd[2] = vecHullEnd[2] + minmaxs[k][2];
                W_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, pEntity, &tmpTrace);
                if (tmpTrace.flFraction < 1.0) {
                    xreal ex = (xreal)tmpTrace.vecEndPos[0] - vecSrc[0];
                    xreal ey = (xreal)tmpTrace.vecEndPos[1] - vecSrc[1];
                    xreal ez = (xreal)tmpTrace.vecEndPos[2] - vecSrc[2];
                    xreal thisDistance = W_sqrtx(ez * ez + ey * ey + ex * ex);
                    if (thisDistance < distance) {
                        *tr = tmpTrace;
                        distance = (float)thisDistance;
                    }
                }
            }
        }
    }
}

/* the end of the knife's reach: vecSrc + v_forward * dist (x and y products rounded to float as the original does) */
static inline void W_KnifeEnd(const float *vecSrc, float dist, float *vecEnd)
{
    globalvars_t *g = gpGlobals;
    float fy = g->v_forward[1] * dist;
    float fx = g->v_forward[0] * dist;
    vecEnd[2] = (float)((xreal)g->v_forward[2] * dist + vecSrc[2]);
    vecEnd[1] = vecSrc[1] + fy;
    vecEnd[0] = vecSrc[0] + fx;
}

/* the trace of a swing or stab: a line, then (server) a head hull, narrowed to the nearest corner of the hit */
static inline void W_KnifeTrace(CBasePlayerWeapon *w, const float *vecSrc, float *vecEnd, TraceResult *tr)
{
    W_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, w->m_pPlayer->pev->pContainingEntity, tr);
    if (tr->flFraction >= 1.0) {
        if (!g_bClientWeapons) TRACE_HULL(vecSrc, vecEnd, dont_ignore_monsters, head_hull, w->m_pPlayer->pev->pContainingEntity, tr);
        if (tr->flFraction < 1.0) {
            CBaseEntity *pHit = W_Instance(tr->pHit);
            if (!pHit || IsBSPModel(pHit))
                FindHullIntersection(vecSrc, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, w->m_pPlayer->pev->pContainingEntity);
            vecEnd[0] = tr->vecEndPos[0]; vecEnd[1] = tr->vecEndPos[1]; vecEnd[2] = tr->vecEndPos[2];
        }
    }
}

/* hit the world: the texture's sound and the wall hit */
static inline void W_KnifeHitWorld(CBasePlayerWeapon *w, TraceResult *tr, const float *vecSrc, const float *vecEnd)
{
    Vector3 src = { vecSrc[0], vecSrc[1], vecSrc[2] }, end;
    float dx = (float)(((xreal)vecEnd[0] - vecSrc[0]) * 2);
    float dy = (float)(((xreal)vecEnd[1] - vecSrc[1]) * 2);
    float dz = (float)(((xreal)vecEnd[2] - vecSrc[2]) * 2);
    end.x = vecSrc[0] + dx; end.y = vecSrc[1] + dy; end.z = vecSrc[2] + dz;
    TEXTURETYPE_PlaySound(tr, src, end, BULLET_PLAYER_CROWBAR);
    switch (RANDOM_LONG(0, 1)) {
    case 0:
    case 1:
        EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_ITEM, "weapons/knife_hitwall1.wav", 1.0f, ATTN_NORM, 0,
                       98 + RANDOM_LONG(0, 3));
        break;
    }
}

/* 1C95F0: CKnife_Swing */
int CKnife_Swing(CKnife *this, int fFirst)
{
    CBasePlayerWeapon *w = &this->base;
    int fDidHit = 0;
    TraceResult tr;
    float vecSrc[3], vecEnd[3];
    float flVol;
    if (!g_bClientWeapons) LagComp_Start(w->m_pPlayer, w);
    UTIL_MakeVectors(w->m_pPlayer->pev->v_angle);
    GetGunPosition(w->m_pPlayer, vecSrc);
    W_KnifeEnd(vecSrc, 48.0f, vecEnd);
    W_KnifeTrace(w, vecSrc, vecEnd, &tr);
    if (tr.flFraction >= 1.0) {
        if (fFirst) {
            SendWeaponAnim(w, KNIFE_ATTACK1HIT, UseDecrement(w) != 0);
            w->m_flNextPrimaryAttack = 1.0f;
            w->m_flNextSecondaryAttack = 1.2f;
            EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON,
                           RANDOM_LONG(0, 1) ? "weapons/knife_slash1.wav" : "weapons/knife_slash2.wav", 1.0f, ATTN_NORM, 0, 94);
            CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
        }
        goto done;
    }
    fDidHit = 1;
    switch ((w->m_iSwing++) % 2) {
    case 0: SendWeaponAnim(w, KNIFE_MIDATTACK1HIT, UseDecrement(w) != 0); break;
    case 1: SendWeaponAnim(w, KNIFE_MIDATTACK2HIT, UseDecrement(w) != 0); break;
    }
    w->m_flNextPrimaryAttack = 0.4f;
    w->m_flNextSecondaryAttack = 0.5f;
    flVol = 1.0f;
    if (!g_bClientWeapons) {
        CBaseEntity *pEntity = W_Instance(tr.pHit);
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
        W_ClearMultiDamage();
        Vector3 dir = { gpGlobals->v_forward[0], gpGlobals->v_forward[1], gpGlobals->v_forward[2] };
        if (w->m_flNextPrimaryAttack + 0.4 >= 0.0)
            TraceAttack(pEntity, w->m_pPlayer->pev, 15.0f, dir, &tr, DMG_NEVERGIB | DMG_BULLET);
        else
            TraceAttack(pEntity, w->m_pPlayer->pev, 20.0f, dir, &tr, DMG_NEVERGIB | DMG_BULLET);
        W_ApplyMultiDamage(w->m_pPlayer->pev, w->m_pPlayer->pev);
        if (Classify(pEntity) != CLASS_NONE && Classify(pEntity) != CLASS_MACHINE) {
            const char *s;
            switch (RANDOM_LONG(0, 3)) {
            case 0: s = "weapons/knife_hit1.wav"; goto snd;
            case 1: s = "weapons/knife_hit2.wav"; goto snd;
            case 2: s = "weapons/knife_hit3.wav"; goto snd;
            case 3: s = "weapons/knife_hit4.wav";
            snd:
                EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON, s, 1.0f, ATTN_NORM, 0, PITCH_NORM);
            }
            w->m_pPlayer->m_iWeaponVolume = KNIFE_BODYHIT_VOLUME;
            if (!IsAlive(pEntity)) {
                if (!g_bClientWeapons) LagComp_Finish();
                return 1;
            }
            flVol = 0.1f;
        } else {
            W_KnifeHitWorld(w, &tr, vecSrc, vecEnd);
        }
    }
    this->m_trHit = tr;
    w->m_pfnThink = (void *)CKnife_Smack;
    w->pev->nextthink = 0.2f;
    w->m_pPlayer->m_iWeaponVolume = (int)(flVol * (float)KNIFE_WALLHIT_VOLUME);
done:
    if (!g_bClientWeapons) LagComp_Finish();
    return fDidHit;
}

/* 1C9C40: CKnife_Stab */
int CKnife_Stab(CKnife *this, int fFirst)
{
    CBasePlayerWeapon *w = &this->base;
    int fDidHit = 0;
    TraceResult tr;
    float vecSrc[3], vecEnd[3];
    float flVol;
    if (!g_bClientWeapons) LagComp_Start(w->m_pPlayer, w);
    UTIL_MakeVectors(w->m_pPlayer->pev->v_angle);
    GetGunPosition(w->m_pPlayer, vecSrc);
    W_KnifeEnd(vecSrc, 32.0f, vecEnd);
    W_KnifeTrace(w, vecSrc, vecEnd, &tr);
    if (tr.flFraction >= 1.0) {
        if (fFirst) {
            SendWeaponAnim(w, KNIFE_STABMISS, UseDecrement(w) != 0);
            w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = 1.0f;
            EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON,
                           RANDOM_LONG(0, 1) ? "weapons/knife_slash1.wav" : "weapons/knife_slash2.wav", 1.0f, ATTN_NORM, 0, 94);
            CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
        }
        goto done;
    }
    fDidHit = 1;
    SendWeaponAnim(w, KNIFE_STABHIT, UseDecrement(w) != 0);
    w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = 1.1f;
    flVol = 1.0f;
    if (!g_bClientWeapons) {
        CBaseEntity *pEntity = W_Instance(tr.pHit);
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
        W_ClearMultiDamage();
        Vector3 dir = { gpGlobals->v_forward[0], gpGlobals->v_forward[1], gpGlobals->v_forward[2] };
        TraceAttack(pEntity, w->m_pPlayer->pev, 65.0f, dir, &tr, DMG_NEVERGIB | DMG_BULLET);
        W_ApplyMultiDamage(w->m_pPlayer->pev, w->m_pPlayer->pev);
        if (Classify(pEntity) != CLASS_NONE && Classify(pEntity) != CLASS_MACHINE) {
            EMIT_SOUND_DYN(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON, "weapons/knife_stab.wav", 1.0f, ATTN_NORM, 0, PITCH_NORM);
            w->m_pPlayer->m_iWeaponVolume = KNIFE_BODYHIT_VOLUME;
            if (!IsAlive(pEntity)) return 1;    /* (the lag compensation is not finished here) */
            flVol = 0.1f;
        } else {
            W_KnifeHitWorld(w, &tr, vecSrc, vecEnd);
        }
    }
    this->m_trHit = tr;
    w->m_pfnThink = (void *)CKnife_Smack;
    w->pev->nextthink = 0.2f;
    w->m_pPlayer->m_iWeaponVolume = (int)(flVol * (float)KNIFE_WALLHIT_VOLUME);
done:
    if (!g_bClientWeapons) LagComp_Finish();
    return fDidHit;
}

/* 1C95C0: CKnife_PrimaryAttack */
void CKnife_PrimaryAttack(CKnife *this)
{
    CKnife_Swing(this, 1);
}

/* 1C95D0: CKnife_SecondaryAttack */
void CKnife_SecondaryAttack(CKnife *this)
{
    CKnife_Stab(this, 1);
    this->base.pev->nextthink = 0.35f;
}

/* 1CA1C0: weapon_knife (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_knife(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CKnife, CKnife_vtable)
}
