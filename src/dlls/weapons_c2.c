/* weapons_c2.c - CBasePlayerItem, CBasePlayerWeapon and the weapon tables (decompiled from default.xbe; ReGameDLL weapons.cpp) */
#include "weapons_c2.h"

GLOBAL(TYPEDESCRIPTION, CBaseAnimating_m_SaveData[5]);
GLOBAL(TYPEDESCRIPTION, CBasePlayerItem_m_SaveData[3]);
double sqrt(double);
#define SVC_WEAPONANIM 35
#define EF_MUZZLEFLASH 2

/* 136740: BulletInfo_BulletInfo */
BulletInfo *BulletInfo_BulletInfo(BulletInfo *self, float srcx, float srcy, float srcz, float dirx, float diry, float dirz, float flSpread, float flDamage, float flBulletType)
{
    VectorSet(self->vecSrc, srcx, srcy, srcz);
    VectorSet(self->vecDirShooting, dirx, diry, dirz);
    self->pevAttacker = NULL;
    self->flSpread = flSpread;
    self->flDistance = 8192;
    self->flRangeModifier = 1;
    self->iPenetration = 1;
    self->iBulletType = (int)flBulletType;
    self->iDamage = (int)flDamage;
    self->shared_rand = 0;
    for (int i = 0; i < 3; i++) self->vecRandom[i] = g_engfuncs.pfnRandomFloat(-flSpread, flSpread);
    return self;
}

/* 1367F0: MaxAmmoCarry */
int MaxAmmoCarry(string_t iszName)
{
    for (int i = 0; i < MAX_WEAPONS; i++) {
        ItemInfo *info = &g_ItemInfoArray[i];
        if (info->pszAmmo1 && FStrEq(STRING(iszName), info->pszAmmo1)) return info->iMaxAmmo1;
        if (info->pszAmmo2 && FStrEq(STRING(iszName), info->pszAmmo2)) return info->iMaxAmmo2;
    }
    g_engfuncs.pfnAlertMessage(at_console, "MaxAmmoCarry() doesn't recognize '%s'!\n", STRING(iszName));
    return -1;
}

/* --- damage of several pellets is collected and applied at once --- */

/* 1368D0: ApplyMultiDamage */
void ApplyMultiDamage(entvars_t *pevInflictor, entvars_t *pevAttacker)
{
    if (gMultiDamage.pEntity) V_CBaseEntity_TakeDamage(gMultiDamage.pEntity, pevInflictor, pevAttacker, gMultiDamage.amount, gMultiDamage.type);
}

/* 136900: AddMultiDamage */
void AddMultiDamage(entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType)
{
    if (!pEntity) return;
    gMultiDamage.type |= bitsDamageType;
    if (pEntity != gMultiDamage.pEntity) {
        if (gMultiDamage.pEntity) V_CBaseEntity_TakeDamage(gMultiDamage.pEntity, pevInflictor, pevInflictor, gMultiDamage.amount, gMultiDamage.type);
        gMultiDamage.pEntity = pEntity;
        gMultiDamage.amount = 0;
    }
    gMultiDamage.amount += flDamage;
}

static inline void WriteVector(const float *v)
{
    for (int i = 0; i < 3; i++) WRITE_COORD(v[i]);
}

/* 136960: EjectBrass (two shells for dual weapons; the client picks by the offsets) */
void EjectBrass(const float *origin, const float *velocity, int entindex, const float *offset, const float *offset2, float rotation, int model, int soundtype, const float *velocity2)
{
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, origin, NULL);
    WRITE_BYTE(98);                     /* an Xbox temp entity */
    WriteVector(origin);
    WriteVector(velocity);
    WRITE_ANGLE(rotation);
    WRITE_SHORT(model);
    WRITE_BYTE(soundtype);
    WRITE_BYTE(entindex);
    WriteVector(offset);
    WriteVector(offset2);
    WriteVector(velocity2);
    WRITE_BYTE(25);                     /* 2.5 seconds */
    MESSAGE_END();
}

/* 136A60: AddAmmoNameToAmmoRegistry */
void AddAmmoNameToAmmoRegistry(const char *szAmmoname)
{
    for (int i = 0; i < MAX_AMMO_SLOTS; i++)
        if (g_AmmoInfoArray[i].pszName && stricmp(g_AmmoInfoArray[i].pszName, szAmmoname) == 0) return;     /* already there */
    giAmmoIndex++;
    if (giAmmoIndex >= MAX_AMMO_SLOTS) giAmmoIndex = 0;
    g_AmmoInfoArray[giAmmoIndex].pszName = szAmmoname;
    g_AmmoInfoArray[giAmmoIndex].iId = giAmmoIndex;
}

/* 136AB0: UTIL_PrecacheOtherWeapon */
void UTIL_PrecacheOtherWeapon(const char *szClassname)
{
    edict_t *pent = g_engfuncs.pfnCreateNamedEntity(MAKE_STRING(szClassname));
    if (ENT_IS_NULL(pent)) {
        g_engfuncs.pfnAlertMessage(at_console, "NULL Ent in UTIL_PrecacheOtherWeapon\n");
        return;
    }
    CBaseEntity *entity = Instance(ENT(VARS(pent)));
    if (entity) {
        ItemInfo info;
        V_CBaseEntity_Precache(entity);
        memset(&info, 0, sizeof(info));
        if (V_CBasePlayerItem_GetItemInfo(entity, &info)) {
            g_ItemInfoArray[info.iId] = info;
            if (info.pszAmmo1 && *info.pszAmmo1) AddAmmoNameToAmmoRegistry(info.pszAmmo1);
            if (info.pszAmmo2 && *info.pszAmmo2) AddAmmoNameToAmmoRegistry(info.pszAmmo2);
        }
    }
    g_engfuncs.pfnRemoveEntity(pent);
}

GLOBAL(cvar_t, cv_sv_bulletassist);
GLOBAL(cvar_t, cv_sv_assistmindistance);
GLOBAL(cvar_t, cv_sv_assistmaxdistance);
GLOBAL(short, g_sModelIndexFireball);
GLOBAL(short, g_sModelIndexWExplosion);
GLOBAL(short, g_sModelIndexSmoke);
GLOBAL(short, g_sModelIndexBubbles);
GLOBAL(short, g_sModelIndexBloodSpray);
GLOBAL(short, g_sModelIndexBloodDrop);
GLOBAL(short, g_sModelIndexSmokePuff);
GLOBAL(short, g_sModelIndexFireball2);
GLOBAL(short, g_sModelIndexFireball3);
GLOBAL(short, g_sModelIndexFireball4);
GLOBAL(short, g_sModelIndexRadio);
GLOBAL(short, g_sModelIndexCTGhost);
GLOBAL(short, g_sModelIndexTGhost);
GLOBAL(short, g_sModelIndexC4Glow);
GLOBAL(short, g_sModelIndexLaser);
GLOBAL(short, g_sModelIndexLaserDot);

/* 136B90: W_Precache */
void W_Precache(void)
{
    static const struct { byte isWeapon; const char *name; } entities[] = {
        { 0, "item_kevlar" }, { 0, "item_assaultsuit" }, { 0, "item_thighpack" }, { 1, "weapon_awp" }, { 0, "ammo_338magnum" }, { 1, "weapon_g3sg1" },
        { 1, "weapon_ak47" }, { 1, "weapon_scout" }, { 0, "ammo_762nato" }, { 1, "weapon_m249" }, { 0, "ammo_556natobox" }, { 1, "weapon_m4a1" },
        { 1, "weapon_sg552" }, { 1, "weapon_aug" }, { 1, "weapon_sg550" }, { 0, "ammo_556nato" }, { 1, "weapon_m3" }, { 1, "weapon_xm1014" },
        { 0, "ammo_buckshot" }, { 1, "weapon_usp" }, { 1, "weapon_mac10" }, { 1, "weapon_ump45" }, { 0, "ammo_45acp" }, { 1, "weapon_fiveseven" },
        { 1, "weapon_p90" }, { 0, "ammo_57mm" }, { 1, "weapon_deagle" }, { 0, "ammo_50ae" }, { 1, "weapon_p228" }, { 0, "ammo_357sig" },
        { 1, "weapon_knife" }, { 1, "weapon_glock18" }, { 1, "weapon_mp5navy" }, { 1, "weapon_tmp" }, { 1, "weapon_elite" }, { 0, "ammo_9mm" },
        { 1, "weapon_flashbang" }, { 1, "weapon_hegrenade" }, { 1, "weapon_smokegrenade" }, { 1, "weapon_c4" }, { 1, "weapon_galil" },
        { 1, "weapon_famas" }, { 1, "weapon_shieldgun" },
    };
    static const struct { short *index; const char *sprite; } sprites[] = {
        { &g_sModelIndexFireball, "sprites/zerogxplode.spr" }, { &g_sModelIndexWExplosion, "sprites/WXplo1.spr" },
        { &g_sModelIndexSmoke, "sprites/steam1.spr" }, { &g_sModelIndexBubbles, "sprites/bubble.spr" },
        { &g_sModelIndexBloodSpray, "sprites/bloodspray.spr" }, { &g_sModelIndexBloodDrop, "sprites/blood.spr" },
        { &g_sModelIndexSmokePuff, "sprites/smokepuff.spr" }, { &g_sModelIndexFireball2, "sprites/eexplo.spr" },
        { &g_sModelIndexFireball3, "sprites/fexplo.spr" }, { &g_sModelIndexFireball4, "sprites/fexplo1.spr" },
        { &g_sModelIndexRadio, "sprites/radio.spr" }, { &g_sModelIndexCTGhost, "sprites/b-tele1.spr" },
        { &g_sModelIndexTGhost, "sprites/c-tele1.spr" }, { &g_sModelIndexC4Glow, "sprites/ledglow.spr" },
        { &g_sModelIndexLaser, "sprites/laserbeam.spr" }, { &g_sModelIndexLaserDot, "sprites/laserdot.spr" },
    };
    static const struct { byte isSound; const char *name; } files[] = {
        { 0, "models/grenade.mdl" }, { 0, "sprites/explode1.spr" }, { 1, "weapons/debris1.wav" }, { 1, "weapons/debris2.wav" },
        { 1, "weapons/debris3.wav" }, { 1, "weapons/grenade_hit1.wav" }, { 1, "weapons/grenade_hit2.wav" }, { 1, "weapons/grenade_hit3.wav" },
        { 1, "weapons/bullet_hit1.wav" }, { 1, "weapons/bullet_hit2.wav" }, { 1, "items/weapondrop1.wav" }, { 1, "weapons/generic_reload.wav" },
        { 1, "weapon/bombpu.wav" }, { 1, "weapon_switch.wav" }, { 0, "models/grenade.mdl" }, { 0, "sprites/explode1.spr" },
    };
    memset(g_ItemInfoArray, 0, sizeof(ItemInfo) * MAX_WEAPONS);
    memset(g_AmmoInfoArray, 0, sizeof(AmmoInfo) * MAX_AMMO_SLOTS);
    giAmmoIndex = 0;
    g_engfuncs.pfnCVarRegister(&cv_sv_bulletassist);
    g_engfuncs.pfnCVarRegister(&cv_sv_assistmindistance);
    g_engfuncs.pfnCVarRegister(&cv_sv_assistmaxdistance);

    if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules)) UTIL_PrecacheOther("weaponbox");
    for (unsigned i = 0; i < sizeof(entities) / sizeof(entities[0]); i++) {
        if (entities[i].isWeapon) UTIL_PrecacheOtherWeapon(entities[i].name);
        else UTIL_PrecacheOther(entities[i].name);
    }
    for (unsigned i = 0; i < sizeof(sprites) / sizeof(sprites[0]); i++) *sprites[i].index = PRECACHE_MODEL(sprites[i].sprite);
    for (unsigned i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        if (files[i].isSound) PRECACHE_SOUND(files[i].name);
        else PRECACHE_MODEL(files[i].name);
    }
}

/* --- CBasePlayerItem --- */

/* 137150: CBasePlayerItem_Save */
int CBasePlayerItem_Save(void *self, void *save)
{
    if (!CBaseDelay_Save(self, save)) return 0;
    if (!CSave_WriteFields(save, "CBaseAnimating", self, CBaseAnimating_m_SaveData, 5)) return 0;
    return CSave_WriteFields(save, "CBasePlayerItem", self, CBasePlayerItem_m_SaveData, 3);
}

/* inlined in the original */
static int CBasePlayerItem_Restore(void *self, void *restore)
{
    if (!CBaseAnimating_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CBasePlayerItem", self, CBasePlayerItem_m_SaveData, 3);
}

GLOBAL(TYPEDESCRIPTION, CBasePlayerWeapon_m_SaveData[7]);

/* 1371A0: CBasePlayerWeapon_Save */
int CBasePlayerWeapon_Save(CBasePlayerWeapon *self, void *save)
{
    if (!CBasePlayerItem_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CBasePlayerWeapon", self, CBasePlayerWeapon_m_SaveData, 7);
}

/* 1371D0: CBasePlayerWeapon_Restore */
int CBasePlayerWeapon_Restore(CBasePlayerWeapon *self, void *restore)
{
    if (!CBasePlayerItem_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CBasePlayerWeapon", self, CBasePlayerWeapon_m_SaveData, 7);
}

/* 137220: CBasePlayerItem_SetObjectCollisionBox */
void CBasePlayerItem_SetObjectCollisionBox(CBasePlayerItem *self)
{
    entvars_t *pev = self->pev;
    VectorSet(pev->absmin, pev->origin[0] - 24, pev->origin[1] - 24, pev->origin[2]);
    VectorSet(pev->absmax, pev->origin[0] + 24, pev->origin[1] + 24, pev->origin[2] + 16);
}

/* 1372B0: CBasePlayerItem_FallInit (drop to the ground, then become touchable) */
void CBasePlayerItem_FallInit(CBasePlayerItem *self)
{
    static const vec3_t zero = { 0, 0, 0 };
    if (g_bClientDllCall) return;
    self->pev->movetype = MOVETYPE_TOSS;
    self->pev->solid = SOLID_BBOX;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    g_engfuncs.pfnSetSize(ENT(self->pev), zero, zero);
    self->m_pfnTouch = CBasePlayerItem_DefaultTouch;
    self->m_pfnThink = CBasePlayerItem_FallThink;
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* 137370: CBasePlayerItem_FallThink */
void CBasePlayerItem_FallThink(CBasePlayerItem *self)
{
    self->pev->nextthink = gpGlobals->time + 0.1;
    if (!(self->pev->flags & FL_ONGROUND)) return;
    if (!ENT_IS_NULL(self->pev->owner)) {       /* dropped by a player: clatter */
        int pitch = 95 + g_engfuncs.pfnRandomLong(0, 29);
        EMIT_SOUND_DYN("items/weapondrop1.wav", ENT(self->pev), CHAN_VOICE, 1, ATTN_NORM, 0, pitch);
    }
    self->pev->angles[0] = 0;                   /* lie flat */
    self->pev->angles[2] = 0;
    CBasePlayerItem_Materialize(self);
}

/* 137410: CBasePlayerItem_Materialize */
void CBasePlayerItem_Materialize(void *item)
{
    CBasePlayerItem *self = item;
    if (self->pev->effects & EF_NODRAW) {
        if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules))
            EMIT_SOUND_DYN("items/suitchargeok1.wav", ENT(self->pev), CHAN_WEAPON, 1, ATTN_NORM, 0, 150);
        self->pev->effects &= ~EF_NODRAW;
        self->pev->effects |= EF_MUZZLEFLASH;
    }
    self->pev->solid = SOLID_TRIGGER;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    self->m_pfnTouch = CBasePlayerItem_DefaultTouch;
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        self->pev->nextthink = gpGlobals->time + 1;
    } else
        self->m_pfnThink = NULL;
}

/* 1374F0: CBasePlayerItem_AttemptToMaterialize */
void CBasePlayerItem_AttemptToMaterialize(CBasePlayerItem *self)
{
    float time = V_CHalfLifeMultiplay_FlWeaponTryRespawn(g_pGameRules, self);
    if (time == 0) CBasePlayerItem_Materialize(self);
    else self->pev->nextthink = (xreal)time + gpGlobals->time;
}

/* 137530: CBasePlayerItem_Respawn (a new weapon appears where this one was) */
CBaseEntity *CBasePlayerItem_Respawn(CBasePlayerItem *self)
{
    vec3_t spot;
    entvars_t *pev = self->pev;
    edict_t *owner = pev->owner;
    const float *origin = V_CHalfLifeMultiplay_VecWeaponRespawnSpot(g_pGameRules, spot, self);
    CBaseEntity *newWeapon = CBaseEntity_Create(STRING(self->pev->classname), origin, pev->angles, owner);
    if (newWeapon) {
        newWeapon->pev->effects |= EF_NODRAW;   /* invisible until it materializes */
        newWeapon->m_pfnTouch = NULL;
        newWeapon->m_pfnThink = CBasePlayerItem_AttemptToMaterialize;
        g_engfuncs.pfnDropToFloor(ENT(self->pev));
        newWeapon->pev->nextthink = V_CHalfLifeMultiplay_FlWeaponRespawnTime(g_pGameRules, self);
    } else
        g_engfuncs.pfnAlertMessage(at_console, "Respawn failed to create %s!\n", STRING(self->pev->classname));
    return newWeapon;
}

/* 1375F0: CBasePlayerItem_DefaultTouch */
void CBasePlayerItem_DefaultTouch(CBasePlayerItem *self, CBaseEntity *other)
{
    if (!V_CBaseEntity_IsPlayer(other)) return;
    CBasePlayer *player = (CBasePlayer *)other;
    /* the VIP may only have pistols and the knife */
    if (self->m_iId != WEAPON_USP && self->m_iId != WEAPON_GLOCK18 && self->m_iId != WEAPON_P228 && self->m_iId != WEAPON_DEAGLE &&
        self->m_iId != WEAPON_KNIFE && player->m_bIsVIP == 1) return;

    if (!V_CHalfLifeMultiplay_CanHavePlayerItem(g_pGameRules, player, self)) {
        if (gEvilImpulse101) UTIL_Remove(self);
        return;
    }
    if (V_CBaseEntity_AddPlayerItem(other, self)) {
        V_CBasePlayerItem_AttachToPlayer(self, player);
        EMIT_SOUND_NORM(ENT(player->pev), CHAN_ITEM, "items/gunpickup2.wav", 1, ATTN_NORM);
    }
    CBaseDelay_SUB_UseTargets(self, other, USE_TOGGLE, 0);
}

/* 1385E0: CBasePlayerItem_Drop (also CBasePlayerItem_Kill) */
void CBasePlayerItem_Drop(CBasePlayerItem *self)
{
    self->m_pfnTouch = NULL;
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* 138610: CBasePlayerItem_AttachToPlayer */
void CBasePlayerItem_AttachToPlayer(CBasePlayerItem *self, CBasePlayer *player)
{
    self->pev->movetype = MOVETYPE_FOLLOW;
    self->pev->solid = SOLID_NOT;
    self->pev->aiment = ENT(player->pev);
    self->pev->effects = EF_NODRAW;
    self->pev->modelindex = 0;                  /* server won't send down to clients if modelindex == 0 */
    self->pev->model = 0;
    self->pev->owner = ENT(player->pev);
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_pfnTouch = NULL;
}

/* --- CBasePlayerWeapon --- */

/* 137720: CBasePlayerWeapon_EjectBrassLate */
void CBasePlayerWeapon_EjectBrassLate(CBasePlayerWeapon *self)
{
    vec3_t angles, velocity, velocity2, offset, offset2, origin;
    entvars_t *pev = self->m_pPlayer->pev;
    for (int i = 0; i < 3; i++) angles[i] = (xreal)pev->v_angle[i] + pev->punchangle[i];
    UTIL_MakeVectors(angles);

    const float *forward = gpGlobals->v_forward, *right = gpGlobals->v_right, *up = gpGlobals->v_up;
    pev = self->m_pPlayer->pev;
    xreal upSpeed = g_engfuncs.pfnRandomFloat(100, 150), rightSpeed = g_engfuncs.pfnRandomFloat(50, 70);
    for (int i = 0; i < 3; i++) velocity[i] = rightSpeed * right[i] + pev->velocity[i] + upSpeed * up[i] + (xreal)forward[i] * 25;
    upSpeed = g_engfuncs.pfnRandomFloat(100, 150);
    rightSpeed = g_engfuncs.pfnRandomFloat(50, 70);
    for (int i = 0; i < 3; i++) velocity2[i] = pev->velocity[i] - rightSpeed * right[i] + upSpeed * up[i] + (xreal)forward[i] * 25;

    /* the ejection ports, relative to the eyes (up, right, forward) */
    for (int i = 0; i < 3; i++) offset[i] = (xreal)self->m_vShellOffset[0] * up[i] + (xreal)self->m_vShellOffset[1] * right[i] + (xreal)self->m_vShellOffset[2] * forward[i];
    for (int i = 0; i < 3; i++) offset2[i] = (xreal)self->m_vShellOffset2[0] * up[i] + (xreal)self->m_vShellOffset2[1] * right[i] + (xreal)self->m_vShellOffset2[2] * forward[i];
    for (int i = 0; i < 3; i++) origin[i] = (xreal)self->pev->origin[i] + pev->view_ofs[i] + (xreal)up[i] * -9 + (xreal)forward[i] * 16 - (xreal)right[i] * 9;
    EjectBrass(origin, velocity, g_engfuncs.pfnIndexOfEdict(ENT(pev)), offset, offset2, self->pev->angles[1], self->m_iShellId, 1, velocity2);
}

/* 137C30: CBasePlayerWeapon_KickBack */
void CBasePlayerWeapon_KickBack(CBasePlayerWeapon *self, float up_base, float lateral_base, float up_modifier, float lateral_modifier, float up_max, float lateral_max, int direction_change)
{
    xreal kickUp;
    float kickLateral;
    if (self->m_iShotsFired == 1) {
        kickUp = up_base;
        kickLateral = lateral_base;
    } else {
        kickUp = (xreal)self->m_iShotsFired * up_modifier + up_base;
        kickLateral = (xreal)self->m_iShotsFired * lateral_modifier + lateral_base;
    }

    self->m_pPlayer->pev->punchangle[0] -= kickUp;
    entvars_t *pev = self->m_pPlayer->pev;
    if (pev->punchangle[0] < -up_max) pev->punchangle[0] = -up_max;
    if (self->m_iDirection == 1) {
        pev->punchangle[1] += kickLateral;
        if (pev->punchangle[1] > lateral_max) pev->punchangle[1] = lateral_max;
    } else {
        pev->punchangle[1] -= kickLateral;
        if (pev->punchangle[1] < -lateral_max) pev->punchangle[1] = -lateral_max;
    }
    if (!g_engfuncs.pfnRandomLong(0, direction_change)) self->m_iDirection = 1 - self->m_iDirection;
}

/* 137D40: CBasePlayerWeapon_FireRemaining (the second and third shot of a burst) */
void CBasePlayerWeapon_FireRemaining(CBasePlayerWeapon *self, int *shotsFired, float *shootTime, int bIsGlock)
{
    vec3_t angles, src;
    self->m_iClip--;
    if (self->m_iClip < 0) {
        self->m_iClip = 0;
        *shotsFired = 3;
        *shootTime = 0;
        return;
    }
    for (int i = 0; i < 3; i++) angles[i] = (xreal)self->m_pPlayer->pev->v_angle[i] + self->m_pPlayer->pev->punchangle[i];
    UTIL_MakeVectors(angles);
    const float *gun = V_CBasePlayer_GetGunPosition(self->m_pPlayer, src);
    const float *aim = gpGlobals->v_forward;

    BulletInfo info;
    if (bIsGlock) {
        BulletInfo_BulletInfo(&info, gun[0], gun[1], gun[2], aim[0], aim[1], aim[2], 0.05f, 18, BULLET_PLAYER_9MM);
        info.flRangeModifier = 0.9f;
        info.iPenetration = 1;
    } else {
        BulletInfo_BulletInfo(&info, gun[0], gun[1], gun[2], aim[0], aim[1], aim[2], self->m_fBurstSpread, 30, BULLET_PLAYER_556MM);
        info.flRangeModifier = 0.96f;
        info.iPenetration = 2;
    }
    info.pevAttacker = self->m_pPlayer->pev;
    info.shared_rand = self->m_pPlayer->random_seed;
    CBaseEntity_FireBullets3(self->m_pPlayer, &info, 1);
    if (bIsGlock) self->m_pPlayer->ammo_9mm--;
    else self->m_pPlayer->ammo_556nato--;

    int flags = g_bClientDllCall ? 0 : 1;       /* FEV_NOTHOST */
    entvars_t *pev = self->m_pPlayer->pev;
    if (bIsGlock) {
        int punchy = (int)(pev->punchangle[1] * (xreal)10000), punchx = (int)(pev->punchangle[0] * (xreal)10000);
        PLAYBACK_EVENT_FULL(flags, ENT(pev), self->m_usFireGlock18, 0, g_vecZero, g_vecZero, info.vecSpread[0], info.vecSpread[1], punchx, punchy, self->m_iClip == 0, FALSE);
    } else {
        int punchy = (int)(pev->punchangle[1] * (xreal)10000000), punchx = (int)(pev->punchangle[0] * (xreal)10000000);
        PLAYBACK_EVENT_FULL(flags, ENT(pev), self->m_usFireFamas, 0, g_vecZero, g_vecZero, info.vecSpread[0], info.vecSpread[1], punchx, punchy, FALSE, FALSE);
    }
    self->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    CBasePlayer_SetAnimation(self->m_pPlayer, PLAYER_ATTACK1);

    ++*shotsFired;
    if (*shotsFired != 3) *shootTime = (xreal)self->m_flBurstInterval + gpGlobals->time;
    else *shootTime = 0;
}

/* 1380A0: CBasePlayerWeapon_HasSecondaryAttack */
int CBasePlayerWeapon_HasSecondaryAttack(CBasePlayerWeapon *self)
{
    switch (self->m_iId) {
    case WEAPON_AK47: case WEAPON_XM1014: case WEAPON_MAC10: case WEAPON_ELITE: case WEAPON_FIVESEVEN: case WEAPON_MP5N: case WEAPON_M249:
    case WEAPON_M3: case WEAPON_TMP: case WEAPON_DEAGLE: case WEAPON_P228: case WEAPON_P90: case WEAPON_C4: case WEAPON_GALIL:
        return FALSE;
    }
    return TRUE;
}

/* weapons whose shot counter drops to zero as soon as the trigger is released */
static int IsSemiAutomatic(int id)
{
    return id == WEAPON_USP || id == WEAPON_GLOCK18 || id == WEAPON_P228 || id == WEAPON_DEAGLE || id == WEAPON_ELITE || id == WEAPON_FIVESEVEN || id == WEAPON_SHIELDGUN;
}

/* 138100: CBasePlayerWeapon_ItemPostFrame */
void CBasePlayerWeapon_ItemPostFrame(CBasePlayerWeapon *self)
{
    int usableButtons = self->m_pPlayer->pev->button;
    if (!CBasePlayerWeapon_HasSecondaryAttack(self)) usableButtons &= ~IN_ATTACK2;

    /* the rest of a burst */
    if (self->m_flGlock18Shoot != 0 && self->m_flGlock18Shoot <= gpGlobals->time)
        CBasePlayerWeapon_FireRemaining(self, &self->m_iGlock18ShotsFired, &self->m_flGlock18Shoot, TRUE);
    else if (self->m_flFamasShoot != 0 && self->m_flFamasShoot <= gpGlobals->time)
        CBasePlayerWeapon_FireRemaining(self, &self->m_iFamasShotsFired, &self->m_flFamasShoot, FALSE);

    if (self->m_pPlayer->m_flEjectBrass != 0 && self->m_pPlayer->m_flEjectBrass <= gpGlobals->time) {
        self->m_pPlayer->m_flEjectBrass = 0;
        CBasePlayerWeapon_EjectBrassLate(self);
    }

    if (self->m_fInReload && self->m_pPlayer->m_flNextAttack <= 0) {    /* complete the reload */
        int *ammo = &self->m_pPlayer->m_rgAmmo[self->m_iPrimaryAmmoType];
        int j = ITEM_INFO(self)->iMaxClip - self->m_iClip;
        if (j >= *ammo) j = *ammo;
        self->m_iClip += j;
        *ammo -= j;
        CBasePlayer_TabulateAmmo(self->m_pPlayer);
        self->m_fInReload = FALSE;
    }

    if (self->m_pPlayer->pev->button & IN_RELOAD && ITEM_INFO(self)->iMaxClip != WEAPON_NOCLIP && !self->m_fInReload && self->m_flNextPrimaryAttack < 0 &&
        self->m_flFamasShoot == 0 && self->m_flGlock18Shoot == 0) {
        if (!(self->m_iWeaponState & WPNSTATE_SHIELD_DRAWN)) V_CBasePlayerWeapon_Reload(self);
    } else if (usableButtons & IN_ATTACK && self->m_flNextPrimaryAttack <= 0) {
        if ((self->m_iClip == 0 && ITEM_INFO(self)->pszAmmo1) ||
            (ITEM_INFO(self)->iMaxClip == WEAPON_NOCLIP && !self->m_pPlayer->m_rgAmmo[V_CBasePlayerItem_PrimaryAmmoIndex(self)]))
            self->m_fFireOnEmpty = TRUE;
        CBasePlayer_TabulateAmmo(self->m_pPlayer);
        /* no shots during the freeze period or while defusing */
        if ((self->m_pPlayer->m_bCanShoot == 1 && V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) && !V_CHalfLifeMultiplay_IsFreezePeriod(g_pGameRules) &&
             !self->m_pPlayer->m_bIsDefusing) || !V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules))
            V_CBasePlayerWeapon_PrimaryAttack(self);
    } else if (usableButtons & IN_ATTACK2 && self->m_flNextSecondaryAttack <= 0) {
        if (ITEM_INFO(self)->pszAmmo2 && !self->m_pPlayer->m_rgAmmo[V_CBasePlayerItem_SecondaryAmmoIndex(self)]) self->m_fFireOnEmpty = TRUE;
        V_CBasePlayerWeapon_SecondaryAttack(self);
        self->m_pPlayer->pev->button &= ~IN_ATTACK2;
    } else if (!(usableButtons & (IN_ATTACK | IN_ATTACK2))) {           /* no fire buttons down */
        if (self->m_flNextPrimaryAttack <= 0 && self->m_pPlayer->m_bResumeZoom == 1) {     /* the zoom after a sniper shot */
            CBasePlayer *player = self->m_pPlayer;
            player->m_iFOV = player->m_iLastZoom;
            player->pev->fov = player->m_iFOV;
            if (player->m_iFOV == player->m_iLastZoom) player->m_bResumeZoom = FALSE;
        }
        if (self->m_bDelayFire == 1) {
            self->m_bDelayFire = FALSE;
            if (self->m_iShotsFired > 15) self->m_iShotsFired = 15;
            self->m_flDecreaseShotsFired = gpGlobals->time + 0.4;
        }
        self->m_fFireOnEmpty = FALSE;
        if (IsSemiAutomatic(self->m_iId)) self->m_iShotsFired = 0;
        else if (self->m_iShotsFired > 0 && self->m_flDecreaseShotsFired < gpGlobals->time) {
            self->m_flDecreaseShotsFired = gpGlobals->time + 0.0225;
            self->m_iShotsFired--;
        }

        /* empty: reload by itself */
        if (V_CBasePlayerWeapon_IsUseable(self) && self->m_iClip == 0 && !(ITEM_INFO(self)->iFlags & ITEM_FLAG_NOAUTORELOAD) &&
            self->m_flNextPrimaryAttack < 0 && self->m_flFamasShoot == 0 && self->m_flGlock18Shoot == 0) V_CBasePlayerWeapon_Reload(self);
        else V_CBasePlayerWeapon_WeaponIdle(self);
        return;
    }
    if (V_CBasePlayerWeapon_ShouldWeaponIdle(self)) V_CBasePlayerWeapon_WeaponIdle(self);
}

/* 138690: CBasePlayerWeapon_AddDuplicate (take the ammo of a second weapon of the same kind) */
int CBasePlayerWeapon_AddDuplicate(CBasePlayerWeapon *self, CBasePlayerItem *pOriginal)
{
    if (self->m_iDefaultAmmo) return V_CBasePlayerWeapon_ExtractAmmo(self, pOriginal);
    return V_CBasePlayerWeapon_ExtractClipAmmo(self, pOriginal);
}

/* 1386B0: CBasePlayerWeapon_AddToPlayer */
int CBasePlayerWeapon_AddToPlayer(CBasePlayerWeapon *self, CBasePlayer *player)
{
    self->m_pPlayer = player;
    player->pev->weapons |= 1 << self->m_iId;
    if (!self->m_iPrimaryAmmoType) {
        self->m_iPrimaryAmmoType = CBasePlayer_GetAmmoIndex(ITEM_INFO(self)->pszAmmo1);
        self->m_iSecondaryAmmoType = CBasePlayer_GetAmmoIndex(ITEM_INFO(self)->pszAmmo2);
    }
    if (!V_CBasePlayerWeapon_AddWeapon(self)) return FALSE;
    MESSAGE_BEGIN(MSG_ONE, gmsgWeapPickup, NULL, ENT(player->pev));
    WRITE_BYTE(self->m_iId);
    MESSAGE_END();
    return TRUE;
}

/* 138770: CBasePlayerWeapon_UpdateClientData */
int CBasePlayerWeapon_UpdateClientData(CBasePlayerWeapon *self, CBasePlayer *player)
{
    int send = FALSE, state = 0;
    if (player->m_pActiveItem == self) state = player->m_fOnTarget ? 0x40 : 1;
    if (!player->m_fWeapon) send = TRUE;
    /* this is the current or last weapon, so the state will need to be updated */
    if ((player->m_pActiveItem == self || player->m_pClientActiveItem == self) && player->m_pActiveItem != player->m_pClientActiveItem) send = TRUE;
    if (self->m_iClip != self->m_iClientClip || state != self->m_iClientWeaponState || player->m_iFOV != player->m_iClientFOV) send = TRUE;

    if (send) {
        MESSAGE_BEGIN(MSG_ONE, gmsgCurWeapon, NULL, ENT(player->pev));
        WRITE_BYTE(state);
        WRITE_BYTE(self->m_iId);
        WRITE_BYTE(self->m_iClip);
        MESSAGE_END();
        self->m_iClientClip = self->m_iClip;
        self->m_iClientWeaponState = state;
        player->m_fWeapon = TRUE;
    }
    if (self->m_pNext) V_CBasePlayerItem_UpdateClientData(self->m_pNext, player);
    return 1;
}

/* 138870: CBasePlayerWeapon_SendWeaponAnim */
void CBasePlayerWeapon_SendWeaponAnim(CBasePlayerWeapon *self, int iAnim, int skiplocal)
{
    if (g_bClientDllCall) {
        V_CBasePlayerWeapon_SendWeaponAnimClient(self, iAnim, skiplocal);
        return;
    }
    self->m_pPlayer->pev->weaponanim = iAnim;
    if (skiplocal && g_engfuncs.pfnCanSkipPlayer(ENT(self->m_pPlayer->pev))) return;    /* the client predicts it */
    MESSAGE_BEGIN(MSG_ONE, SVC_WEAPONANIM, NULL, ENT(self->m_pPlayer->pev));
    WRITE_BYTE(iAnim);
    WRITE_BYTE(self->pev->body);
    MESSAGE_END();
}

/* 138910: CBasePlayerWeapon_AddPrimaryAmmo */
int CBasePlayerWeapon_AddPrimaryAmmo(CBasePlayerWeapon *self, int iCount, const char *szName, int iMaxClip, int iMaxCarry)
{
    int iIdAmmo;
    if (iMaxClip < 1) {
        self->m_iClip = -1;
        iIdAmmo = V_CBaseEntity_GiveAmmo(self->m_pPlayer, iCount, szName, iMaxCarry);
    } else if (self->m_iClip == 0) {
        int i = iCount < iMaxClip ? iCount : iMaxClip;
        self->m_iClip = i;
        iIdAmmo = V_CBaseEntity_GiveAmmo(self->m_pPlayer, iCount - i, szName, iMaxCarry);
    } else
        iIdAmmo = V_CBaseEntity_GiveAmmo(self->m_pPlayer, iCount, szName, iMaxCarry);

    if (iIdAmmo > 0) {
        self->m_iPrimaryAmmoType = iIdAmmo;
        /* play the "got ammo" sound only if we gave some ammo to a player that already had this gun */
        if (CBasePlayer_HasPlayerItem(self->m_pPlayer, (CBasePlayerItem *)self)) EMIT_SOUND_NORM(ENT(self->pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
    }
    return iIdAmmo > 0;
}

/* 1389C0: CBasePlayerWeapon_AddSecondaryAmmo */
int CBasePlayerWeapon_AddSecondaryAmmo(CBasePlayerWeapon *self, int iCount, const char *szName, int iMaxCarry)
{
    int iIdAmmo = V_CBaseEntity_GiveAmmo(self->m_pPlayer, iCount, szName, iMaxCarry);
    if (iIdAmmo > 0) {
        self->m_iSecondaryAmmoType = iIdAmmo;
        EMIT_SOUND_NORM(ENT(self->pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
    }
    return iIdAmmo > 0;
}

/* 138A20: CBasePlayerWeapon_IsUseable */
int CBasePlayerWeapon_IsUseable(CBasePlayerWeapon *self)
{
    if (self->m_iClip <= 0 && self->m_pPlayer->m_rgAmmo[V_CBasePlayerItem_PrimaryAmmoIndex(self)] <= 0 && ITEM_INFO(self)->iMaxAmmo1 != -1) return FALSE;
    return TRUE;
}

/* 138A70: CBasePlayerWeapon_DefaultDeploy */
int CBasePlayerWeapon_DefaultDeploy(CBasePlayerWeapon *self, const char *szViewModel, const char *szWeaponModel, int iAnim, const char *szAnimExt, int skiplocal)
{
    if (g_bClientDllCall) return ClientSide_DefaultDeploy(self, szViewModel, iAnim, skiplocal);
    if (!V_CBasePlayerItem_CanDeploy(self)) return FALSE;

    CBasePlayer_TabulateAmmo(self->m_pPlayer);
    self->m_pPlayer->pev->viewmodel = MAKE_STRING(szViewModel);
    self->m_pPlayer->pev->weaponmodel = MAKE_STRING(szWeaponModel);
    self->model_name = self->m_pPlayer->pev->viewmodel;
    strcpy_(self->m_pPlayer->m_szAnimExtention, szAnimExt);
    V_CBasePlayerWeapon_SendWeaponAnim(self, iAnim, skiplocal);

    self->m_pPlayer->m_flNextAttack = 0.75f;
    self->m_flTimeWeaponIdle = 1.5f;
    self->m_flDecreaseShotsFired = gpGlobals->time;
    self->m_pPlayer->m_iFOV = 90;
    self->m_pPlayer->pev->fov = 90;
    self->m_pPlayer->m_bResumeZoom = FALSE;
    self->m_pPlayer->m_iLastZoom = 90;
    return TRUE;
}

static CBaseEntity *NextPlayer(CBaseEntity *entity)
{
    edict_t *ed = g_engfuncs.pfnFindEntityByString(entity ? ENT(entity->pev) : NULL, "classname", "player");
    return ENT_IS_NULL(ed) ? NULL : ed->pvPrivateData;
}

/* 138B90: CBasePlayerWeapon_ReloadSound (tell the players nearby) */
void CBasePlayerWeapon_ReloadSound(CBasePlayerWeapon *self)
{
    vec3_t origin;
    VectorCopy(self->m_pPlayer->pev->origin, origin);
    for (CBaseEntity *player = NextPlayer(NULL); player; player = NextPlayer(player)) {
        if (player->pev->flags == FL_DORMANT) break;
        if (player == (CBaseEntity *)self->m_pPlayer) continue;
        vec3_t d;
        for (int i = 0; i < 3; i++) d[i] = origin[i] - player->pev->origin[i];
        float distance = sqrt((xreal)d[2] * d[2] + (xreal)d[1] * d[1] + (xreal)d[0] * d[0]);
        if (distance > 512) continue;
        MESSAGE_BEGIN(MSG_ONE, gmsgReloadSound, NULL, ENT(player->pev));
        WRITE_BYTE((byte)(int)((1.0 - (xreal)distance * (1.0f / 512.0f)) * 255.0));     /* volume */
        const char *name = STRING(self->pev->classname);
        WRITE_BYTE(FStrEq(name, "weapon_m3") || FStrEq(name, "weapon_xm1014") ? 0 : 1);
        MESSAGE_END();
    }
}

/* 138D60: CBasePlayerWeapon_DefaultReload */
int CBasePlayerWeapon_DefaultReload(CBasePlayerWeapon *self, int iClipSize, int iAnim, float fDelay)
{
    if (g_bClientDllCall) return ClientSide_DefaultReload(self, iClipSize, iAnim, fDelay);
    int ammo = self->m_pPlayer->m_rgAmmo[self->m_iPrimaryAmmoType];
    if (ammo <= 0) return FALSE;
    int j = iClipSize - self->m_iClip;
    if (j >= ammo) j = ammo;
    if (j == 0) return FALSE;

    self->m_pPlayer->m_flNextAttack = fDelay;
    CBasePlayerWeapon_ReloadSound(self);
    V_CBasePlayerWeapon_SendWeaponAnim(self, iAnim, V_CBasePlayerWeapon_UseDecrement(self) ? 1 : 0);
    self->m_fInReload = TRUE;
    self->m_flTimeWeaponIdle = fDelay + 0.5;
    return TRUE;
}

/* 138E00: CBasePlayerWeapon_PlayEmptySound */
int CBasePlayerWeapon_PlayEmptySound(CBasePlayerWeapon *self)
{
    if (self->m_iPlayEmptySound) {
        self->m_iPlayEmptySound = 0;
        EMIT_SOUND_NORM(ENT(self->m_pPlayer->pev), CHAN_WEAPON, IsSemiAutomatic(self->m_iId) ? "weapons/dryfire_pistol.wav" : "weapons/dryfire_rifle.wav", 0.8f, ATTN_NORM);
    }
    return 0;
}

/* 138E90: CBasePlayerWeapon_ResetEmptySound (two slots) */
void CBasePlayerWeapon_ResetEmptySound(CBasePlayerWeapon *self) { self->m_iPlayEmptySound = 1; }

/* 138EA0: CBasePlayerWeapon_PrimaryAmmoIndex */
int CBasePlayerWeapon_PrimaryAmmoIndex(CBasePlayerWeapon *self) { return self->m_iPrimaryAmmoType; }

/* 138EB0: CBasePlayerWeapon_SecondaryAmmoIndex */
int CBasePlayerWeapon_SecondaryAmmoIndex(CBasePlayerWeapon *self) { return -1; }

/* 138EC0: CBasePlayerWeapon_Holster */
void CBasePlayerWeapon_Holster(CBasePlayerWeapon *self, int skiplocal)
{
    if (g_bClientDllCall) {
        V_CBasePlayerItem_HolsterClient(self, skiplocal);
        return;
    }
    self->m_fInReload = FALSE;                  /* cancel any reload in progress */
    self->m_pPlayer->pev->viewmodel = 0;
    self->m_pPlayer->pev->weaponmodel = 0;
    self->m_pPlayer->pev->gamestate = 1;        /* HITGROUP_SHIELD_DISABLED */
    self->m_pPlayer->m_iHideHUD &= ~0x40;       /* HIDEHUD_CROSSHAIR */
    self->m_pPlayer->m_bShieldDrawn = FALSE;
}

/* 1391A0: CBasePlayerWeapon_ExtractAmmo */
int CBasePlayerWeapon_ExtractAmmo(CBasePlayerWeapon *self, CBasePlayerWeapon *pWeapon)
{
    int iReturn = 0;
    if (ITEM_INFO(self)->pszAmmo1) {
        ItemInfo *info = ITEM_INFO(self);
        iReturn = CBasePlayerWeapon_AddPrimaryAmmo(pWeapon, self->m_iDefaultAmmo, info->pszAmmo1, info->iMaxClip, info->iMaxAmmo1);
        self->m_iDefaultAmmo = 0;
    }
    if (ITEM_INFO(self)->pszAmmo2) iReturn = CBasePlayerWeapon_AddSecondaryAmmo(pWeapon, 0, ITEM_INFO(self)->pszAmmo2, ITEM_INFO(self)->iMaxAmmo2);
    return iReturn;
}

/* 139210: CBasePlayerWeapon_ExtractClipAmmo */
int CBasePlayerWeapon_ExtractClipAmmo(CBasePlayerWeapon *self, CBasePlayerWeapon *pWeapon)
{
    int iAmmo = self->m_iClip == WEAPON_NOCLIP ? 0 : self->m_iClip;     /* guns with no clips always come empty if they are second-hand */
    return V_CBaseEntity_GiveAmmo(pWeapon->m_pPlayer, iAmmo, ITEM_INFO(self)->pszAmmo1, ITEM_INFO(self)->iMaxAmmo1);
}

/* 139250: CBasePlayerWeapon_RetireWeapon */
void CBasePlayerWeapon_RetireWeapon(CBasePlayerWeapon *self)
{
    if (g_bClientDllCall) {
        ClientSide_RetireWeapon(self->m_pPlayer, self);
        return;
    }
    self->m_pPlayer->pev->viewmodel = 0;
    self->m_pPlayer->pev->weaponmodel = 0;
    V_CHalfLifeMultiplay_GetNextBestWeapon(g_pGameRules, self->m_pPlayer, self);
}
