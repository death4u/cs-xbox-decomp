/* bot_util_c2.c - utilities shared by the bots (decompiled from default.xbe; ReGameDLL bot_util.cpp) */
#include "bot_c2.h"

GLOBAL(char, s_echoBuffer[1024]);                 /* 5BE1A0 */

/* 160EF0: CONSOLE_ECHO */
void CONSOLE_ECHO(const char *format, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, format);
    vsprintf(s_echoBuffer, format, args);
    __builtin_va_end(args);
    g_engfuncs.pfnServerPrint(s_echoBuffer);
}

GLOBAL(short, s_beamSprite);                      /* 5C9224 */
GLOBAL(int, s_beamSpriteInit);                    /* 5C9228 */
GLOBAL(cvar_t, mp_dedicated_server);               /* 377720 */

/* 1605D0: NormalizeAnglePositive - 0 <= angle < 360 */
float NormalizeAnglePositive(float angle)
{
    xreal a = angle;
    while (a < 0.0f) a += 360.0f;
    while (a >= 360.0f) a -= 360.0f;
    return a;
}

/* a client that has a name */
static inline int IsNamedPlayer(CBasePlayer *player) { return UTIL_IsValidEntity(player) && !FStrEq(STRING(player->pev->netname), ""); }

/* 160620: UTIL_ClientsInGame */
int UTIL_ClientsInGame(void)
{
    int count = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++)
        if (IsNamedPlayer((CBasePlayer *)UTIL_PlayerByIndex(i))) count++;
    return count;
}

/* 1606C0: UTIL_HumansInGame */
int UTIL_HumansInGame(bool ignoreSpectators)
{
    int count = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!IsNamedPlayer(player) || (player->pev->flags & FL_FAKECLIENT)) continue;
        if (ignoreSpectators && player->m_iTeam != TERRORIST && player->m_iTeam != CT) continue;
        count++;
    }
    if (mp_dedicated_server.value > 0 && !ignoreSpectators) count--;   /* the host is not a player */
    return count;
}

/* 1607B0: UTIL_BotsInGame */
int UTIL_BotsInGame(void)
{
    int count = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (IsNamedPlayer(player) && (player->pev->flags & FL_FAKECLIENT)) count++;
    }
    return count;
}

/* 160860: UTIL_KickBotFromTeam - kicks a dead bot of the team if possible, else any */
bool UTIL_KickBotFromTeam(int kickTeam)
{
    for (int pass = 0; pass < 2; pass++)
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
            if (!IsNamedPlayer(player) || !(player->pev->flags & FL_FAKECLIENT)) continue;
            if (pass == 0 && V_CBaseEntity_IsAlive(player)) continue;
            if (player->m_iTeam != kickTeam) continue;
            g_engfuncs.pfnServerCommand(UTIL_VarArgs("botkick \"%s\"\n", STRING(player->pev->netname)));
            return true;
        }
    return false;
}

/* 160A20: UTIL_IsTeamAllBots */
bool UTIL_IsTeamAllBots(int team)
{
    int count = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!player || player->m_iTeam != team || !IsNamedPlayer(player)) continue;
        if (!(player->pev->flags & FL_FAKECLIENT)) return false;
        count++;
    }
    return count != 0;
}

/* 160AE0: UTIL_GetClosestPlayer */
CBasePlayer *UTIL_GetClosestPlayer(const float *pos, float *distance)
{
    CBasePlayer *closePlayer = NULL;
    float closeDistSq = 1.0e12f;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!IsNamedPlayer(player) || !V_CBaseEntity_IsAlive(player)) continue;
        xreal x = (xreal)player->pev->origin[0] - pos[0], y = (xreal)player->pev->origin[1] - pos[1], z = (xreal)player->pev->origin[2] - pos[2];
        xreal distSq = x * x + y * y + z * z;
        if (distSq < closeDistSq) {
            closeDistSq = distSq;
            closePlayer = player;
        }
    }
    if (distance) *distance = xsqrt(closeDistSq);
    return closePlayer;
}

/* 160C10: UTIL_IsVisibleToTeam - can anyone living on the team see the spot? */
bool UTIL_IsVisibleToTeam(const float *spot, int team)
{
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        TraceResult result;
        vec3_t eye;
        if (!IsNamedPlayer(player) || !V_CBaseEntity_IsAlive(player) || player->m_iTeam != team) continue;
        edict_t *skip = ENT(player->pev);
        UTIL_TraceLine(V_CBaseEntity_EyePosition(player, eye), spot, ignore_monsters | ignore_glass, skip, &result);
        if (result.flFraction == 1.0f) return true;
    }
    return false;
}

/* 160D30: UTIL_GetLocalPlayer */
CBaseEntity *UTIL_GetLocalPlayer(void)
{
    if (!gpGlobals || gpGlobals->maxClients < 1) return NULL;
    edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(1);
    return ed && !ed->free ? CBaseEntity_InstanceEdict(ed) : NULL;
}

/* 160D70: UTIL_DrawBeamPoints */
void UTIL_DrawBeamPoints(float x1, float y1, float z1, float x2, float y2, float z2, int iLifetime, byte bRed, byte bGreen, byte bBlue)
{
    vec3_t start = {x1, y1, z1};
    int clientSide = g_fClientSide;
    g_fClientSide = 0;
    if (!(s_beamSpriteInit & 1)) {
        s_beamSpriteInit |= 1;
        s_beamSprite = g_engfuncs.pfnPrecacheModel("sprites/smokepuff.spr");
    }
    if (s_beamSprite == 0) s_beamSprite = g_fClientSide ? 0 : g_engfuncs.pfnPrecacheModel("sprites/smokepuff.spr");
    g_fClientSide = clientSide;

    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, start, NULL);
    WRITE_BYTE(0);              /* TE_BEAMPOINTS */
    WRITE_COORD(x1);
    WRITE_COORD(y1);
    WRITE_COORD(z1);
    WRITE_COORD(x2);
    WRITE_COORD(y2);
    WRITE_COORD(z2);
    WRITE_SHORT(s_beamSprite);
    WRITE_BYTE(0);              /* start frame */
    WRITE_BYTE(0);              /* frame rate */
    WRITE_BYTE(iLifetime);
    WRITE_BYTE(10);             /* width */
    WRITE_BYTE(0);              /* noise */
    WRITE_BYTE(bRed);
    WRITE_BYTE(bGreen);
    WRITE_BYTE(bBlue);
    WRITE_BYTE(255);            /* brightness */
    WRITE_BYTE(0);              /* speed */
    MESSAGE_END();
}

/* 160F20: InitBotTrig */
void InitBotTrig(void)
{
    for (int i = 0; i < 256; i++) cosTable[i] = cos((xreal)i * (2.0 * M_PI / 255.0));
}

/* 160F50: BotSIN */
float BotSIN(float angle) { return BotCOS(angle - 90.0f); }

/* 1615C0: Extent_Contains */
int Extent_Contains(const Extent *self, const float *pos)
{
    return pos[0] >= self->lo[0] && pos[0] <= self->hi[0] && pos[1] >= self->lo[1] && pos[1] <= self->hi[1] && pos[2] >= self->lo[2] && pos[2] <= self->hi[2];
}

/* 161620: GetDifficultyLevel */
int GetDifficultyLevel(void)
{
    if (cv_bot_difficulty.value < 0.9f) return BOT_EASY;
    if (cv_bot_difficulty.value < 1.9f) return BOT_NORMAL;
    if (cv_bot_difficulty.value < 2.9f) return BOT_HARD;
    return BOT_EXPERT;
}

/* 171A50: Vector2D_IsLengthLessThan */
bool Vector2D_IsLengthLessThan(const float *self, float length) { return (xreal)length * length > (xreal)self[0] * self[0] + (xreal)self[1] * self[1]; }

/* 171A80: Vector2D_NormalizeInPlace - returns the length */
float Vector2D_NormalizeInPlace(float *self)
{
    xreal len = Length2D(self);
    if (len > 0) {
        xreal inv = 1.0f / len;
        self[0] = self[0] * inv;
        self[1] = self[1] * inv;
    } else {
        self[0] = 1.0f;
        self[1] = 0;
    }
    return len;
}

/* 171AD0: Vector_IsLengthLessThan */
bool Vector_IsLengthLessThan(const float *self, float length) { return (xreal)length * length > DotProduct(self, self); }

/* 171B10: Vector_IsLengthGreaterThan */
bool Vector_IsLengthGreaterThan(const float *self, float length) { return (xreal)length * length < DotProduct(self, self); }

/* 171B50: IsSecondaryWeaponItem - is it a pistol? */
int IsSecondaryWeaponItem(CBasePlayerItem *item)
{
    switch (item->m_iId) {
    case WEAPON_P228:
    case WEAPON_ELITE:
    case WEAPON_FIVESEVEN:
    case WEAPON_USP:
    case WEAPON_GLOCK18:
    case WEAPON_DEAGLE:
        return TRUE;
    }
    return FALSE;
}

/* 171B80: CBasePlayer_IsProtectedByShield */
int CBasePlayer_IsProtectedByShield(CBasePlayer *self)
{
    bool hasShield = g_fClientSide ? g_bClientShield : self->pev && (self->pev->weapons >> 2 & 1);
    return hasShield && self->m_bShieldDrawn;
}

/* 171BC0: IsNotDead */
bool IsNotDead(CBaseEntity *entity) { return entity->pev->deadflag != DEAD_DEAD && entity->pev->deadflag != DEAD_RESPAWNABLE; }

/* 171BE0: OppositeDirection */
int OppositeDirection(int dir)
{
    switch (dir) {
    case NORTH: return SOUTH;
    case EAST: return WEST;
    case WEST: return EAST;
    }
    return NORTH;
}

/* 171C20: DirectionToAngle */
float DirectionToAngle(int dir)
{
    switch (dir) {
    case NORTH: return 270.0f;
    case SOUTH: return 90.0f;
    case WEST: return 180.0f;
    }
    return 0;                   /* EAST */
}

/* 171C60: AngleToDirection */
int AngleToDirection(float angle)
{
    xreal a = angle;
    while (a < 0.0f) a += 360.0f;
    while (a > 360.0f) a -= 360.0f;
    if (a < 45.0f || a > 315.0f) return EAST;
    if (a >= 45.0f && a < 135.0f) return SOUTH;
    if (a >= 135.0f && a < 225.0f) return WEST;
    return NORTH;
}

/* 171D10: NormalizeAngle - -180 <= angle <= 180 */
float NormalizeAngle(float angle)
{
    xreal a = angle;
    while (a < -180.0f) a += 360.0f;
    while (a > 180.0f) a -= 360.0f;
    return a;
}

/* 171D60: VectorsAreEqual */
bool VectorsAreEqual(const float *a, const float *b, float tolerance)
{
    return fabs_((xreal)a[0] - b[0]) < tolerance && fabs_((xreal)a[1] - b[1]) < tolerance && fabs_((xreal)a[2] - b[2]) < tolerance;
}

/* 171DA0: GetBotNameSkill - the first letter of a bot's last name is its skill: 'a' is the best (1), 'z' the worst (0) */
float GetBotNameSkill(const char *name)
{
    if (!name) return 0;
    const char *p = name + strlen_(name) - 1;
    while (p != name && isdigit(*p)) p--;           /* skip a number at the end */
    while (p != name && *p != ' ') p--;
    if (p != name) p++;
    return 1.0f - (tolower(*p) - 'a') * (xreal)0.04f;
}
