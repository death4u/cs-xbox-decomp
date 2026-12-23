/* hud_status_c2.c: the small elements of the HUD: armour, second ammunition, train, geiger counter, flashlight, status icons, the
 * round timer, the progress bar (hlsdk cl_dll/battery.cpp, ammo_secondary.cpp, train.cpp, geiger.cpp, flashlight.cpp,
 * status_icons.cpp and Counter-Strike's timer.cpp) and the messages of CHud itself (hud_msg.cpp) */
#include "hud_elements_c2.h"
#include "environment_c2.h"
#include "studio_c2.h"
void Xbox_StatsStart(void);
GLOBAL(byte, g_x55234C);                     /* 55234C: the statistics run */
GLOBAL(int, g_x74A27C);                      /* 74A27C */
GLOBAL(byte, g_bInBuyZone);                  /* 552346 */
GLOBAL(float, g_FogParameters[7]);           /* 548E64: end, start, density, colour ... */
GLOBAL(byte, g_bFogOn);                      /* 552CAC */
extern void *g_GlassPanes[40][40][40];          /* 57F0A8: the shards of the breaking panes of glass */

/* ---- hud_msg.cpp ---- */
/* 1CC350: GlassPane_Clear */
void GlassPane_Clear(void *(*pane)[40])
{
    int x, y;

    for (x = 0; x < 40; x++)
        for (y = 0; y < 40; y++)
            pane[y][x] = NULL;
}

/* 1CC390: CHud_MsgFunc_ResetHUD */
int CHud_MsgFunc_ResetHUD(CHud *self)
{
    HUDLIST *pList;
    int i;

    for (pList = self->m_pHudList; pList; pList = pList->pNext)      /* clear all hud data */
        if (pList->p)
            V_CHudBase_Reset(pList->p);
    self->m_flMouseSensitivity = 0;
    for (i = 0; i < 17; i++)
        self->m_iObserverFOV[i] = (int)(self->m_pCvarDefaultFOV->value > 90 ? self->m_pCvarDefaultFOV->value : 90);
    self->m_iConcussionEffect = 0;               /* reset concussion effect */
    if (g_pParticleMan)
        V_IParticleMan_ResetParticles(g_pParticleMan);
    return 1;
}

/* 1CC5D0: CHud_MsgFunc_InitHUD - prepare all hud data */
void CHud_MsgFunc_InitHUD(CHud *self)
{
    HUDLIST *pList;
    int i;

    gHUD.m_x20 = 0.1f;
    for (i = 0; i < 7; i++)                      /* no fog until the map asks for it */
        g_FogParameters[i] = 0;
    IClientStudio.Mem_Calloc = NULL;             /* the original clears one float too many behind the fog's colour */
    g_FogParameters[2] = 1000;
    g_FogParameters[0] = 3000;
    g_bFogOn = FALSE;
    CEnvironment_Reset(&g_Environment);
    for (i = 0; i < 40; i++)
        GlassPane_Clear(g_GlassPanes[i]);
    g_bFogOn = g_FogParameters[1] != 0;
    if (g_pParticleMan)
        V_IParticleMan_ResetParticles(g_pParticleMan);
    for (i = 0; i < 40; i++)
        GlassPane_Clear(g_GlassPanes[i]);
    for (pList = self->m_pHudList; pList; pList = pList->pNext)
        if (pList->p)
            V_CHudBase_InitHUDData(pList->p);
}

/* 1CC730: CHud_MsgFunc_Concuss */
int CHud_MsgFunc_Concuss(CHud *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iConcussionEffect = READ_BYTE();
    if (self->m_iConcussionEffect)
        CHudStatusIcons_EnableIcon((CHudStatusIcons *)&self->m_StatusIcons, "dmg_concuss", 255, 160, 0, FALSE);
    else
        CHudStatusIcons_DisableIcon((CHudStatusIcons *)&self->m_StatusIcons, "dmg_concuss");
    return 1;
}

/* 1CC7C0: MsgFunc_ReloadSound_ - somebody near reloads; type 0: a shotgun */
int MsgFunc_ReloadSound_(int iSize, void *pbuf)
{
    int vol, type;

    BEGIN_READ(pbuf, iSize);
    vol = (short)READ_BYTE();
    type = (short)READ_BYTE();
    gEngfuncs.pfnPlaySoundByName(type == 0 ? "weapons/generic_shot_reload.wav" : "weapons/generic_reload.wav", vol * (xreal)0.00392156886f);
    return 1;
}

/* ---- train ---- */
/* 1D3770: CHudTrain_MsgFunc_Train */
int CHudTrain_MsgFunc_Train(CHudTrain *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iPos = READ_BYTE();                  /* update Train data */
    if (self->m_iPos)
        self->m_iFlags |= HUD_ACTIVE;
    else
        self->m_iFlags &= ~HUD_ACTIVE;
    return 1;
}

/* 1D3600: MsgFunc_Train */
int MsgFunc_Train(const char *pszName, int iSize, void *pbuf) { return CHudTrain_MsgFunc_Train(gHudTrain, iSize, pbuf); }

/* 1D3620: CHudTrain_Init */
int CHudTrain_Init(CHudTrain *self)
{
    HOOK_MESSAGE(Train);
    self->m_iPos = 0;
    self->m_iFlags = 0;
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    return 1;
}

/* 1D3690: CHudTrain_VidInit */
int CHudTrain_VidInit(CHudTrain *self)
{
    self->m_hSprite = 0;
    return 1;
}

/* 1D36A0: CHudTrain_Draw */
int CHudTrain_Draw(CHudTrain *self, float fTime)
{
    if (!self->m_hSprite) {
        char sz[256];

        sprintf(sz, "sprites/%d_train.spr", g_iScreenWidth);
        self->m_hSprite = gEngfuncs.pfnSPR_Load(sz);
    }
    if (self->m_iPos) {
        int x, y;

        gEngfuncs.pfnSPR_Set(self->m_hSprite, 255, 255, 255);
        /* this should show up to the right and part way up the armor number */
        y = 408 - gHUD.m_iFontHeight - gEngfuncs.pfnSPR_Height(self->m_hSprite, 0);
        x = 181 + gEngfuncs.pfnSPR_Width(self->m_hSprite, 0) / 4;
        gEngfuncs.pfnSPR_DrawAdditive(self->m_iPos - 1, x + SAFE_X, y + SAFE_Y, NULL);
    }
    return 1;
}

/* ---- round timer ---- */
/* 1D4DE0: CHudTimer_MsgFunc_RoundTime */
int CHudTimer_MsgFunc_RoundTime(CHudTimer *self, int iSize, void *pbuf)
{
    int time, reason;

    BEGIN_READ(pbuf, iSize);
    time = READ_SHORT();
    self->m_bPanicColorChange = FALSE;
    self->m_flTimeLeft = time;
    reason = READ_BYTE();
    if (g_x74A27C == 0 && reason == 3) {
        g_x55234C = TRUE;
        Xbox_StatsStart();
    }
    self->m_flNextFlash = 0;
    return 1;
}

/* 1D4A90: MsgFunc_RoundTime */
int MsgFunc_RoundTime(const char *pszName, int iSize, void *pbuf) { return CHudTimer_MsgFunc_RoundTime(gHudTimer, iSize, pbuf); }

/* 1D4AB0: CHudTimer_Init */
int CHudTimer_Init(CHudTimer *self)
{
    HOOK_MESSAGE(RoundTime);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    V_CHudBase_Reset(self);
    return 1;
}

/* 1D4B30: CHudTimer_VidInit */
int CHudTimer_VidInit(CHudTimer *self)
{
    self->m_HUD_timer = CHud_GetSpriteIndex(&gHUD, "stopwatch");
    return 1;
}

/* 1D4B50: CHudTimer_Reset */
void CHudTimer_Reset(CHudTimer *self)
{
    self->m_iFlags |= HUD_ACTIVE;
    self->m_x1C = 0;
    self->m_flTimeEnd = 0;
    self->m_flTimeLeft = 0;
    self->m_flNextFlash = 0;
    self->m_bPanicColorChange = FALSE;
}

/* 1D4B70: CHudTimer_Draw - the last 30 seconds flash, faster and faster */
int CHudTimer_Draw(CHudTimer *self, float flTime)
{
    static const struct { int seconds; double interval; } flashes[] = { { 2, 0.05 }, { 5, 0.1 }, { 10, 0.2 }, { 20, 0.4 }, { 30, 0.8 } };
    const wrect_t *rc;
    int iTimer, r, g, b, x, y, i;

    if (self->m_flTimeLeft != 0) {
        self->m_flTimeEnd = flTime + self->m_flTimeLeft;
        self->m_flTimeLeft = 0;
    }
    if ((gHUD.m_iHideHUDDisplay & HIDEHUD_TIMER) || V_Panel_isVisible(gViewPort->m_pSpectatorPanel) & 0xFF)
        return 1;
    iTimer = (int)(self->m_flTimeEnd - (xreal)flTime);
    if (iTimer <= 0) {
        iTimer = 0;
        self->m_bPanicColorChange = TRUE;
    } else
        for (i = 0; i < 5; i++)
            if (iTimer <= flashes[i].seconds) {
                if (flTime > self->m_flNextFlash) {
                    self->m_flNextFlash = flTime + flashes[i].interval;
                    self->m_bPanicColorChange = 1 - self->m_bPanicColorChange;
                }
                break;
            }
    if (self->m_bPanicColorChange) {
        r = 170;
        g = b = 16;
    } else
        r = g = b = MIN_ALPHA;
    rc = CHud_GetSpriteRect(&gHUD, gHUD.m_HUD_number_0);
    x = (544 - 4 * SpriteWidth(rc)) / 2 + 24;
    y = 425 - gHUD.m_iFontHeight / 2 - gHUD.m_iFontHeight;
    gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, self->m_HUD_timer), r, g, b);
    rc = CHud_GetSpriteRect(&gHUD, self->m_HUD_timer);
    gEngfuncs.pfnSPR_DrawAdditive(0, x - SpriteWidth(rc) + SAFE_X, y + SAFE_Y, rc);
    x = CHud_DrawHudNumber(&gHUD, x, y, DHN_2DIGITS | DHN_DRAWZERO, iTimer / 60, r, g, b);
    CHud_DrawHudString(":", x + SAFE_X, y - 8, r, g, b);
    CHud_DrawHudNumber(&gHUD, x + 5, y, DHN_LEADINGZERO | DHN_2DIGITS | DHN_DRAWZERO, iTimer % 60, r, g, b);
    return 1;
}

/* ---- progress bar: planting and defusing the bomb ---- */
/* 1D50F0: CHudProgressBar_MsgFunc_BarTime */
int CHudProgressBar_MsgFunc_BarTime(CHudProgressBar *self, int iSize, void *pbuf)
{
    int duration;

    BEGIN_READ(pbuf, iSize);
    duration = READ_SHORT();
    self->m_flDuration = duration ? duration : -1;       /* 0: stop */
    return 1;
}

/* 1D4E90: MsgFunc_BarTime */
int MsgFunc_BarTime(const char *pszName, int iSize, void *pbuf) { return CHudProgressBar_MsgFunc_BarTime(gHudProgressBar, iSize, pbuf); }

/* 1D4EB0: CHudProgressBar_Init */
int CHudProgressBar_Init(CHudProgressBar *self)
{
    HOOK_MESSAGE(BarTime);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    V_CHudBase_Reset(self);
    return 1;
}

/* 1D4F30: CHudProgressBar_Reset */
void CHudProgressBar_Reset(CHudProgressBar *self)
{
    self->m_iFlags |= HUD_ACTIVE;
    self->m_flEndTime = 0;
    self->m_flDuration = 0;
    self->m_iWidth = 272;
    self->m_iHeight = 10;
    self->m_iLeft = 136;
    self->m_iTop = 268;
    self->m_iRight = 407;
    self->m_iBottom = 277;
}

/* 1D4F70: CHudProgressBar_Draw */
int CHudProgressBar_Draw(CHudProgressBar *self, float flTime)
{
    int width;

    if (self->m_flDuration != 0) {
        self->m_flStartTime = flTime;
        self->m_flEndTime = flTime + self->m_flDuration;
        self->m_flDuration = 0;
    }
    if (flTime > self->m_flEndTime || flTime < self->m_flStartTime)
        return 1;
    gEngfuncs.pfnFillRGBA(self->m_iLeft + SAFE_X, self->m_iTop + SAFE_Y, 1, self->m_iHeight, 255, 255, 255, 80);     /* the frame */
    gEngfuncs.pfnFillRGBA(self->m_iRight + SAFE_X, self->m_iTop + SAFE_Y, 1, self->m_iHeight, 255, 255, 255, 80);
    gEngfuncs.pfnFillRGBA(self->m_iLeft + SAFE_X + 1, self->m_iTop + SAFE_Y, self->m_iWidth - 2, 1, 255, 255, 255, 80);
    gEngfuncs.pfnFillRGBA(self->m_iLeft + SAFE_X + 1, self->m_iBottom + SAFE_Y, self->m_iWidth - 2, 1, 255, 255, 255, 80);
    width = (int)(((xreal)flTime - self->m_flStartTime) * (self->m_iWidth - 4) / ((xreal)self->m_flEndTime - self->m_flStartTime));
    if (width > self->m_iWidth - 4)
        width = self->m_iWidth - 4;
    gEngfuncs.pfnFillRGBA(self->m_iLeft + SAFE_X + 2, self->m_iTop + SAFE_Y + 2, width, self->m_iHeight - 4, 255, 255, 255, 160);
    return 1;
}

/* ---- ammunition of the second kind ---- */
/* 1D61E0: CHudAmmoSecondary_MsgFunc_SecAmmoVal */
int CHudAmmoSecondary_MsgFunc_SecAmmoVal(CHudAmmoSecondary *self, int iSize, void *pbuf)
{
    int index, amount, count = 0, i;

    BEGIN_READ(pbuf, iSize);
    index = READ_BYTE();
    if (index < 0 || index >= 4)
        return 1;
    amount = READ_BYTE();
    self->m_iAmmoAmounts[index] = amount;
    self->m_iFlags |= HUD_ACTIVE;
    for (i = 0; i < 4; i++)                      /* check to see if there is anything left to draw */
        count += self->m_iAmmoAmounts[i] < 0 ? 0 : self->m_iAmmoAmounts[i];
    if (count == 0) {                            /* the ammo fields are all empty, so turn off this hud area */
        self->m_iFlags &= ~HUD_ACTIVE;
        return 1;
    }
    self->m_fFade = 200;                         /* make the icons light up */
    return 1;
}

/* 1D5ED0: MsgFunc_SecAmmoVal */
int MsgFunc_SecAmmoVal(const char *pszName, int iSize, void *pbuf) { return CHudAmmoSecondary_MsgFunc_SecAmmoVal(gHudAmmoSecondary, iSize, pbuf); }

/* 1D5EF0: MsgFunc_SecAmmoIcon - sets the ammo icon sprite */
int MsgFunc_SecAmmoIcon(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHudAmmoSecondary->m_HUD_ammoicon = CHud_GetSpriteIndex(&gHUD, READ_STRING());
    return 1;
}

/* 1D5F30: CHudAmmoSecondary_Init */
int CHudAmmoSecondary_Init(CHudAmmoSecondary *self)
{
    int i;

    HOOK_MESSAGE(SecAmmoVal);
    HOOK_MESSAGE(SecAmmoIcon);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    self->m_HUD_ammoicon = 0;
    for (i = 0; i < 4; i++)
        self->m_iAmmoAmounts[i] = -1;
    V_CHudBase_Reset(self);
    return 1;
}

/* 1D5FD0: CHudAmmoSecondary_Reset */
void CHudAmmoSecondary_Reset(CHudAmmoSecondary *self) { self->m_fFade = 0; }

/* 1D5FE0: CHudAmmoSecondary_Draw */
int CHudAmmoSecondary_Draw(CHudAmmoSecondary *self, float flTime)
{
    const wrect_t *rc;
    int a, r, x, y, i, AmmoWidth;

    if (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL))
        return 1;
    /* draw secondary ammo icons above normal ammo readout */
    a = (int)(self->m_fFade < 100 ? 100 : self->m_fFade);
    if (self->m_fFade > 0)
        self->m_fFade -= gHUD.m_flTimeDelta * 20;        /* slowly lower alpha to fade out icons */
    r = (int)((xreal)a * 0.00392156886f * 255);
    rc = CHud_GetSpriteRect(&gHUD, gHUD.m_HUD_number_0);
    AmmoWidth = SpriteWidth(rc);
    y = 408 - gHUD.m_iFontHeight * 4;            /* this is one font height higher than the weapon ammo values */
    x = 544 - AmmoWidth;
    if (self->m_HUD_ammoicon) {
        /* draw the ammo icon */
        rc = CHud_GetSpriteRect(&gHUD, self->m_HUD_ammoicon);
        x -= SpriteWidth(rc);
        y += SpriteHeight(rc);
        gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, self->m_HUD_ammoicon), r, r, r);
        gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, CHud_GetSpriteRect(&gHUD, self->m_HUD_ammoicon));
    } else {                                     /* move the cursor by the '0' char instead, since we don't have an icon to work with */
        x -= AmmoWidth;
        y += SpriteHeight(rc);
    }
    for (i = 3; i >= 0; i--) {                   /* draw the ammo counts, in reverse order, from right to left */
        int amount = self->m_iAmmoAmounts[i];

        if (amount < 0)
            continue;                            /* negative ammo amounts imply that they shouldn't be drawn */
        x -= AmmoWidth / 2;                      /* half a char gap between the ammo number and the previous pic */
        x -= (amount < 10 ? 1 : amount < 100 ? 2 : 3) * AmmoWidth;   /* draw the number, right-aligned */
        CHud_DrawHudNumber(&gHUD, x, y, DHN_DRAWZERO, amount, r, r, r);
        if (i != 0) {
            /* draw the divider bar */
            x -= AmmoWidth / 2;
            gEngfuncs.pfnFillRGBA(x + SAFE_X, y + SAFE_Y, AmmoWidth / 10, gHUD.m_iFontHeight, r, r, r, a);
        }
    }
    return 1;
}

/* ---- armour ---- */
/* 1D63F0: CHudBattery_MsgFunc_Battery */
int CHudBattery_MsgFunc_Battery(CHudBattery *self, int iSize, void *pbuf)
{
    int x;

    self->m_iFlags |= HUD_ACTIVE;
    BEGIN_READ(pbuf, iSize);
    x = READ_SHORT();
    if (x != self->m_iBat) {
        self->m_fFade = FADE_TIME;
        self->m_iBat = x;
        if (x <= 0)
            self->m_enArmorType = 0;
    }
    return 1;
}

/* 1D62B0: MsgFunc_Battery */
int MsgFunc_Battery(const char *pszName, int iSize, void *pbuf) { return CHudBattery_MsgFunc_Battery(gHudBattery, iSize, pbuf); }

/* 1D62D0: MsgFunc_ArmorType */
int MsgFunc_ArmorType(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHudBattery->m_enArmorType = READ_BYTE();
    return 1;
}

/* 1D6320: CHudBattery_Init */
int CHudBattery_Init(CHudBattery *self)
{
    self->m_iBat = 0;
    self->m_fFade = 0;
    self->m_iFlags = 0;
    self->m_enArmorType = 0;
    HOOK_MESSAGE(Battery);
    HOOK_MESSAGE(ArmorType);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    return 1;
}

/* 1D63A0: CHudBattery_VidInit */
int CHudBattery_VidInit(CHudBattery *self)
{
    self->m_hEmpty = CHud_GetSpriteIndex(&gHUD, "suit_empty");
    self->m_hFull = CHud_GetSpriteIndex(&gHUD, "suit_full");
    self->m_hEmptyVestHelm = CHud_GetSpriteIndex(&gHUD, "suithelmet_empty");
    self->m_hFullVestHelm = CHud_GetSpriteIndex(&gHUD, "suithelmet_full");
    self->m_fFade = 0;
    return 1;
}

/* 1D6470: CHudBattery_Draw */
int CHudBattery_Draw(CHudBattery *self, float flTime)
{
    int empty, full, r, y, iOffset;
    const wrect_t *prc;
    wrect_t rc;

    if ((gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH) || g_iUser1)
        return 1;
    if (self->m_enArmorType == 1) {
        empty = self->m_hEmptyVestHelm;
        full = self->m_hFullVestHelm;
    } else {
        empty = self->m_hEmpty;
        full = self->m_hFull;
    }
    prc = CHud_GetSpriteRect(&gHUD, full);
    rc = *prc;
    rc.top = (int)(SpriteHeight(prc) * ((100 - (self->m_iBat > 100 ? 100 : self->m_iBat)) * 0.01) + rc.top);     /* battery can go from 0 to 100 so * 0.01 goes from 0 to 1 */
    if (!(gHUD.m_iWeaponBits & (1u << WEAPON_SUIT)))
        return 1;
    if (self->m_fFade > FADE_TIME)               /* has health changed? flash the health number */
        self->m_fFade = FADE_TIME;
    r = (int)((xreal)FadeAlpha(&self->m_fFade) * 0.00392156886f * 255);
    prc = CHud_GetSpriteRect(&gHUD, empty);
    iOffset = SpriteHeight(prc) / 6;
    y = 429 - gHUD.m_iFontHeight / 2 - gHUD.m_iFontHeight;
    gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, empty), r, r, r);
    gEngfuncs.pfnSPR_DrawAdditive(0, 132 + SAFE_X, y - iOffset + SAFE_Y, CHud_GetSpriteRect(&gHUD, empty));
    if (rc.bottom > rc.top) {
        gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, full), r, r, r);
        gEngfuncs.pfnSPR_DrawAdditive(0, 132 + SAFE_X, y - iOffset + (rc.top - CHud_GetSpriteRect(&gHUD, full)->top) + SAFE_Y, &rc);
    }
    prc = CHud_GetSpriteRect(&gHUD, empty);
    CHud_DrawHudNumber(&gHUD, 132 + SpriteWidth(prc), y - 4, DHN_3DIGITS | DHN_DRAWZERO, self->m_iBat, r, r, r);
    return 1;
}

/* ---- geiger counter ---- */
/* 1D7290: MsgFunc_Geiger */
int MsgFunc_Geiger(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHudGeiger->m_iGeigerRange = READ_BYTE() << 2;       /* update geiger data */
    gHudGeiger->m_iFlags |= HUD_ACTIVE;
    return 1;
}

/* 1D72E0: CHudGeiger_Init */
int CHudGeiger_Init(CHudGeiger *self)
{
    HOOK_MESSAGE(Geiger);
    self->m_iGeigerRange = 0;
    self->m_iFlags = 0;
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    return 1;
}

/* 1D7350: CHudGeiger_Draw - it clicks the more the nearer the radiation is */
int CHudGeiger_Draw(CHudGeiger *self, float flTime)
{
    static const struct { int range, pct; float vol; int sounds; } levels[] = {
        { 800, 0, 0, 0 }, { 600, 2, 0.4f, 2 }, { 500, 4, 0.5f, 2 }, { 400, 8, 0.6f, 3 }, { 300, 8, 0.7f, 3 }, { 200, 28, 0.78f, 3 }, { 150, 40, 0.8f, 3 },
        { 100, 60, 0.85f, 3 }, { 75, 80, 0.9f, 3 }, { 50, 90, 0.95f, 2 }, { 0, 95, 1.0f, 2 }
    };
    float flvol;
    int i;

    if (self->m_iGeigerRange >= 1000 || self->m_iGeigerRange <= 0)
        return 1;
    for (i = 0; self->m_iGeigerRange <= levels[i].range; i++) ;      /* piecewise linear is better than continuous formula for this */
    flvol = (rand() & 127) * (xreal)levels[i].vol * 0.00392156886f + 0.25;       /* UTIL_RandomFloat(0.25, 0.5) */
    if ((rand() & 127) < levels[i].pct || (rand() & 127) < levels[i].pct) {
        char sz[256];
        int j = rand() & 1;

        if (levels[i].sounds > 2)
            j += rand() & 1;
        sprintf(sz, "player/geiger%d.wav", j + 1);
        gEngfuncs.pfnPlaySoundByName(sz, flvol);
    }
    return 1;
}

/* ---- status icons ---- */
/* 1D7720: CHudStatusIcons_MsgFunc_StatusIcon */
int CHudStatusIcons_MsgFunc_StatusIcon(CHudStatusIcons *self, int iSize, void *pbuf)
{
    int ShouldEnable;
    const char *pszIconName;

    BEGIN_READ(pbuf, iSize);
    ShouldEnable = READ_BYTE();                  /* 0: off, 1: on, 2: flashing */
    pszIconName = READ_STRING();
    if (ShouldEnable) {
        int r = READ_BYTE(), g = READ_BYTE(), b = READ_BYTE();

        CHudStatusIcons_EnableIcon(self, pszIconName, r, g, b, ShouldEnable == 2);
        self->m_iFlags |= HUD_ACTIVE;
        if (FStrEq(pszIconName, "defuser"))
            gHUD.m_x1BC4 = TRUE;                 /* has a defuse kit */
    } else {
        CHudStatusIcons_DisableIcon(self, pszIconName);
        if (FStrEq(pszIconName, "defuser"))
            gHUD.m_x1BC4 = FALSE;
    }
    return 1;
}

/* 1D7540: MsgFunc_StatusIcon */
int MsgFunc_StatusIcon(const char *pszName, int iSize, void *pbuf) { return CHudStatusIcons_MsgFunc_StatusIcon(gHudStatusIcons, iSize, pbuf); }

/* 1D7560: CHudStatusIcons_Init */
int CHudStatusIcons_Init(CHudStatusIcons *self)
{
    HOOK_MESSAGE(StatusIcon);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    V_CHudBase_Reset(self);
    return 1;
}

/* 1D75E0: CHudStatusIcons_VidInit */
int CHudStatusIcons_VidInit(CHudStatusIcons *self)
{
    const wrect_t *rc = CHud_GetSpriteRect(&gHUD, CHud_GetSpriteIndex(&gHUD, "cross"));

    self->m_iIconWidth = SpriteWidth(rc);
    return 1;
}

/* 1D7610: CHudStatusIcons_Reset */
void CHudStatusIcons_Reset(CHudStatusIcons *self)
{
    memset(self->m_IconList, 0, sizeof(self->m_IconList));
    self->m_iFlags &= ~HUD_ACTIVE;
    self->m_iFlashOn = 1;
    self->m_flNextFlash = 0;
}

/* 1D7640: CHudStatusIcons_Draw - Draw status icons along the left-hand side of the screen, from the middle up */
int CHudStatusIcons_Draw(CHudStatusIcons *self, float flTime)
{
    int i, x, y;

    if (gEngfuncs.IsSpectateOnly())
        return 1;
    x = self->m_iIconWidth / 2 + 24;
    y = 221;
    for (i = 0; i < 4; i++) {
        icon_sprite_t *icon = &self->m_IconList[i];

        if (flTime > self->m_flNextFlash) {
            self->m_iFlashOn = 1 - self->m_iFlashOn;
            self->m_flNextFlash = flTime + 0.1;
        }
        if (!icon->spr)
            continue;
        y -= SpriteHeight(&icon->rc) + 5;
        if (!self->m_iFlashOn && icon->flash)
            gEngfuncs.pfnSPR_Set(icon->spr, 250, 0, 0);
        else
            gEngfuncs.pfnSPR_Set(icon->spr, icon->r, icon->g, icon->b);
        gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, &icon->rc);
    }
    return 1;
}

/* 1D7850: CHudStatusIcons_EnableIcon - add the icon to the icon list, and set its drawing color */
void CHudStatusIcons_EnableIcon(CHudStatusIcons *self, const char *pszIconName, byte red, byte green, byte blue, byte flash)
{
    icon_sprite_t *icon;
    int i, spr;

    if (stricmp(pszIconName, "buyzone") == 0)
        g_bInBuyZone = TRUE;
    for (i = 0; i < 4; i++)                      /* check to see if the sprite is in the current list */
        if (stricmp(self->m_IconList[i].szSpriteName, pszIconName) == 0)
            break;
    if (i == 4)                                  /* icon not in list, so find an empty slot to add to */
        for (i = 0; i < 4; i++)
            if (self->m_IconList[i].spr == 0)
                break;
    if (i == 4)                                  /* if we've run out of space in the list, overwrite the first icon */
        i = 0;
    /* Load the sprite and add it to the list; the sprite must be listed in hud.txt */
    for (spr = 0; spr < gHUD.m_iSpriteCount; spr++)
        if (strncmp(pszIconName, gHUD.m_rgszSpriteNames + spr * MAX_SPRITE_NAME_LENGTH, MAX_SPRITE_NAME_LENGTH) == 0)
            break;
    if (spr >= gHUD.m_iSpriteCount)
        spr = -1;
    icon = &self->m_IconList[i];
    icon->spr = CHud_GetSprite(&gHUD, spr);
    icon->rc = *CHud_GetSpriteRect(&gHUD, spr);
    icon->r = red;
    icon->g = green;
    icon->b = blue;
    icon->flash = flash;
    strcpy_(icon->szSpriteName, pszIconName);
    if (strstr(icon->szSpriteName, "grenade")) { /* Hack: Play Timer sound when a grenade icon is played (in 0.8 seconds) */
        cl_entity_t *pthisplayer = gEngfuncs.GetLocalPlayer();

        gEngfuncs.pEventAPI->EV_PlaySound(pthisplayer->index, pthisplayer->origin, 6, "weapons/timer.wav", 1.0f, 0.8f, 0, 100);
    }
}

/* 1D79B0: CHudStatusIcons_DisableIcon */
void CHudStatusIcons_DisableIcon(CHudStatusIcons *self, const char *pszIconName)
{
    int i;

    for (i = 0; i < 4; i++)                      /* find the sprite is in the current list */
        if (stricmp(self->m_IconList[i].szSpriteName, pszIconName) == 0) {
            if (stricmp(pszIconName, "buyzone") == 0)
                g_bInBuyZone = FALSE;
            memset(&self->m_IconList[i], 0, sizeof(icon_sprite_t));      /* clear the item from the list */
            return;
        }
}

/* ---- flashlight ---- */
/* 1D8BE0: CHudFlashlight_Init */
int CHudFlashlight_Init(CHudFlashlight *self)
{
    self->m_fFade = 0;
    self->m_fOn = 0;
    self->m_iFlags |= HUD_ACTIVE;
    return 1;
}

/* 1D8C00: CHudFlashlight_Reset */
void CHudFlashlight_Reset(CHudFlashlight *self)
{
    self->m_fFade = 0;
    self->m_fOn = 0;
}

/* 1D8C10: CHudFlashlight_Draw */
int CHudFlashlight_Draw(CHudFlashlight *self, float flTime)
{
    int r, g, b, x, y, iOffset;

    if ((gHUD.m_iHideHUDDisplay & (HIDEHUD_FLASHLIGHT | HIDEHUD_ALL)) || !(gHUD.m_iWeaponBits & (1u << WEAPON_SUIT)) || g_iUser1)
        return 1;
    if (self->m_flBat < 0.20) {
        r = 170;
        g = b = 16;
    } else
        r = g = b = 255;
    ScaleColors(&r, &g, &b, self->m_fOn ? 225 : MIN_ALPHA);
    y = (self->m_prc1->bottom - self->m_prc2->top) / 2;
    x = 544 - self->m_iWidth / 2 - self->m_iWidth;
    gEngfuncs.pfnSPR_Set(self->m_hSprite1, r, g, b);     /* draw the flashlight casing */
    gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, self->m_prc1);
    if (self->m_fOn) {                           /* draw the flashlight beam */
        x = 544 - self->m_iWidth / 2;
        gEngfuncs.pfnSPR_Set(self->m_hBeam, r, g, b);
        gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, self->m_prcBeam);
    }
    x = 544 - self->m_iWidth / 2 - self->m_iWidth;       /* draw the flashlight energy level */
    iOffset = (int)((1.0 - (xreal)self->m_flBat) * self->m_iWidth);
    if (iOffset < self->m_iWidth) {
        wrect_t rc = *self->m_prc2;

        rc.left += iOffset;
        gEngfuncs.pfnSPR_Set(self->m_hSprite2, r, g, b);
        gEngfuncs.pfnSPR_DrawAdditive(0, x + iOffset + SAFE_X, y + SAFE_Y, &rc);
    }
    return 1;
}
