/* health_c2.c: health, damage indicators and the radar (hlsdk cl_dll/health.cpp and Counter-Strike's radar) */
#include "hud_elements_c2.h"
#include "environment_c2.h"
#define DMG_SHOWNHUD 0x774118                /* poison, acid, freeze, drown, burn, slowburn, nerve gas, radiation, shock ... */
#define NUM_DMG_TYPES 12
#define PAIN_NAME "sprites/%d_pain.spr"
#define RADAR_CENTER 64
#define RADAR_RANGE 2048
#define RADAR_ENTRIES 18                     /* 0: the bomb, 1..: the players */
#define MAX_HOSTAGES 5
#define RADAR_FLASHING -1.0f                 /* radarflash: never */
/* the hostages that the server shows on the radar */
typedef struct {
    byte dead; vec3_t origin; int _x10;
    float radarflash; int radarflashon, radarflashes;    /* 14 */
    char teamname[16];                       /* 20 */
} hostage_info_t;
_Static_assert(sizeof(hostage_info_t) == 0x30, "hostage_info_t");
GLOBAL(hostage_info_t, g_HostageInfo[MAX_HOSTAGES]);     /* 576C78 */
GLOBAL(int, giDmgFlags[NUM_DMG_TYPES]);      /* 380D18 */
GLOBAL(void *, g_pForceFeedback);            /* 552C70 */
GLOBAL(cvar_t *, cl_minmodels);
GLOBAL(int, g_iTrainingTeam);                /* 548740 */
GLOBAL(const char *, g_pszPlayerModels[]);   /* 5430D8 */
void ForceFeedbackSystem_StartEffect(void *self, int type, float multiplier, int force);
void CreateCorpse(float x, float y, float z, float pitch, float yaw, float roll, const char *model, float animtime, int sequence, int body);
int parsemsg_READ_LONG(void);

/* ---- messages for players and hostages ---- */
/* 1CC410: MsgFunc_BombDrop_ - entry 0 of the radar is the bomb, in the colours of the terrorists */
void MsgFunc_BombDrop_(int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    g_PlayerExtraInfo[0].origin[0] = READ_COORD();
    g_PlayerExtraInfo[0].origin[1] = READ_COORD();
    g_PlayerExtraInfo[0].origin[2] = READ_COORD();
    g_PlayerExtraInfo[0].radarflash = gHUD.m_flTime;
    g_PlayerExtraInfo[0].radarflashon = 1;
    g_PlayerExtraInfo[0].radarflashes = 99999;
    strcpy_(g_PlayerExtraInfo[0].teamname, "TERRORIST");
    g_PlayerExtraInfo[0].dead = FALSE;
}

/* 1CC4A0: MsgFunc_HostagePos_ */
void MsgFunc_HostagePos_(int iSize, void *pbuf)
{
    int flag, idx;

    BEGIN_READ(pbuf, iSize);
    flag = READ_BYTE();
    idx = READ_BYTE();
    if (idx < MAX_HOSTAGES) {
        g_HostageInfo[idx].origin[0] = READ_COORD();
        g_HostageInfo[idx].origin[1] = READ_COORD();
        g_HostageInfo[idx].origin[2] = READ_COORD();
        if (flag == 1) {                         /* the first message about it */
            g_HostageInfo[idx].radarflash = gHUD.m_flTime;
            g_HostageInfo[idx].radarflashon = 1;
            g_HostageInfo[idx].radarflashes = 99999;
        }
        strcpy_(g_HostageInfo[idx].teamname, "CT");
        g_HostageInfo[idx].dead = FALSE;
    }
}

/* 1CC570: MsgFunc_HostageK_ */
void MsgFunc_HostageK_(int iSize, void *pbuf)
{
    int idx;

    BEGIN_READ(pbuf, iSize);
    idx = READ_BYTE();
    if (idx < MAX_HOSTAGES) {
        g_HostageInfo[idx].radarflash = gHUD.m_flTime;
        g_HostageInfo[idx].radarflashes = 15;
        g_HostageInfo[idx].dead = TRUE;
    }
}

/* 1D3840: MsgFunc_Health */
int MsgFunc_Health(const char *pszName, int iSize, void *pbuf)
{
    CHudHealth *self = gHudHealth;
    int x;

    BEGIN_READ(pbuf, iSize);
    x = READ_BYTE();
    self->m_iFlags |= HUD_ACTIVE;
    if (x != self->m_iHealth) {                  /* only update the fade if we've changed health */
        self->m_fFade = FADE_TIME;
        self->m_iHealth = x;
    }
    return 1;
}

int CHudHealth_MsgFunc_Damage(CHudHealth *self, int iSize, void *pbuf); int CHudHealth_MsgFunc_ScoreAttrib(int iSize, void *pbuf);
int CHudHealth_MsgFunc_Radar(int iSize, void *pbuf); int CHudHealth_MsgFunc_ClCorpse(int iSize, void *pbuf);
/* 1D38A0: MsgFunc_Damage */
int MsgFunc_Damage(const char *pszName, int iSize, void *pbuf) { return CHudHealth_MsgFunc_Damage(gHudHealth, iSize, pbuf); }
/* 1D38C0: MsgFunc_ScoreAttrib */
int MsgFunc_ScoreAttrib(const char *pszName, int iSize, void *pbuf) { return CHudHealth_MsgFunc_ScoreAttrib(iSize, pbuf); }
/* 1D38D0: MsgFunc_Radar */
int MsgFunc_Radar(const char *pszName, int iSize, void *pbuf) { return CHudHealth_MsgFunc_Radar(iSize, pbuf); }
/* 1D38E0: MsgFunc_ClCorpse */
int MsgFunc_ClCorpse(const char *pszName, int iSize, void *pbuf) { return CHudHealth_MsgFunc_ClCorpse(iSize, pbuf); }

/* 1D38F0: MsgFunc_ReceiveW */
int MsgFunc_ReceiveW(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    g_Environment.m_WeatherType = READ_BYTE();
    return 1;
}

/* 1D37D0: TrackPlayer_f - the player last pointed at gets another colour on the radar */
void TrackPlayer_f(void)
{
    int client = gHudHealth->m_iPlayerLastPointedAt;

    if (client >= 1 && client <= 32)
        gHudHealth->m_bTrackArray[client - 1] = TRUE;
}

/* 1D37F0: ClearPlayers_f */
void ClearPlayers_f(void) { memset(gHudHealth->m_bTrackArray, 0, sizeof(gHudHealth->m_bTrackArray)); }
/* 1D3820: DrawRadar_f */
void DrawRadar_f(void) { gHudHealth->m_bDrawRadar = TRUE; }
/* 1D3830: HideRadar_f */
void HideRadar_f(void) { gHudHealth->m_bDrawRadar = FALSE; }

/* 1D3940: CHudHealth_Init */
int CHudHealth_Init(CHudHealth *self)
{
    HOOK_MESSAGE(Health);
    HOOK_MESSAGE(Damage);
    HOOK_MESSAGE(Radar);
    HOOK_MESSAGE(ScoreAttrib);
    HOOK_MESSAGE(ReceiveW);
    HOOK_MESSAGE(ClCorpse);
    gEngfuncs.pfnAddCommand("trackplayer", TrackPlayer_f);
    gEngfuncs.pfnAddCommand("clearplayers", ClearPlayers_f);
    gEngfuncs.pfnAddCommand("drawradar", DrawRadar_f);
    gEngfuncs.pfnAddCommand("hideradar", HideRadar_f);
    self->m_iHealth = 100;
    self->m_fFade = 0;
    self->m_iFlags = 0;
    self->m_bitsDamage = 0;
    self->m_fAttackFront = self->m_fAttackRear = self->m_fAttackRight = self->m_fAttackLeft = 0;
    giDmgHeight = 0;
    giDmgWidth = 0;
    memset(self->m_dmg, 0, sizeof(self->m_dmg));
    memset(self->m_bTrackArray, 0, sizeof(self->m_bTrackArray));
    self->m_iPlayerLastPointedAt = 0;
    self->m_iLocalPlayer = 0;
    self->m_bDrawRadar = TRUE;
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    return 1;
}

/* 1D3AA0: CHudHealth_Reset */
void CHudHealth_Reset(CHudHealth *self)
{
    int i;

    self->m_fAttackFront = self->m_fAttackRear = self->m_fAttackRight = self->m_fAttackLeft = 0;
    self->m_bitsDamage = 0;                      /* make sure the pain compass is cleared when the player respawns */
    for (i = 0; i < NUM_DMG_TYPES; i++)
        self->m_dmg[i].fExpire = 0;
}

/* 1D3AD0: CHudHealth_VidInit */
int CHudHealth_VidInit(CHudHealth *self)
{
    const wrect_t *rc;
    int index;

    self->m_hSprite = 0;
    self->m_HUD_dmg_bio = CHud_GetSpriteIndex(&gHUD, "dmg_bio") + 1;
    self->m_HUD_cross = CHud_GetSpriteIndex(&gHUD, "cross");
    rc = CHud_GetSpriteRect(&gHUD, self->m_HUD_dmg_bio);
    giDmgHeight = SpriteWidth(rc);
    giDmgWidth = SpriteHeight(rc);
    index = CHud_GetSpriteIndex(&gHUD, "radar");
    self->m_hrad = CHud_GetSpriteRect(&gHUD, index);
    self->m_hrad->left = self->m_hrad->top = 0;
    self->m_hrad->right = self->m_hrad->bottom = 128;
    self->m_hRadar = CHud_GetSprite(&gHUD, index);
    index = CHud_GetSpriteIndex(&gHUD, "radarback");
    self->m_hradopaque = CHud_GetSpriteRect(&gHUD, index);
    self->m_hRadaropaque = CHud_GetSprite(&gHUD, index);
    return 1;
}

/* ---- damage ---- */
/* 1D4060: CHudHealth_CalcDamageDirection - from which sides the damage comes; close by: from all */
void CHudHealth_CalcDamageDirection(CHudHealth *self, float x, float y, float z)
{
    vec3_t vecFrom = { x, y, z }, dir, forward, right, up, angles;
    float flDistToTarget, side, front;

    if (vecFrom[0] == 0 && vecFrom[1] == 0 && vecFrom[2] == 0) {
        self->m_fAttackFront = self->m_fAttackRear = self->m_fAttackRight = self->m_fAttackLeft = 0;
        return;
    }
    VectorSubtract(vecFrom, gHUD.m_vecOrigin, vecFrom);
    VectorCopy(gHUD.m_vecAngles, angles);
    flDistToTarget = (xreal)vecFrom[2] * vecFrom[2] + (xreal)vecFrom[1] * vecFrom[1] + (xreal)vecFrom[0] * vecFrom[0];
    Vector_Normalize(vecFrom, dir);
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    side = (xreal)right[2] * dir[2] + (xreal)right[1] * dir[1] + (xreal)right[0] * dir[0];
    front = (xreal)forward[2] * dir[2] + (xreal)forward[1] * dir[1] + (xreal)forward[0] * dir[0];
    if (sqrtl(flDistToTarget) <= 50) {
        self->m_fAttackFront = self->m_fAttackRear = self->m_fAttackRight = self->m_fAttackLeft = 1;
        return;
    }
    if (front > 0) {
        if (front > 0.3 && !(self->m_fAttackFront > front))
            self->m_fAttackFront = front;
    } else if (-front > 0.3 && !(-front < self->m_fAttackRear))
        self->m_fAttackRear = -front;
    if (side > 0) {
        if (side > 0.3 && !(self->m_fAttackRight > side))
            self->m_fAttackRight = side;
    } else if (-side > 0.3 && !(-side < self->m_fAttackLeft))
        self->m_fAttackLeft = -side;
}

/* 1D4940: CHudHealth_UpdateTiles - show the icons of the damage types in bitsDamage, new ones at the bottom */
void CHudHealth_UpdateTiles(CHudHealth *self, float flTime, int bitsDamage)
{
    int bitsOn = ~self->m_bitsDamage & bitsDamage, i, j;     /* which types are new? */

    for (i = 0; i < NUM_DMG_TYPES; i++) {
        DAMAGE_IMAGE *pdmg = &self->m_dmg[i];

        if (self->m_bitsDamage & giDmgFlags[i]) {            /* is this one already on? */
            pdmg->fExpire = flTime + DMG_IMAGE_LIFE;         /* extend the duration */
            if (!pdmg->fBaseline)
                pdmg->fBaseline = flTime;
        }
        if (bitsOn & giDmgFlags[i]) {                        /* are we just turning it on? */
            pdmg->fExpire = flTime + DMG_IMAGE_LIFE;
            pdmg->x = giDmgWidth / 8;
            pdmg->y = 425 - giDmgHeight * 2;
            for (j = 0; j < NUM_DMG_TYPES; j++)              /* move everyone else up */
                if (j != i && self->m_dmg[j].y)
                    self->m_dmg[j].y -= giDmgHeight;
        }
    }
    self->m_bitsDamage |= bitsDamage;                        /* damage bits are only turned on here; they are turned off when the draw function expires them */
}

/* 1D3BC0: CHudHealth_MsgFunc_Damage */
int CHudHealth_MsgFunc_Damage(CHudHealth *self, int iSize, void *pbuf)
{
    int armor, damageTaken, bitsDamage;
    vec3_t vecFrom;

    BEGIN_READ(pbuf, iSize);
    armor = READ_BYTE();                         /* armor */
    damageTaken = READ_BYTE();                   /* health */
    bitsDamage = parsemsg_READ_LONG();           /* damage bits */
    vecFrom[0] = READ_SHORT() * (1.0 / 8);
    vecFrom[1] = READ_SHORT() * (1.0 / 8);
    vecFrom[2] = READ_SHORT() * (1.0 / 8);
    CHudHealth_UpdateTiles(self, gHUD.m_flTime, bitsDamage & DMG_SHOWNHUD);
    if (damageTaken <= 0 && armor <= 0)          /* actually took damage? */
        return 1;
    CHudHealth_CalcDamageDirection(self, vecFrom[0], vecFrom[1], vecFrom[2]);
    if (!g_pForceFeedback)
        return 1;
    if (bitsDamage & DMG_EXPLOSION)              /* the controller rumbles */
        ForceFeedbackSystem_StartEffect(g_pForceFeedback, 0, damageTaken * 0.005 + 50, FALSE);
    else if (bitsDamage & DMG_BLAST)
        ForceFeedbackSystem_StartEffect(g_pForceFeedback, 0, 0.5f, FALSE);
    else if (bitsDamage & DMG_FALL)
        ForceFeedbackSystem_StartEffect(g_pForceFeedback, 1, (xreal)damageTaken * 0.005f + 50, FALSE);
    else if (bitsDamage & DMG_BULLET)
        ForceFeedbackSystem_StartEffect(g_pForceFeedback, 3, (xreal)damageTaken * 0.5f + 50, FALSE);
    return 1;
}

/* CHudHealth::GetPainColor: green (white on the Xbox) until it hurts, red below 25 */
static inline void GetPainColor(int iHealth, int *r, int *g, int *b)
{
    if (iHealth > 25)
        *r = *g = *b = 255;
    else {
        *r = 250;
        *g = *b = 0;
    }
}

static inline void DrawPainArrow(const CHudHealth *self, float *attack, int frame, xreal fFade)
{
    int r, g, b, shade, x, y;
    xreal left;

    if (!(*attack > 0.4)) {
        *attack = 0;
        return;
    }
    GetPainColor(self->m_iHealth, &r, &g, &b);
    shade = (int)(255 * (*attack > 0.5 ? *attack : 0.5));
    ScaleColors(&r, &g, &b, shade);
    gEngfuncs.pfnSPR_Set(self->m_hSprite, r, g, b);
    /* 296, 221: the middle of the screen */
    if (frame == 0) {                            /* front */
        x = 296 - gEngfuncs.pfnSPR_Width(self->m_hSprite, frame) / 2;
        y = 221 - gEngfuncs.pfnSPR_Height(self->m_hSprite, frame) * 3;
    } else if (frame == 1) {                     /* right */
        x = 296 + gEngfuncs.pfnSPR_Width(self->m_hSprite, frame) * 2;
        y = 221 - gEngfuncs.pfnSPR_Height(self->m_hSprite, frame) / 2;
    } else if (frame == 2) {                     /* rear */
        x = 296 - gEngfuncs.pfnSPR_Width(self->m_hSprite, frame) / 2;
        y = 221 + gEngfuncs.pfnSPR_Height(self->m_hSprite, frame) * 2;
    } else {                                     /* left */
        x = 296 - gEngfuncs.pfnSPR_Width(self->m_hSprite, frame) * 3;
        y = 221 - gEngfuncs.pfnSPR_Height(self->m_hSprite, frame) / 2;
    }
    gEngfuncs.pfnSPR_DrawAdditive(frame, x + SAFE_X, y + SAFE_Y, NULL);
    left = *attack - fFade;
    *attack = left < 0 ? 0 : left;
}

/* 1D42C0: CHudHealth_DrawPain */
int CHudHealth_DrawPain(CHudHealth *self)
{
    float fFade;

    if (!(self->m_fAttackFront || self->m_fAttackRear || self->m_fAttackLeft || self->m_fAttackRight))
        return 1;
    fFade = gHUD.m_flTimeDelta * 2;
    DrawPainArrow(self, &self->m_fAttackFront, 0, fFade);
    DrawPainArrow(self, &self->m_fAttackRight, 1, fFade);
    DrawPainArrow(self, &self->m_fAttackRear, 2, fFade);
    DrawPainArrow(self, &self->m_fAttackLeft, 3, fFade);
    return 1;
}

/* 1D4760: CHudHealth_DrawDamage - the icons of gas, fire, cold ..., blinking */
int CHudHealth_DrawDamage(CHudHealth *self, float flTime)
{
    xreal wave;
    int i, j, a, r;

    if (!self->m_bitsDamage)
        return 1;
    wave = sinl((xreal)flTime * 2);
    a = (int)((wave > 0 ? wave : -wave) * 256.0);
    r = (int)((xreal)a * 0.00392156886f * 255);
    for (i = 0; i < NUM_DMG_TYPES; i++)          /* draw all the items */
        if (self->m_bitsDamage & giDmgFlags[i]) {
            gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, self->m_HUD_dmg_bio + i), r, r, r);
            gEngfuncs.pfnSPR_DrawAdditive(0, self->m_dmg[i].x + SAFE_X, self->m_dmg[i].y + SAFE_Y, CHud_GetSpriteRect(&gHUD, self->m_HUD_dmg_bio + i));
        }
    for (i = 0; i < NUM_DMG_TYPES; i++) {        /* check for bits that should be expired */
        DAMAGE_IMAGE *pdmg = &self->m_dmg[i];

        if (self->m_bitsDamage & giDmgFlags[i]) {
            xreal expire = (xreal)flTime + DMG_IMAGE_LIFE;

            if (!(expire < pdmg->fExpire))
                expire = pdmg->fExpire;
            pdmg->fExpire = expire;
            if (expire <= flTime && a < 40) {    /* when the time has expired and the flash is at the low point of the cycle */
                int y = pdmg->y;

                pdmg->fExpire = 0;
                pdmg->x = pdmg->y = 0;
                for (j = 0; j < NUM_DMG_TYPES; j++)          /* move everyone above down */
                    if (self->m_dmg[j].y && self->m_dmg[j].y < y)
                        self->m_dmg[j].y += giDmgHeight;
                self->m_bitsDamage &= ~giDmgFlags[i];        /* clear the bits */
            }
        }
    }
    return 1;
}

/* ---- radar ---- */
/* 1D5170: DrawRadarDot - a square, or a T shape for somebody far above or below */
enum { DOT_BOMB = 1, DOT_HOSTAGE = 2, DOT_PLAYER = 4 };      /* flashing ones are larger */
void DrawRadarDot(int x, int y, float z_diff, int iBaseDotSize, int flags, int r, int g, int b, int a)
{
    xreal diff = z_diff;

    if (flags & DOT_PLAYER)
        gEngfuncs.pfnFillRGBA(x + SAFE_X - 3, y + SAFE_Y - 3, iBaseDotSize + 3, iBaseDotSize + 3, r, g, b, a);
    else if (diff < -128) {                      /* below player */
        int iBar;

        diff = -diff;
        if (diff > 3096)
            diff = 3096;
        iBar = (int)(diff * 0.0025f);
        gEngfuncs.pfnFillRGBA(x + SAFE_X, y + SAFE_Y, 1, iBaseDotSize * 2 + iBar, r, g, b, a);
        gEngfuncs.pfnFillRGBA(x + SAFE_X - 2, y + SAFE_Y + iBaseDotSize * 2 + iBar, 5, 1, r, g, b, a);
    } else if (diff > 128) {                     /* above player */
        float height = diff > 3096 ? 3096 : diff;

        gEngfuncs.pfnFillRGBA(x + SAFE_X - 2, y + SAFE_Y, 5, 1, r, g, b, a);
        gEngfuncs.pfnFillRGBA(x + SAFE_X, y + SAFE_Y + 1, 1, iBaseDotSize * 2 - (int)((xreal)height * -0.0025f) - 1, r, g, b, a);
    } else if (flags & (DOT_BOMB | DOT_HOSTAGE))
        gEngfuncs.pfnFillRGBA(x + SAFE_X - 1, y + SAFE_Y - 1, iBaseDotSize + 1, iBaseDotSize + 1, r, g, b, a);
    else
        gEngfuncs.pfnFillRGBA(x + SAFE_X, y + SAFE_Y, iBaseDotSize, iBaseDotSize, r, g, b, a);
}

/* the place on the radar, forward is up; FALSE when it is outside */
static inline int WorldToRadar(const vec3_t vPlayerOrigin, const vec3_t vObjectOrigin, int *iX, int *iY, float *z_diff)
{
    float dx = vObjectOrigin[0] - vPlayerOrigin[0], dy = vObjectOrigin[1] - vPlayerOrigin[1], iRadius, cosine, sine, y_new;
    xreal angle = atan2l((xreal)dy / dx, 1) * 180 * 0.31830988614222805, x_new, len;     /* 1 / 3.141592654 */

    *z_diff = vObjectOrigin[2] - vPlayerOrigin[2];
    if (dx == 0 && dy == 0)
        angle = 0;                               /* not a number in the original, with the same result */
    if (dx < 0)
        angle += 180;
    else if (dx >= 0 && dy < 0)
        angle += 360;
    iRadius = -sqrtl((xreal)dy * dy + (xreal)dx * dx);       /* tex coords are y-down */
    angle = (gHUD.m_vecAngles[1] - angle) * 3.141592654 * 0.0055555557f;
    cosine = cosl(angle);
    sine = sinl(angle);
    x_new = (xreal)cosine * 0 - (xreal)sine * iRadius;       /* transform the point */
    y_new = (xreal)cosine * iRadius + (xreal)sine * 0;
    len = -(xreal)iRadius;
    if (len > RADAR_RANGE) {                     /* clip the dots at the border */
        xreal scale = 1 / (len * (1.0f / RADAR_RANGE));

        x_new *= scale;
        y_new = scale * y_new;
    }
    *iX = RADAR_CENTER - (int)(x_new * -(1.0f / 32));
    *iY = RADAR_CENTER - (int)((xreal)y_new * -(1.0f / 32));
    return *iX >= 0 && *iY >= 0 && *iX <= 2 * RADAR_CENTER && *iY <= 2 * RADAR_CENTER;
}

/* 1D5310: CHudHealth_DrawRadar - the team mates, the hostages and the bomb */
void CHudHealth_DrawRadar(CHudHealth *self, float flTime)
{
    vec3_t origin;
    char teamname[20];
    float z_diff;
    int i, iX, iY;

    VectorCopy(gHUD.m_vecOrigin, origin);
    strcpy_(teamname, g_PlayerExtraInfo[self->m_iLocalPlayer].teamname);
    if (g_PlayerExtraInfo[self->m_iLocalPlayer].dead == TRUE)
        return;
    gEngfuncs.pfnSPR_Set(self->m_hRadar, 255, 255, 255);
    gEngfuncs.pfnSPR_DrawAdditive(0, SAFE_X, SAFE_Y, self->m_hrad);
    for (i = 0; i < RADAR_ENTRIES; i++) {
        extra_player_info_t *info = &g_PlayerExtraInfo[i];
        int r, g, b, size = 2;

        if (i == self->m_iLocalPlayer || !FStrEq(teamname, info->teamname) || info->dead)
            continue;
        if (!WorldToRadar(origin, info->origin, &iX, &iY, &z_diff))
            continue;
        if (info->has_c4 || (info->vip && (g_iTrainingTeam == 2 || g_iTrainingTeam == 0))) {
            r = 250;
            g = b = 0;
        } else if (i > 0 && self->m_bTrackArray[i - 1] == TRUE) {
            r = 185;
            g = b = 20;
            size = 4;
        } else {
            r = 150;
            g = 75;
            b = 250;
        }
        if (i != 0)
            DrawRadarDot(iX, iY, z_diff, size, 0, r, g, b, 235);
        if (info->radarflash != RADAR_FLASHING && flTime > info->radarflash && info->radarflashes > 0) {
            info->radarflash = (xreal)flTime + 0.15;
            info->radarflashon = 1 - info->radarflashon;
            info->radarflashes--;
        }
        if (info->radarflashon == 1 && info->radarflashes > 0) {
            if (i == 0)
                DrawRadarDot(iX, iY, z_diff, size, DOT_BOMB, 250, 0, 0, 245);
            else
                DrawRadarDot(iX, iY, z_diff, size, DOT_PLAYER, 230, 110, 25, 245);
        }
    }
    for (i = 0; i < MAX_HOSTAGES; i++) {
        hostage_info_t *hostage = &g_HostageInfo[i];

        /* the own ones, and all that have just died */
        if (!(FStrEq(teamname, hostage->teamname) && !hostage->dead) && !(hostage->dead == TRUE && hostage->radarflash != RADAR_FLASHING))
            continue;
        if (!WorldToRadar(origin, hostage->origin, &iX, &iY, &z_diff))
            continue;
        if (hostage->radarflash != RADAR_FLASHING && flTime > hostage->radarflash && hostage->radarflashes > 0) {
            hostage->radarflash = (xreal)(hostage->dead ? 0.15f : 0.35f) + flTime;
            hostage->radarflashon = 1 - hostage->radarflashon;
            hostage->radarflashes--;
        }
        if (hostage->radarflashon == 1 && hostage->radarflashes > 0) {
            if (hostage->dead)
                DrawRadarDot(iX, iY, z_diff, 2, DOT_HOSTAGE, 250, 25, 25, 245);
            else
                DrawRadarDot(iX, iY, z_diff, 2, DOT_HOSTAGE, 50, 50, 255, 245);
        }
    }
}

/* 1D5980: CHudHealth_MsgFunc_Radar - where a team mate is */
int CHudHealth_MsgFunc_Radar(int iSize, void *pbuf)
{
    int index;
    float x, y, z;

    BEGIN_READ(pbuf, iSize);
    index = READ_BYTE();
    x = READ_COORD();
    y = READ_COORD();
    z = READ_COORD();
    g_PlayerExtraInfo[index].origin[0] = x;
    g_PlayerExtraInfo[index].origin[1] = y;
    g_PlayerExtraInfo[index].origin[2] = z;
    return 1;
}

/* 1D5A10: CHudHealth_GetLocalPlayer */
void CHudHealth_GetLocalPlayer(CHudHealth *self)
{
    int i;

    for (i = 1; i <= MAX_PLAYERS + 1; i++) {
        gEngfuncs.pfnGetPlayerInfo(i, &g_PlayerInfoList[i]);
        if (g_PlayerInfoList[i].thisplayer)
            self->m_iLocalPlayer = i;
    }
}

/* 1D5A50: CHudHealth_MsgFunc_ScoreAttrib */
int CHudHealth_MsgFunc_ScoreAttrib(int iSize, void *pbuf)
{
    short index;
    int flags;

    BEGIN_READ(pbuf, iSize);
    index = READ_BYTE();
    flags = READ_BYTE();
    if (index > 0 && index <= MAX_PLAYERS + 1) {
        g_PlayerExtraInfo[index].dead = flags & 1;
        g_PlayerExtraInfo[index].has_c4 = flags >> 1 & 1;
        g_PlayerExtraInfo[index].vip = flags >> 2 & 1;
    }
    return 1;
}

/* 1D5AE0: CHudHealth_MsgFunc_ClCorpse - a dead player is drawn by the client alone */
int CHudHealth_MsgFunc_ClCorpse(int iSize, void *pbuf)
{
    vec3_t origin, angles;
    float delay, animtime;
    char szModel[64];
    int sequence, body;
    const char *pModel;

    BEGIN_READ(pbuf, iSize);
    pModel = READ_STRING();
    origin[0] = (xreal)parsemsg_READ_LONG() * 0.0078125f;    /* 1 / 128 */
    origin[1] = (xreal)parsemsg_READ_LONG() * 0.0078125f;
    origin[2] = (xreal)parsemsg_READ_LONG() * 0.0078125f;
    angles[0] = READ_COORD();
    angles[1] = READ_COORD();
    angles[2] = READ_COORD();
    delay = (xreal)parsemsg_READ_LONG() * 0.01f;
    animtime = gEngfuncs.GetClientTime() + delay;
    sequence = READ_BYTE();
    body = READ_BYTE();
    READ_BYTE();                                 /* classID */
    if (cl_minmodels->value == 0)
        sprintf(szModel, "models/player/%s/%s.mdl", pModel, pModel);
    else
        strcpy_(szModel, FStrEq(pModel, "sas") ? g_pszPlayerModels[2] : g_pszPlayerModels[1]);
    CreateCorpse(VEC(origin), VEC(angles), szModel, animtime, sequence, body);
    return 1;
}

/* 1D3E30: CHudHealth_Draw */
int CHudHealth_Draw(CHudHealth *self, float flTime)
{
    int r, g, b, a, x, y, HealthWidth, CrossWidth;

    CHudHealth_GetLocalPlayer(self);
    if ((gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH) || g_iUser1)
        return 1;
    if (!(byte)gHUD.m_fPlayerDead && self->m_bDrawRadar == TRUE && gHUD.m_iFOV >= 90)
        CHudHealth_DrawRadar(self, flTime);
    if (!self->m_hSprite)
        self->m_hSprite = LoadSprite(PAIN_NAME);
    a = FadeAlpha(&self->m_fFade);               /* has health changed? flash the health number */
    if (self->m_iHealth <= 15)                   /* if health is getting low, make it bright red */
        a = 255;
    GetPainColor(self->m_iHealth, &r, &g, &b);
    ScaleColors(&r, &g, &b, a);
    if (gHUD.m_iWeaponBits & (1u << WEAPON_SUIT)) {
        HealthWidth = SpriteWidth(CHud_GetSpriteRect(&gHUD, gHUD.m_HUD_number_0));
        CrossWidth = SpriteWidth(CHud_GetSpriteRect(&gHUD, self->m_HUD_cross));
        y = 425 - gHUD.m_iFontHeight / 2 - gHUD.m_iFontHeight;
        x = CrossWidth / 2 + 24;
        gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, self->m_HUD_cross), r, g, b);
        gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, CHud_GetSpriteRect(&gHUD, self->m_HUD_cross));
        CHud_DrawHudNumber(&gHUD, CrossWidth + HealthWidth / 2 + 24, y, DHN_3DIGITS | DHN_DRAWZERO, self->m_iHealth, r, g, b);
    }
    CHudHealth_DrawDamage(self, flTime);
    return CHudHealth_DrawPain(self);
}
