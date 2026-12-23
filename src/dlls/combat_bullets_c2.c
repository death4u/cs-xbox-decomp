/* combat_bullets_c2.c - bullets and the statistics of hits (decompiled from default.xbe; ReGameDLL combat.cpp) */
#include "gamerules_c2.h"

GLOBAL(multidamage_c2_t, gMultiDamage);          /* 5283D8 */
GLOBAL(globalvars_t *, g_pClientGlobals);        /* 552B94 */
GLOBAL(CShotStats *, g_pShotStats);              /* 552B08 */
GLOBAL(char *, g_pszLevelName);                  /* 55209C */
GLOBAL(unsigned char, g_bTutorialFirstShot);     /* 3A487C: no shot was fired yet */
extern void (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up);   /* 543148 */
void ClientUI_Command(const char *command);
int strncmp(const char *, const char *, unsigned);
double pow(double, double);
enum { BULLET_PLAYER_9MM = 1, BULLET_PLAYER_45ACP = 9, BULLET_PLAYER_338MAG, BULLET_PLAYER_762MM, BULLET_PLAYER_556MM, BULLET_PLAYER_50AE, BULLET_PLAYER_57MM, BULLET_PLAYER_357SIG };
enum { DMG_BULLET_ = 0x1002, WEAPON_HEGRENADE_ = 4, bits_SOUND_COMBAT = 1 };   /* DMG_BULLET | DMG_NEVERGIB */

/* 153800: CShotStats_BeginShot (a player shoots, stabs, or its grenade explodes) */
void CShotStats_BeginShot(CShotStats *self, CBasePlayer *pShooter, CBaseEntity *pWeapon)
{
    for (int i = 1; i <= 17; i++) self->m_iDamage[i] = 0;
    self->m_pShooter = pShooter;
    if (FStrEq(STRING(pWeapon->pev->classname), "grenade")) self->m_iWeaponId = WEAPON_HEGRENADE_;
    else self->m_iWeaponId = ((CBasePlayerItem *)pShooter->m_pActiveItem)->m_iId;
}

/* 153890: CShotStats_AddHit (damage to team mates counts negative) */
void CShotStats_AddHit(CShotStats *self, CBasePlayer *pVictim, int damage)
{
    if (damage <= 0 || !pVictim || !self->m_pShooter) return;
    int index = g_engfuncs.pfnIndexOfEdict(ENT(pVictim->pev));
    if (pVictim->m_iTeam == self->m_pShooter->m_iTeam) damage = -damage;
    self->m_iDamage[index] += damage;
}

/* 1538E0: CShotStats_EndShot (tells the shooter whom it hit) */
void CShotStats_EndShot(CShotStats *self)
{
    if (V_CBasePlayer_IsBot(self->m_pShooter)) return;
    int enemies = 0, friends = 0, enemyDamage = 0, friendDamage = 0;
    for (int i = 0; i < 17; i++) {
        int damage = self->m_iDamage[i + 1];
        if (damage > 0) {
            enemies |= 1 << i;
            enemyDamage += damage;
        } else if (damage < 0) {
            friends |= 1 << i;
            friendDamage -= damage;
        }
    }
    MESSAGE_BEGIN(MSG_ONE, gmsgStatShot, NULL, ENT(self->m_pShooter->pev));
    WRITE_SHORT((short)enemies);
    WRITE_SHORT((short)friends);
    WRITE_BYTE(enemyDamage & 0xFF);
    WRITE_BYTE(friendDamage & 0xFF);
    WRITE_BYTE(self->m_iWeaponId & 0xFF);
    MESSAGE_END();
    self->m_pShooter = NULL;
}

/* 1539F0: CShotStats_RemovePlayer */
void CShotStats_RemovePlayer(CShotStats *self, CBasePlayer *pPlayer)
{
    MESSAGE_BEGIN(MSG_ALL, gmsgStatDcon, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pPlayer->pev)));
    MESSAGE_END();
}

/* 156040: GetShotDirection (adds a random spread, whose x, y and x*x+y*y go to vecSpread; players aim by their view) */
float *GetShotDirection(CBaseEntity *pShooter, float *result, float *vecSpread, float dirx, float diry, float dirz, float flSpread)
{
    float vecRight[3], vecUp[3], z;
    SetVec(vecRight, gpGlobals->v_right);
    SetVec(vecUp, gpGlobals->v_up);
    if (V_CBaseEntity_IsPlayer(pShooter)) {
        z = g_engfuncs.pfnRandomFloat(-0.8f, 0.8f);
        vecSpread[0] = (xreal)g_engfuncs.pfnRandomFloat(-0.8f, 0.8f) + z;
        z = g_engfuncs.pfnRandomFloat(-0.8f, 0.8f);
        xreal y = (xreal)g_engfuncs.pfnRandomFloat(-0.8f, 0.8f) + z;
        vecSpread[1] = y;
        vecSpread[2] = y * y + (xreal)vecSpread[0] * vecSpread[0];
    } else {
        do {   /* get circular gaussian spread */
            z = g_engfuncs.pfnRandomFloat(-0.5f, 0.5f);
            vecSpread[0] = (xreal)g_engfuncs.pfnRandomFloat(-0.5f, 0.5f) + z;
            z = g_engfuncs.pfnRandomFloat(-0.5f, 0.5f);
            xreal y = (xreal)g_engfuncs.pfnRandomFloat(-0.5f, 0.5f) + z;
            vecSpread[1] = y;
            vecSpread[2] = y * y + (xreal)vecSpread[0] * vecSpread[0];
        } while (vecSpread[2] > 1);
    }
    float vecDir[3] = { dirx, diry, dirz };
    if (V_CBaseEntity_IsPlayer(pShooter)) {
        CBasePlayer *pPlayer = (CBasePlayer *)pShooter;
        const entvars_t *pev = pPlayer->pev;
        float roll = (xreal)pev->punchangle[2] + pev->v_angle[2];
        float vecAngles[3] = { (xreal)pev->punchangle[0] + pev->v_angle[0] + pPlayer->m_vecAutoAim[0], (xreal)pev->punchangle[1] + pev->v_angle[1] + pPlayer->m_vecAutoAim[1],
            (xreal)roll + pPlayer->m_vecAutoAim[2] };
        globalvars_t *globals = g_fClientSide ? g_pClientGlobals : gpGlobals;
        g_pfnAngleVectors(vecAngles, globals->v_forward, globals->v_right, globals->v_up);
        SetVec(vecDir, gpGlobals->v_forward);
    }
    xreal up = (xreal)flSpread * vecSpread[1], right = (xreal)flSpread * vecSpread[0];
    float out[3];
    out[0] = right * vecRight[0] + vecDir[0] + up * vecUp[0];
    for (int i = 1; i < 3; i++) {
        float u = up * vecUp[i], r = right * vecRight[i], sum = (xreal)vecDir[i] + r;
        out[i] = (xreal)sum + u;
    }
    SetVec(result, out);
    return result;
}

/* 156310: FireBullets (the bullets of one shot.  They go through walls, lose range and damage, and hit everything on their way) */
void FireBullets(int cShots, CBaseEntity *pShooter, bulletinfo_t *info)
{
    /* how far a bullet goes through a wall, up to which distance it does, and the variation of its damage */
    static const struct { int power; float distance; int random; } bullets[] = {
        [BULLET_PLAYER_9MM] = { 21, 800, 5 }, [BULLET_PLAYER_45ACP] = { 15, 500, 2 }, [BULLET_PLAYER_338MAG] = { 45, 8000, 4 }, [BULLET_PLAYER_762MM] = { 39, 5000, 2 },
        [BULLET_PLAYER_556MM] = { 35, 4000, 3 }, [BULLET_PLAYER_50AE] = { 30, 1000, 5 }, [BULLET_PLAYER_57MM] = { 30, 2000, 5 }, [BULLET_PLAYER_357SIG] = { 25, 800, 5 },
    };
    if (g_fClientSide) return;
    if (g_bTutorialFirstShot) {
        if (!strncmp(g_pszLevelName + 3, "training", 8)) ClientUI_Command("open Tutorial_FirstShot");
        g_bTutorialFirstShot = FALSE;
    }
    CBasePlayer *pPlayer = NULL;
    if (V_CBaseEntity_IsPlayer(pShooter)) pPlayer = (CBasePlayer *)pShooter;
    int iOriginalPenetration = info->iPenetration, iCurrentDamage = info->iDamage;
    float flDamageModifier = 0.5f;
    BOOL bMadeSound = FALSE;
    V_CShotStats_BeginShot(g_pShotStats, pPlayer, pPlayer->m_pActiveItem);
    gMultiDamage.pEntity = NULL;   /* ClearMultiDamage */
    gMultiDamage.amount = 0;
    gMultiDamage.type = 0;
    for (; cShots > 0; cShots--) {
        int iPenetrationPower = 0;
        float flPenetrationDistance = 0, vecEnd[3], tmp[3], offset;
        info->iPenetration = iOriginalPenetration;
        const float *dir = GetShotDirection(pShooter, tmp, info->vecSpread, info->vecDirShooting[0], info->vecDirShooting[1], info->vecDirShooting[2], info->flSpread);
        SetVec(info->vecDir, dir);
        for (int i = 0; i < 3; i++) {
            offset = (xreal)info->flDistance * info->vecDir[i];
            vecEnd[i] = (xreal)offset + info->vecSrc[i];
        }
        if (!info->pevAttacker) info->pevAttacker = pShooter->pev;   /* the default attacker is ourselves */
        gMultiDamage.type = DMG_BULLET_;
        if ((unsigned)info->iBulletType < sizeof(bullets) / sizeof(bullets[0]) && bullets[info->iBulletType].power) {
            int random = bullets[info->iBulletType].random;
            iPenetrationPower = bullets[info->iBulletType].power;
            flPenetrationDistance = bullets[info->iBulletType].distance;
            /* 5 stands for -4 to 6 */
            iCurrentDamage += g_engfuncs.pfnRandomLong(0, random * 2) - (random == 5 ? 4 : random);
        }
        while (info->iPenetration != 0) {
            TraceResult tr;
            UTIL_TraceLine(info->vecSrc, vecEnd, FALSE, ENT(pShooter->pev), &tr);
            if (!bMadeSound && tr.flFraction != 1.0) {
                CSoundEnt_InsertSound(bits_SOUND_COMBAT, tr.vecEndPos, 384, 0.1f);
                bMadeSound = TRUE;
            }
            switch ((char)UTIL_TextureHit(&tr, info->vecSrc[0], info->vecSrc[1], info->vecSrc[2], vecEnd[0], vecEnd[1], vecEnd[2])) {
            case 'M': iPenetrationPower = iPenetrationPower * (xreal)0.15; flDamageModifier = 0.2f; break;   /* metal */
            case 'C': iPenetrationPower = iPenetrationPower * (xreal)0.25; flDamageModifier = 0.25f; break;  /* concrete */
            case 'G': iPenetrationPower = iPenetrationPower * (xreal)0.5; flDamageModifier = 0.4f; break;    /* grate */
            case 'V': iPenetrationPower = iPenetrationPower * (xreal)0.5; flDamageModifier = 0.45f; break;   /* vent */
            case 'T': iPenetrationPower = iPenetrationPower * (xreal)0.65; flDamageModifier = 0.3f; break;   /* tile */
            case 'P': iPenetrationPower = iPenetrationPower * (xreal)0.4; flDamageModifier = 0.45f; break;   /* computer */
            case 'W': flDamageModifier = 0.6f; break;                                                        /* wood */
            }
            if (tr.flFraction == 1.0) {
                info->iPenetration = 0;
                continue;
            }
            CBaseEntity *pEntity = CBaseEntity_InstanceEdict(tr.pHit);
            float flCurrentDistance = (xreal)tr.flFraction * info->flDistance;
            info->iPenetration--;
            iCurrentDamage = pow(info->flRangeModifier, (xreal)flCurrentDistance * 0.002f) * (xreal)iCurrentDamage;
            if (flCurrentDistance > flPenetrationDistance) info->iPenetration = 0;
            if (VARS(tr.pHit)->solid == SOLID_BSP && info->iPenetration != 0) {
                /* the bullet comes out behind the wall */
                for (int i = 0; i < 3; i++) {
                    offset = (xreal)iPenetrationPower * info->vecDir[i];
                    info->vecSrc[i] = (xreal)offset + tr.vecEndPos[i];
                }
                xreal flDistance = ((xreal)info->flDistance - flCurrentDistance) * 0.5;
                info->flDistance = flDistance;
                for (int i = 0; i < 3; i++) {
                    offset = flDistance * info->vecDir[i];
                    vecEnd[i] = (xreal)offset + info->vecSrc[i];
                }
                float flDamage = iCurrentDamage;
                V_CBaseEntity_TraceAttack(pEntity, info->pevAttacker, flDamage, info->vecDir[0], info->vecDir[1], info->vecDir[2], &tr, DMG_BULLET_);
                iCurrentDamage = (xreal)flDamage * flDamageModifier;
            } else {
                for (int i = 0; i < 3; i++) {
                    offset = (xreal)info->vecDir[i] * 42;
                    info->vecSrc[i] = i == 2 ? (xreal)info->vecDir[i] * 42 + tr.vecEndPos[i] : (xreal)offset + tr.vecEndPos[i];
                }
                xreal flDistance = ((xreal)info->flDistance - flCurrentDistance) * 0.75;
                info->flDistance = flDistance;
                for (int i = 0; i < 3; i++) {
                    offset = flDistance * info->vecDir[i];
                    vecEnd[i] = (xreal)offset + info->vecSrc[i];
                }
                V_CBaseEntity_TraceAttack(pEntity, info->pevAttacker, iCurrentDamage, info->vecDir[0], info->vecDir[1], info->vecDir[2], &tr, DMG_BULLET_);
                iCurrentDamage = iCurrentDamage * (xreal)0.75;
            }
        }
        if (gMultiDamage.pEntity) V_CBaseEntity_TakeDamage(gMultiDamage.pEntity, pShooter->pev, info->pevAttacker, gMultiDamage.amount, gMultiDamage.type);   /* ApplyMultiDamage */
    }
    V_CShotStats_EndShot(g_pShotStats);
}
