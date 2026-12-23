/* ammo_c2.c - the ammunition and weapon selection of the HUD, the crosshair (hlsdk cl_dll/ammo.cpp).  The selection by the slot keys
 * and the message WeaponList are in ammo_w7.c. */
#include "hud_c2.h"
#include "qgl_c2.h"
typedef enum { ACCURACY_AIR = 1, ACCURACY_SPEED = 2, ACCURACY_DUCK = 4, ACCURACY_MULTIPLY_BY_14 = 8, ACCURACY_MULTIPLY_BY_14_2 = 16 } accuracy_t;
enum { WEAPON_P228_ = 1, WEAPON_SCOUT_ = 3, WEAPON_SG550_ = 13, WEAPON_AWP_ = 18, WEAPON_G3SG1_ = 24 };
#define IN_ATTACK_ 1
#define HUD_VISIBLE_WIDTH 544
GLOBAL(int, giBucketHeight);                 /* 548724 */
GLOBAL(int, ghsprBuckets);                   /* 548728: sprite for top row of weapons menu */
GLOBAL(int, giBucketWidth);                  /* 54872C */
GLOBAL(int, giABWidth);                      /* 548734: ammo bar width and height */
GLOBAL(int, giABHeight);                     /* 545B00 */
GLOBAL(WEAPON *, gpLastSel_);                /* 54871C: last weapon menu selection */
GLOBAL(int, HISTORY_DRAW_TIME);              /* 380DA0 */
GLOBAL(int, g_iShotsFired);                  /* 548720 */
GLOBAL(int, g_weaponselect);
GLOBAL(float, g_flWeaponSelectTime);         /* 552C7C: how long the selection stays (hud_cyclerestart) */
GLOBAL(float, g_flLastDrawTime);             /* 5BDAA0 */
GLOBAL(float, g_flLastGrenadeTime);          /* 5BDAA4: when the grenades were cycled last */
GLOBAL(char, g_iWeaponFlags);                /* 552C84: the state of the weapon (silencer, burst mode) for its accuracy */
GLOBAL(int, g_iPlayerFlags); GLOBAL(float, g_flPlayerSpeed); GLOBAL(cvar_t *, cl_dynamiccrosshair);
GLOBAL(byte, g_bClientHasShield);
GLOBAL(int, g_iScopeTexture);                /* 3A51EC: -1 until it is loaded */
GLOBAL(int, g_iZoomTexture);                 /* 3A51E8 */
GLOBAL(int, g_iWhiteTexture);                /* 37A5B4 */
void CHudMenu_SelectMenuItem(void *menu, int menu_item);
void CHudAmmo_SlotInput(int iSlot); void CHudAmmo_SlotInputPos(int iSlot, int iPos); void CHudAmmo_NextWeapon(CHudAmmo *self); void CHudCrosshair_NextColor(void *self);
int CHudAmmo_MsgFunc_WeaponList(const char *pszName, int iSize, void *pbuf);
void HistoryResource_AddToHistory(HistoryResource *self, int iType, int iId, int iCount); void HistoryResource_AddItemToHistory(HistoryResource *self, int iType, const char *szName, int iCount); int HistoryResource_DrawAmmoHistory(HistoryResource *self, float flTime);
void CHudAmmo_NextGrenade(CHudAmmo *self); void CHudAmmo_UserCmd_NextWeapon(CHudAmmo *self); void CHudAmmo_UserCmd_PrevWeapon(CHudAmmo *self);
int CHudAmmo_MsgFunc_CurWeapon(CHudAmmo *self, int iSize, void *pbuf); int CHudAmmo_MsgFunc_AmmoX(int iSize, void *pbuf); int CHudAmmo_MsgFunc_AmmoPickup(int iSize, void *pbuf); int CHudAmmo_MsgFunc_WeapPickup(int iSize, void *pbuf);
int CHudAmmo_MsgFunc_HideWeapon(CHudAmmo *self, int iSize, void *pbuf); int CHudAmmo_MsgFunc_Crosshair(CHudAmmo *self, int iSize, void *pbuf);
int CHudAmmo_DrawWList(CHudAmmo *self); int CHudAmmo_DrawCrosshair(CHudAmmo *self, int weaponid);
int GetWeaponAccuracyFlags(int weaponid); int GetWeaponAccuracySpeed(int weaponid);
void DrawShadowedBar(int image, int x, int y, int w, int h, int r, int g, int b, int a);
void Draw_FillImage(int image, int x, int y, int w, int h, int r, int g, int b, int a);
static inline int abs_(int x) { return x < 0 ? -x : x; }
int GL_LoadPicture(int type, const char *name, int flags); void Draw_TexturedQuad(float x, float y, float w, float h, float s1, float t1, float s2, float t2);
void SPR_SetRGBA(int hspr, int r, int g, int b, int a);
void WeaponsResource_LoadWeaponSprites(WEAPON *pWeapon);

/* 1AAAB0: WeaponsResource_LoadAllWeaponSprites */
void WeaponsResource_LoadAllWeaponSprites(WEAPON *weapons)
{
    int i;
    for (i = 0; i < MAX_WEAPONS; i++)
        if (weapons[i].iId)
            WeaponsResource_LoadWeaponSprites(&weapons[i]);
}

/* 1AAAE0: WeaponsResource_HasAmmo */
int WeaponsResource_HasAmmo(void *self, WEAPON *p) { return p ? WEAPON_HasAmmo(p) : FALSE; }

/* one line of a weapon's sprite list */
static inline int LoadListedSprite(client_sprite_t *pList, const char *psz, int iCount, int iRes, int *phSprite, wrect_t *prc)
{
    char sz[128];
    client_sprite_t *p = GetSpriteList(pList, psz, iCount, iRes);
    if (!p) return FALSE;
    sprintf(sz, "sprites/%s.spr", p->szSprite);
    *phSprite = gEngfuncs.pfnSPR_Load(sz);
    *prc = p->rc;
    return TRUE;
}
static inline void WidenHistoryGap(const WEAPON *pWeapon)
{
    int height = pWeapon->rcActive.bottom - pWeapon->rcActive.top;
    if (gHR.iHistoryGap <= height) gHR.iHistoryGap = height;
}

/* 1AAB50: WeaponsResource_LoadWeaponSprites */
void WeaponsResource_LoadWeaponSprites(WEAPON *pWeapon)
{
    int i, iRes = g_iScreenWidth;
    char sz[128];
    client_sprite_t *pList;
    if (!pWeapon)
        return;
    memset(&pWeapon->rcActive, 0, sizeof(wrect_t));
    memset(&pWeapon->rcInactive, 0, sizeof(wrect_t));
    memset(&pWeapon->rcAmmo, 0, sizeof(wrect_t));
    memset(&pWeapon->rcAmmo2, 0, sizeof(wrect_t));
    pWeapon->hInactive = 0;
    pWeapon->hActive = 0;
    pWeapon->hAmmo = 0;
    pWeapon->hAmmo2 = 0;

    sprintf(sz, "sprites/%s.txt", pWeapon->szName);
    pList = gEngfuncs.pfnSPR_GetList(sz, &i);
    if (!pList)
        return;
    if (!LoadListedSprite(pList, "crosshair", i, iRes, &pWeapon->hCrosshair, &pWeapon->rcCrosshair))
        pWeapon->hCrosshair = 0;
    if (!LoadListedSprite(pList, "autoaim", i, iRes, &pWeapon->hAutoaim, &pWeapon->rcAutoaim))
        pWeapon->hAutoaim = 0;
    if (!LoadListedSprite(pList, "zoom", i, iRes, &pWeapon->hZoomedCrosshair, &pWeapon->rcZoomedCrosshair)) {
        pWeapon->hZoomedCrosshair = pWeapon->hCrosshair;     /* default to non-zoomed crosshair */
        pWeapon->rcZoomedCrosshair = pWeapon->rcCrosshair;
    }
    if (!LoadListedSprite(pList, "zoom_autoaim", i, iRes, &pWeapon->hZoomedAutoaim, &pWeapon->rcZoomedAutoaim)) {
        pWeapon->hZoomedAutoaim = pWeapon->hZoomedCrosshair; /* default to zoomed crosshair */
        pWeapon->rcZoomedAutoaim = pWeapon->rcZoomedCrosshair;
    }
    if (LoadListedSprite(pList, "weapon", i, iRes, &pWeapon->hInactive, &pWeapon->rcInactive))
        WidenHistoryGap(pWeapon);
    else
        pWeapon->hInactive = 0;
    if (!LoadListedSprite(pList, "weapon_s", i, iRes, &pWeapon->hActive, &pWeapon->rcActive))
        pWeapon->hActive = 0;
    if (LoadListedSprite(pList, "ammo", i, iRes, &pWeapon->hAmmo, &pWeapon->rcAmmo))
        WidenHistoryGap(pWeapon);
    else
        pWeapon->hAmmo = 0;
    if (LoadListedSprite(pList, "ammo2", i, iRes, &pWeapon->hAmmo2, &pWeapon->rcAmmo2))
        WidenHistoryGap(pWeapon);
    else
        pWeapon->hAmmo2 = 0;
}

/* 1AB070: WeaponsResource_GetFirstPos - returns the first weapon for a given slot */
WEAPON *WeaponsResource_GetFirstPos(void *self, int iSlot)
{
    int i;
    for (i = 0; i < MAX_WEAPON_POSITIONS; i++)
        if (g_rgWeaponSlots[iSlot][i])
            return g_rgWeaponSlots[iSlot][i];
    return NULL;
}

/* 1AB0B0: WeaponsResource_GetNextActivePos */
WEAPON *WeaponsResource_GetNextActivePos(int iSlot, int iSlotPos)
{
    while (iSlotPos < MAX_WEAPON_POSITIONS && iSlot < MAX_WEAPON_SLOTS) {
        WEAPON *p = g_rgWeaponSlots[iSlot][iSlotPos + 1];
        if (p) return p;
        iSlotPos++;                          /* the weapon there was dropped: try the next one */
    }
    return NULL;
}

/* the messages. */
/* 1AB0E0: MsgFunc_CurWeapon */
int MsgFunc_CurWeapon(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_CurWeapon(&gHUD.m_Ammo, iSize, pbuf); }

/* 1AB100: MsgFunc_WeaponList */
int MsgFunc_WeaponList(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_WeaponList(pszName, iSize, pbuf); }

/* 1AB110: MsgFunc_AmmoX */
int MsgFunc_AmmoX(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_AmmoX(iSize, pbuf); }

/* 1AB120: MsgFunc_AmmoPickup */
int MsgFunc_AmmoPickup(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_AmmoPickup(iSize, pbuf); }

/* 1AB130: MsgFunc_WeapPickup */
int MsgFunc_WeapPickup(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_WeapPickup(iSize, pbuf); }

/* 1AB140: MsgFunc_HideWeapon */
int MsgFunc_HideWeapon(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_HideWeapon(&gHUD.m_Ammo, iSize, pbuf); }

/* 1AB160: MsgFunc_ItemPickup */
int MsgFunc_ItemPickup(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    HistoryResource_AddItemToHistory(&gHR, HISTSLOT_ITEM, READ_STRING(), 0);         /* add the weapon to the history */
    return 1;
}

/* 1AB1B0: MsgFunc_Crosshair */
int MsgFunc_Crosshair(const char *pszName, int iSize, void *pbuf) { return CHudAmmo_MsgFunc_Crosshair(&gHUD.m_Ammo, iSize, pbuf); }

/* the commands of the slot keys: "slot10" down to "slot7" serve menus only. */
/* 1AB1D0: Slot1_f */
void Slot1_f(void) { CHudAmmo_SlotInput(0); }
/* 1AB1E0: Slot2_f */
void Slot2_f(void) { CHudAmmo_SlotInput(1); }
/* 1AB1F0: Slot3_f */
void Slot3_f(void) { CHudAmmo_SlotInput(2); }
/* 1AB200: Slot4_f */
void Slot4_f(void) { CHudAmmo_SlotInput(3); }
/* 1AB210: Slot5_f */
void Slot5_f(void) { CHudAmmo_SlotInput(4); }
/* 1AB220: Slot6_f */
void Slot6_f(void) { CHudAmmo_SlotInput(5); }
static inline void MenuSlotInput(int iSlot)
{
    if (gViewPort && gViewPort->m_pCurrentMenu && V_CMenuPanel_SlotInput(gViewPort->m_pCurrentMenu, iSlot))
        return;
    if (gHUD.m_fMenuDisplayed)
        CHudMenu_SelectMenuItem(&gHUD.m_Menu, iSlot + 1);
}
/* 1AB230: Slot7_f */
void Slot7_f(void) { MenuSlotInput(6); }
/* 1AB270: Slot8_f */
void Slot8_f(void) { MenuSlotInput(7); }
/* 1AB2B0: Slot9_f */
void Slot9_f(void) { MenuSlotInput(8); }
/* 1AB2F0: Slot10_f */
void Slot10_f(void) { MenuSlotInput(9); }

/* 1AB330: CancelSelect_f */
void CancelSelect_f(void)
{
    if (gpActiveSel) {
        gpLastSel_ = gpActiveSel;
        gpActiveSel = NULL;
        gEngfuncs.pfnPlaySoundByName("common/wpn_hudoff.wav", 1);
    } else
        gEngfuncs.pfnClientCmd("escape");
}

/* 1AB370: NextWeapon_f */
void NextWeapon_f(void) { CHudAmmo_UserCmd_NextWeapon(&gHUD.m_Ammo); }

/* 1AB380: PrevWeapon_f */
void PrevWeapon_f(void) { CHudAmmo_UserCmd_PrevWeapon(&gHUD.m_Ammo); }

/* 1AB390: AdjustCrosshair_f */
void AdjustCrosshair_f(void) { CHudCrosshair_NextColor(&gHUD.m_Ammo); }

/* 1AB3A0: CycleWeapon_f */
void CycleWeapon_f(void) { CHudAmmo_NextWeapon(&gHUD.m_Ammo); }

/* 1AB3B0: CycleGrenade_f */
void CycleGrenade_f(void) { CHudAmmo_NextGrenade(&gHUD.m_Ammo); }

static inline void WeaponsResource_Reset(void) { iOldWeaponBits = 0; memset(g_rgWeaponSlots, 0, sizeof(WEAPON *) * (MAX_WEAPON_SLOTS + 1) * (MAX_WEAPON_POSITIONS + 1)); }
static inline void HistoryResource_Reset(void) { memset(gHR.rgAmmoHistory, 0, sizeof(gHR.rgAmmoHistory)); gHR.iCurrentHistorySlot = 0; }

#define HOOK_MESSAGE(x) gEngfuncs.pfnHookUserMsg(#x, MsgFunc_##x)
/* 1AB3C0: CHudAmmo_Init */
int CHudAmmo_Init(CHudAmmo *self)
{
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    HOOK_MESSAGE(CurWeapon);                 /* current weapon and clip */
    HOOK_MESSAGE(WeaponList);                /* new weapon type */
    HOOK_MESSAGE(AmmoPickup);                /* flashes an ammo pickup record */
    HOOK_MESSAGE(WeapPickup);                /* flashes a weapon pickup record */
    HOOK_MESSAGE(ItemPickup);
    HOOK_MESSAGE(HideWeapon);                /* hides the weapon, ammo, and crosshair displays temporarily */
    HOOK_MESSAGE(AmmoX);                     /* update known ammo type's count */
    HOOK_MESSAGE(Crosshair);
    gEngfuncs.pfnAddCommand("slot1", Slot1_f);
    gEngfuncs.pfnAddCommand("slot2", Slot2_f);
    gEngfuncs.pfnAddCommand("slot3", Slot3_f);
    gEngfuncs.pfnAddCommand("slot4", Slot4_f);
    gEngfuncs.pfnAddCommand("slot5", Slot5_f);
    gEngfuncs.pfnAddCommand("slot6", Slot6_f);
    gEngfuncs.pfnAddCommand("slot7", Slot7_f);
    gEngfuncs.pfnAddCommand("slot8", Slot8_f);
    gEngfuncs.pfnAddCommand("slot9", Slot9_f);
    gEngfuncs.pfnAddCommand("slot10", Slot10_f);
    gEngfuncs.pfnAddCommand("cancelselect", CancelSelect_f);
    gEngfuncs.pfnAddCommand("invnext", NextWeapon_f);
    gEngfuncs.pfnAddCommand("invprev", PrevWeapon_f);
    gEngfuncs.pfnAddCommand("cycle_weapon", CycleWeapon_f);
    gEngfuncs.pfnAddCommand("cycle_grenade", CycleGrenade_f);
    gEngfuncs.pfnAddCommand("adjust_crosshair", AdjustCrosshair_f);
    V_CHudBase_Reset(self);

    CVAR_CREATE("hud_drawhistory_time", "5", 0);
    CVAR_CREATE("hud_fastswitch", "1", FCVAR_ARCHIVE);       /* controls whether or not weapons can be selected in one keypress */
    CVAR_CREATE("hud_cyclerestart", "1.0", FCVAR_ARCHIVE);
    CVAR_CREATE("hud_cyclewrap", "0", FCVAR_ARCHIVE);
    CVAR_CREATE("hud_cycleempty", "0", FCVAR_ARCHIVE);
    CVAR_CREATE("cl_observercrosshair", "1", 0);
    CVAR_CREATE("hud_crosshairscale", "3.0", FCVAR_ARCHIVE);

    self->m_iFlags |= HUD_ACTIVE | HUD_INTERMISSION;         /* !!! */
    self->m_bObserverCrosshair = 0;
    self->m_flCrosshairDistance = 0;
    self->m_iAmmoLastCheck = 0;
    self->m_iCrosshairColor = 0;
    self->m_iAlpha = 200;
    self->m_R = 50;
    self->m_G = 250;
    self->m_B = 50;
    memset(rgWeapons, 0, sizeof(WEAPON) * MAX_WEAPONS);
    memset(riAmmo, 0, sizeof(int) * HUD_MAX_AMMO_TYPES);
    WeaponsResource_Reset();
    HistoryResource_Reset();
    return 1;
}

/* 1AB690: CHudAmmo_Reset */
void CHudAmmo_Reset(CHudAmmo *self)
{
    self->m_fFade = 0;
    self->m_iFlags |= HUD_ACTIVE;            /* !!! */
    gpActiveSel = NULL;
    gHUD.m_iHideHUDDisplay = 0;
    WeaponsResource_Reset();
    HistoryResource_Reset();
}

/* 1AB6E0: CHudAmmo_VidInit */
int CHudAmmo_VidInit(CHudAmmo *self)
{
    int i;
    client_sprite_t *pList;
    wrect_t *prc;
    self->m_HUD_bucket0 = CHud_GetSpriteIndex(&gHUD, "bucket1");     /* load sprites for buckets (top row of weapon menu) */
    self->m_HUD_selection = CHud_GetSpriteIndex(&gHUD, "selection");
    ghsprBuckets = CHud_GetSprite(&gHUD, self->m_HUD_bucket0);
    prc = CHud_GetSpriteRect(&gHUD, self->m_HUD_bucket0);
    giBucketWidth = prc->right - prc->left;
    giBucketHeight = prc->bottom - prc->top;
    if (gHR.iHistoryGap <= giBucketHeight) gHR.iHistoryGap = giBucketHeight;

    WeaponsResource_LoadAllWeaponSprites(rgWeapons);         /* if we've already loaded weapons, let's get new sprites */
    giABWidth = 20;
    giABHeight = 4;

    pList = gEngfuncs.pfnSPR_GetList("sprites/observer.txt", &i);
    if (pList && !LoadListedSprite(pList, "crosshair", i, g_iScreenWidth, &self->m_hObserverCrosshair, &self->m_rcObserverCrosshair))
        self->m_hObserverCrosshair = 0;
    return 1;
}

/* 1AB840: CHudAmmo_Think - used for selection of weapon menu item: the weapon slots follow the weapon bits */
void CHudAmmo_Think(CHudAmmo *self)
{
    int i;
    if (gHUD.m_fPlayerDead)
        return;
    if (gHUD.m_iWeaponBits == iOldWeaponBits)
        return;
    iOldWeaponBits = gHUD.m_iWeaponBits;
    for (i = MAX_WEAPONS - 1; i > 0; i--) {
        WEAPON *p = &rgWeapons[i];
        g_rgWeaponSlots[p->iSlot][p->iSlotPos] = gHUD.m_iWeaponBits & 1 << p->iId ? p : NULL;
    }
}

/* 1AB8B0: WeaponsResource_GetAmmoPicFromWeapon - helper function to return a Ammo pointer from id */
int *WeaponsResource_GetAmmoPicFromWeapon(WEAPON *weapons, int iAmmoId, wrect_t *rect)
{
    int i;
    for (i = 0; i < MAX_WEAPONS; i++) {
        if (weapons[i].iAmmoType == iAmmoId) {
            *rect = weapons[i].rcAmmo;
            return &weapons[i].hAmmo;
        }
        if (weapons[i].iAmmo2Type == iAmmoId) {
            *rect = weapons[i].rcAmmo2;
            return &weapons[i].hAmmo2;
        }
    }
    return NULL;
}

/* 1AB930: CHudAmmo_MsgFunc_AmmoX - update the count of a known type of ammo */
int CHudAmmo_MsgFunc_AmmoX(int iSize, void *pbuf)
{
    int iIndex, iCount;
    BEGIN_READ(pbuf, iSize);
    iIndex = READ_BYTE();
    iCount = READ_BYTE();
    riAmmo[iIndex] = abs_(iCount);
    return 1;
}

/* 1AB9B0: CHudAmmo_MsgFunc_AmmoPickup */
int CHudAmmo_MsgFunc_AmmoPickup(int iSize, void *pbuf)
{
    int iIndex, iCount;
    BEGIN_READ(pbuf, iSize);
    iIndex = READ_BYTE();
    iCount = READ_BYTE();
    HistoryResource_AddToHistory(&gHR, HISTSLOT_AMMO, iIndex, abs_(iCount));         /* add ammo to the history */
    return 1;
}

/* 1ABA20: CHudAmmo_MsgFunc_WeapPickup */
int CHudAmmo_MsgFunc_WeapPickup(int iSize, void *pbuf)
{
    int iIndex, slot;
    HIST_ITEM *freeslot;
    BEGIN_READ(pbuf, iSize);
    iIndex = READ_BYTE();
    slot = gHR.iCurrentHistorySlot;          /* add the weapon to the history: HistoryResource::AddToHistory(HISTSLOT_WEAP, iIndex) */
    if ((gHR.iHistoryGap + 5) * slot + gHR.iHistoryGap * 2 + 72 > 308 || slot >= MAX_HISTORY)
        slot = 0;                            /* the pic would have to be drawn too high, so start from the bottom */
    freeslot = &gHR.rgAmmoHistory[slot];
    gHR.iCurrentHistorySlot = slot + 1;
    HISTORY_DRAW_TIME = (int)CVAR_GET_FLOAT_CL("hud_drawhistory_time");
    freeslot->type = HISTSLOT_WEAP;
    freeslot->iId = iIndex;
    freeslot->iCount = 0;
    freeslot->DisplayTime = (xreal)gHUD.m_flTime + HISTORY_DRAW_TIME;
    return 1;
}

/* 1ABAE0: CHudAmmo_MsgFunc_HideWeapon */
int CHudAmmo_MsgFunc_HideWeapon(CHudAmmo *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHUD.m_iHideHUDDisplay = READ_BYTE();
    if (gEngfuncs.IsSpectateOnly())
        return 1;
    if (gHUD.m_iHideHUDDisplay & HIDEHUD_CROSSHAIR || !gHUD.m_iHideHUDDisplay)
        SetCrosshair(0, nullrc, 0, 0, 0);
    else if (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL)) {
        if (self->m_bObserverCrosshair)
            return 1;
        gpActiveSel = NULL;
        SetCrosshair(0, nullrc, 0, 0, 0);
    } else {
        if (self->m_pWeapon && !g_bClientHasShield)
            SetCrosshair(self->m_pWeapon->hCrosshair, self->m_pWeapon->rcCrosshair, 255, 255, 255);
        self->m_bObserverCrosshair = 0;
    }
    return 1;
}

/* 1ABC20: CHudAmmo_MsgFunc_Crosshair - the crosshair of an observer */
int CHudAmmo_MsgFunc_Crosshair(CHudAmmo *self, int iSize, void *pbuf)
{
    int bShow;
    BEGIN_READ(pbuf, iSize);
    bShow = READ_BYTE();
    if (!gEngfuncs.IsSpectateOnly() && CVAR_GET_FLOAT_CL("cl_observercrosshair") != 0) {
        if (bShow)
            SetCrosshair(self->m_hObserverCrosshair, self->m_rcObserverCrosshair, 255, 255, 255);
        else
            SetCrosshair(0, nullrc, 0, 0, 0);
        self->m_bObserverCrosshair = 1;
    }
    return 1;
}

/* 1ABD10: CHudAmmo_MsgFunc_CurWeapon - update hud state with the current weapon and clip count.  Counts are updated with AmmoX.
 * Server assures that the Weapon ammo type and max ammo have been sent. */
int CHudAmmo_MsgFunc_CurWeapon(CHudAmmo *self, int iSize, void *pbuf)
{
    int fOnTarget, iState, iId, iClip;
    WEAPON *pWeapon;
    BEGIN_READ(pbuf, iSize);
    iState = READ_BYTE();
    iId = READ_CHAR();
    iClip = READ_CHAR();
    fOnTarget = iState > 1;                  /* detect if we're also on target */

    if (iId < 1 && !self->m_bObserverCrosshair) {
        SetCrosshair(0, nullrc, 0, 0, 0);
        return 0;
    }
    if (g_iUser1 != OBS_IN_EYE) {
        if (iId == -1 && iClip == -1) {      /* is player dead??? */
            gHUD.m_fPlayerDead = TRUE;
            gpActiveSel = NULL;
            return 1;
        }
        gHUD.m_fPlayerDead = FALSE;
    }
    pWeapon = &rgWeapons[iId];
    if (!pWeapon)
        return 0;
    pWeapon->iClip = iClip < -1 ? abs_(iClip) : iClip;
    if (iState == 0)                         /* we're not the current weapon, so update no more */
        return 1;
    self->m_pWeapon = pWeapon;
    if (gHUD.m_iFOV >= 90)                   /* normal crosshairs are drawn by DrawCrosshair */
        SetCrosshair(0, nullrc, 0, 0, 0);
    else if (fOnTarget && pWeapon->hZoomedAutoaim)
        SetCrosshair(pWeapon->hZoomedAutoaim, pWeapon->rcZoomedAutoaim, 255, 255, 255);
    else
        SetCrosshair(pWeapon->hZoomedCrosshair, pWeapon->rcZoomedCrosshair, 255, 255, 255);
    self->m_fFade = 200.0f;                  /* !!! */
    self->m_iFlags |= HUD_ACTIVE;
    self->m_bObserverCrosshair = 0;
    return 1;
}

static inline int CHudAmmo_IsArmingC4(const WEAPON *p) { return p && p != WEAPON_MENU_EMPTY && !strcmp_(p->szName, "weapon_c4"); }
static inline int CHudAmmo_IsSelectionHidden(void) { return gHUD.m_fPlayerDead || gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL); }

/* 1AC6E0: CHudAmmo_NextGrenade - Xbox: as CHudAmmo_NextWeapon, for the grenades that are left */
void CHudAmmo_NextGrenade(CHudAmmo *self)
{
    int loop, iWrap, pos = 0, slot = 0;
    float flRestart;
    gHUD.m_fMenuDisplayed = 0;
    if (gHUD.m_iKeyBits & IN_ATTACK_ && (CHudAmmo_IsArmingC4(gpActiveSel) || CHudAmmo_IsArmingC4(self->m_pWeapon)))
        return;
    if (CHudAmmo_IsSelectionHidden())
        return;
    if (!gpActiveSel || gpActiveSel == WEAPON_MENU_EMPTY)
        gpActiveSel = self->m_pWeapon;
    flRestart = CVAR_GET_FLOAT_CL("hud_cyclerestart");
    iWrap = CVAR_GET_FLOAT_CL("hud_cyclewrap") != 0;
    if (flRestart > 0 && (xreal)g_flLastGrenadeTime + flRestart >= gpGlobals->time && gpActiveSel && gpActiveSel != WEAPON_MENU_EMPTY) {
        pos = gpActiveSel->iSlotPos + 1;
        slot = gpActiveSel->iSlot;
    }
    g_flLastGrenadeTime = gpGlobals->time;
    for (loop = 0; loop <= iWrap; loop++) {
        for (; slot < MAX_WEAPON_SLOTS; slot++) {
            for (; pos < MAX_WEAPON_POSITIONS; pos++) {
                WEAPON *wsp = g_rgWeaponSlots[slot][pos];
                if (wsp && (!strcmp_(wsp->szName, "weapon_flashbang") || !strcmp_(wsp->szName, "weapon_hegrenade") || !strcmp_(wsp->szName, "weapon_smokegrenade")) &&
                    wsp != self->m_pWeapon && WEAPON_HasAmmo(wsp)) {
                    CHudAmmo_SlotInputPos(slot, pos);
                    return;
                }
            }
            pos = 0;
        }
        slot = 0;
    }
    gpActiveSel = NULL;
}

/* 1AC940: CHudAmmo_UserCmd_NextWeapon - selects the next item in the weapon menu */
void CHudAmmo_UserCmd_NextWeapon(CHudAmmo *self)
{
    int loop, pos = 0, slot = 0;
    if (gHUD.m_iKeyBits & IN_ATTACK_ && CHudAmmo_IsArmingC4(gpActiveSel))
        return;
    if (CHudAmmo_IsSelectionHidden())
        return;
    if (!gpActiveSel || gpActiveSel == WEAPON_MENU_EMPTY)
        gpActiveSel = self->m_pWeapon;
    if (gpActiveSel && gpActiveSel != WEAPON_MENU_EMPTY) {
        pos = gpActiveSel->iSlotPos + 1;
        slot = gpActiveSel->iSlot;
    }
    for (loop = 0; loop <= 1; loop++) {
        for (; slot < MAX_WEAPON_SLOTS; slot++) {
            for (; pos < MAX_WEAPON_POSITIONS; pos++)
                if (g_rgWeaponSlots[slot][pos]) {
                    CHudAmmo_SlotInput(slot);
                    return;
                }
            pos = 0;
        }
        slot = 0;                            /* start looking from the first slot again */
    }
    gpActiveSel = NULL;
}

/* 1ACA10: CHudAmmo_UserCmd_PrevWeapon - selects the previous item in the menu */
void CHudAmmo_UserCmd_PrevWeapon(CHudAmmo *self)
{
    int loop, pos = MAX_WEAPON_POSITIONS - 1, slot = MAX_WEAPON_SLOTS - 1;
    if (CHudAmmo_IsSelectionHidden())
        return;
    if (!gpActiveSel || gpActiveSel == WEAPON_MENU_EMPTY)
        gpActiveSel = self->m_pWeapon;
    if (gpActiveSel && gpActiveSel != WEAPON_MENU_EMPTY) {
        pos = gpActiveSel->iSlotPos - 1;
        slot = gpActiveSel->iSlot;
    }
    for (loop = 0; loop <= 1; loop++) {
        for (; slot >= 0; slot--) {
            for (; pos >= 0; pos--)
                if (g_rgWeaponSlots[slot][pos]) {
                    CHudAmmo_SlotInput(slot);
                    return;
                }
            pos = MAX_WEAPON_POSITIONS - 1;
        }
        slot = MAX_WEAPON_SLOTS - 1;
    }
    gpActiveSel = NULL;
}

/* 1ACAD0: CHudAmmo_HasC4 - Xbox: the bomb is carried, or (bInHand) in the hand */
byte CHudAmmo_HasC4(CHudAmmo *self, byte bInHand)
{
    int slot, pos;
    if (gHUD.m_fPlayerDead)
        return FALSE;
    for (slot = 0; slot < MAX_WEAPON_SLOTS; slot++)
        for (pos = 0; pos < MAX_WEAPON_POSITIONS; pos++) {
            WEAPON *p = g_rgWeaponSlots[slot][pos];
            if (p && !strcmp_(p->szName, "weapon_c4") && (self->m_pWeapon == p || !bInHand))
                return TRUE;
        }
    return FALSE;
}

/* 1ACB50: DrawSniperScope - Xbox: over the whole screen; a small one for the scoped rifles */
void DrawSniperScope(void)
{
    if (g_iScopeTexture == -1)
        g_iScopeTexture = GL_LoadPicture(2, "sprites/ghostring", 0);
    if (g_iZoomTexture == -1)
        g_iZoomTexture = GL_LoadPicture(2, "sprites/crosshairs.spr_0", 0);
    if (gHUD.m_iFOV < 45) {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglBindTexture(GL_TEXTURE_2D, g_iScopeTexture);
        qglColor4f(1, 1, 1, 1);
        Draw_TexturedQuad(0, 0, 640, 480, 0, 0, 1, 1);
    } else if (gHUD.m_iFOV < 90) {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglBindTexture(GL_TEXTURE_2D, g_iZoomTexture);
        qglColor4f(1, 1, 1, 1);
        Draw_TexturedQuad(290, 210, 350, 270, 0, 0, 1, 1);
    }
}

/* the picture of an ammunition type beside its number */
static inline void DrawAmmoIcon(int hspr, wrect_t *prc, int x, int y, int r, int g, int b, int a)
{
    int iOffset = (prc->bottom - prc->top) / 8;
    SPR_SetRGBA(hspr, r, g, b, a);
    gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y - iOffset + SAFE_Y, prc);
}

/* 1ACC70: CHudAmmo_Draw */
int CHudAmmo_Draw(CHudAmmo *self, float flTime)
{
    int a, x, y, r, g, b, AmmoWidth, iIconWidth;
    float flElapsed = flTime - g_flLastDrawTime;
    WEAPON *pw;
    wrect_t *prc;
    g_flLastDrawTime = flTime;
    if (g_flWeaponSelectTime > 0) {          /* the selection is over after a while */
        g_flWeaponSelectTime -= flElapsed;
        if (g_flWeaponSelectTime <= 0) {
            g_weaponselect = 0;
            gpActiveSel = NULL;
        }
    }

    if (gEngfuncs.IsSpectateOnly()) {
        if (g_iUser1 != OBS_IN_EYE)
            SetCrosshair(0, nullrc, 0, 0, 0);
        else if (gHUD.m_iFOV < 45) {
            WEAPON *awp = &rgWeapons[WEAPON_AWP_];
            if (awp->hZoomedCrosshair)
                SetCrosshair(awp->hZoomedCrosshair, awp->rcZoomedCrosshair, 255, 255, 255);
        } else {
            SetCrosshair(0, nullrc, 0, 0, 0);
            CHudAmmo_DrawCrosshair(self, 0);
        }
        return 1;
    }
    if (gHUD.m_iIntermission) {
        SetCrosshair(0, nullrc, 0, 0, 0);
        return 1;
    }
    if (g_iUser1 != OBS_IN_EYE) {
        if (!(gHUD.m_iWeaponBits & 1 << 31))
            return 1;
        if (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL))
            return 1;
        CHudAmmo_DrawWList(self);            /* draw weapon menu */
        HistoryResource_DrawAmmoHistory(&gHR, flTime);       /* draw ammo pickup history */
        if (!(self->m_iFlags & HUD_ACTIVE))
            return 0;
    }
    pw = self->m_pWeapon;                    /* shorthand */
    if (!pw)
        return 0;

    if (gHUD.m_iFOV >= 90 && pw->iId != WEAPON_AWP_ && pw->iId != WEAPON_G3SG1_ && pw->iId != WEAPON_SCOUT_ && pw->iId != WEAPON_SG550_ && !(gHUD.m_iHideHUDDisplay & HIDEHUD_CROSSHAIR))
        CHudAmmo_DrawCrosshair(self, pw->iId);       /* the sniper rifles have a crosshair only with the scope */
    if (g_iUser1 == OBS_IN_EYE)
        return 1;
    if (pw->iAmmoType < 0 && pw->iAmmo2Type < 0)     /* SPR_Draw Ammo */
        return 0;

    prc = CHud_GetSpriteRect(&gHUD, gHUD.m_HUD_number_0);
    AmmoWidth = prc->right - prc->left;
    a = (int)(100 > self->m_fFade ? 100 : self->m_fFade);
    if (self->m_fFade > 0)
        self->m_fFade = (xreal)self->m_fFade - gHUD.m_flTimeDelta * 20;
    r = g = b = 255;
    ScaleColors(&r, &g, &b, a);
    y = 425 - gHUD.m_iFontHeight / 2 - gHUD.m_iFontHeight;

    if (pw->iAmmoType > 0) {                 /* does weapon have any ammo at all? */
        iIconWidth = pw->rcAmmo.right - pw->rcAmmo.left;
        if (pw->iClip >= 0) {                /* room for the number and the '|' and the current ammo */
            x = (71 - AmmoWidth) * 8 - iIconWidth;
            x = CHud_DrawHudNumber(&gHUD, x, y, DHN_DRAWZERO | DHN_3DIGITS, pw->iClip, r, g, b);
            x += AmmoWidth / 2 + AmmoWidth / 10 + AmmoWidth / 2;     /* the | bar of the PC is only left free */
            r = g = b = 255;
            ScaleColors(&r, &g, &b, a);
        } else                               /* SPR_Draw a bullets only line */
            x = (142 - AmmoWidth) * 4 - iIconWidth;
        x = CHud_DrawHudNumber(&gHUD, x, y, DHN_DRAWZERO | DHN_3DIGITS, CountAmmo(pw->iAmmoType), r, g, b);
        DrawAmmoIcon(self->m_pWeapon->hAmmo, &self->m_pWeapon->rcAmmo, x, y, r, g, b, a);    /* draw the ammo Icon */
    }
    if (pw->iAmmo2Type > 0) {                /* does weapon have seconday ammo? */
        iIconWidth = self->m_pWeapon->rcAmmo2.right - self->m_pWeapon->rcAmmo2.left;
        if (CountAmmo(pw->iAmmo2Type) > 0) { /* do we have secondary ammo? */
            y -= gHUD.m_iFontHeight + gHUD.m_iFontHeight / 4;
            x = (142 - AmmoWidth) * 4 - iIconWidth;
            x = CHud_DrawHudNumber(&gHUD, x, y, DHN_DRAWZERO | DHN_3DIGITS, CountAmmo(pw->iAmmo2Type), r, g, b);
            DrawAmmoIcon(self->m_pWeapon->hAmmo2, &self->m_pWeapon->rcAmmo2, x, y, r, g, b, a);
        }
    }
    return 1;
}

/* 1AD200: GetWeaponAccuracyFlags - what opens the crosshair of a weapon */
int GetWeaponAccuracyFlags(int weaponid)
{
    switch (weaponid) {
    case 16: return ACCURACY_AIR | ACCURACY_SPEED | ACCURACY_DUCK | (g_iWeaponFlags & 1 ? ACCURACY_MULTIPLY_BY_14 : 0);      /* USP */
    case 17: return ACCURACY_AIR | ACCURACY_SPEED | ACCURACY_DUCK | (g_iWeaponFlags & 2 ? ACCURACY_MULTIPLY_BY_14_2 : 0);    /* Glock 18 */
    case 22: return ACCURACY_AIR | ACCURACY_SPEED | (g_iWeaponFlags & 4 ? ACCURACY_MULTIPLY_BY_14 : 0);      /* M4A1 */
    case 15: return ACCURACY_AIR | ACCURACY_SPEED | (g_iWeaponFlags & 16 ? ACCURACY_MULTIPLY_BY_14_2 : 0);   /* Famas */
    case 7: case 12: case 19: case 23: return ACCURACY_AIR;          /* MAC10, UMP45, MP5, TMP */
    case 8: case 14: case 20: case 27: case 28: case 30: return ACCURACY_AIR | ACCURACY_SPEED;       /* Aug, Galil, M249, SG552, AK47, P90 */
    case 1: case 11: case 26: return ACCURACY_AIR | ACCURACY_SPEED | ACCURACY_DUCK;  /* P228, Five-seven, Deagle */
    }
    return 0;
}

/* 1AD2E0: GetWeaponAccuracySpeed - above this speed */
int GetWeaponAccuracySpeed(int weaponid)
{
    switch (weaponid) {
    case 8: case 14: case 15: case 20: case 22: case 27: case 28: return 140;        /* the rifles, M249 */
    case 30: return 170;                     /* P90 */
    }
    return 0;
}

/* 1AD340: DrawShadowedBar - a rectangle with black edges along its longer sides */
void DrawShadowedBar(int image, int x, int y, int w, int h, int r, int g, int b, int a)
{
    if (w < h)
        Draw_FillImage(image, x - 1, y, w + 2, h, 0, 0, 0, 255);
    else if (w > h)
        Draw_FillImage(image, x, y - 1, w, h + 2, 0, 0, 0, 255);
    Draw_FillImage(image, x, y, w, h, r, g, b, a);
}

/* 1AD3B0: CHudAmmo_DrawCrosshair - four bars about the middle of the screen, and a red dot */
int CHudAmmo_DrawCrosshair(CHudAmmo *self, int weaponid)
{
    int flags, iDeltaDistance = 3, iDistance, iBarSize;
    xreal flDistance;
    switch (weaponid) {
    case 1: case 4: case 11: case 16: case 17: case 18: case 26: iDistance = 8; break;
    case 19: iDistance = 6; iDeltaDistance = 2; break;
    case 21: iDistance = 8; iDeltaDistance = 6; break;
    case 24: iDistance = 6; iDeltaDistance = 4; break;
    case 28: iDistance = 4; iDeltaDistance = 4; break;
    case 23: case 25: case 29: case 30: iDistance = 7; break;
    case 5: iDistance = 9; iDeltaDistance = 4; break;
    case 7: iDistance = 9; break;
    case 8: iDistance = 3; iDeltaDistance = 3; break;
    case 6: case 12: case 20: iDistance = 6; break;
    case 3: case 13: case 27: iDistance = 5; break;
    default: iDistance = 4;
    }
    flags = GetWeaponAccuracyFlags(weaponid);
    iDistance = (int)((xreal)CVAR_GET_FLOAT_CL("hud_crosshairscale") * iDistance);
    if (flags && cl_dynamiccrosshair && cl_dynamiccrosshair->value && !(gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS)) {
        if (!(g_iPlayerFlags & FL_ONGROUND) && flags & ACCURACY_AIR)
            iDistance *= 2;
        else if (g_iPlayerFlags & FL_DUCKING && flags & ACCURACY_DUCK)
            iDistance = (int)(iDistance * 0.5f);
        else if ((int)g_flPlayerSpeed > GetWeaponAccuracySpeed(weaponid) && flags & ACCURACY_SPEED)
            iDistance = (int)(iDistance * 1.5f);
        if (flags & ACCURACY_MULTIPLY_BY_14)
            iDistance = (int)((xreal)iDistance * 1.4f);
        if (flags & ACCURACY_MULTIPLY_BY_14_2)
            iDistance = (int)((xreal)iDistance * 1.4f);
    }

    if (g_iShotsFired > self->m_iAmmoLastCheck) {    /* every shot opens it */
        self->m_iAlpha -= 40;
        self->m_flCrosshairDistance += iDeltaDistance;
        if (self->m_flCrosshairDistance > 15) self->m_flCrosshairDistance = 15;
        if (self->m_iAlpha < 120) self->m_iAlpha = 120;
    } else {                                 /* then it closes again */
        self->m_iAlpha += 2;
        self->m_flCrosshairDistance = (xreal)self->m_flCrosshairDistance - ((xreal)self->m_flCrosshairDistance * 0.013 + 0.1);
    }
    if (g_iShotsFired > 600) g_iShotsFired = 1;
    self->m_iAmmoLastCheck = g_iShotsFired;
    if (iDistance > self->m_flCrosshairDistance) self->m_flCrosshairDistance = iDistance;
    if (self->m_iAlpha > 255) self->m_iAlpha = 255;
    iBarSize = 5 - (int)(((xreal)self->m_flCrosshairDistance - iDistance) * -0.5f);
    flDistance = self->m_flCrosshairDistance;

    DrawShadowedBar(g_iWhiteTexture, 321 - (int)flDistance - iBarSize, 240, iBarSize, 1, self->m_R, self->m_G, self->m_B, self->m_iAlpha);
    DrawShadowedBar(g_iWhiteTexture, 320 + (int)flDistance, 240, iBarSize, 1, self->m_R, self->m_G, self->m_B, self->m_iAlpha);
    DrawShadowedBar(g_iWhiteTexture, 320, 240 - (int)flDistance - iBarSize, 1, iBarSize, self->m_R, self->m_G, self->m_B, self->m_iAlpha);
    DrawShadowedBar(g_iWhiteTexture, 320, 240 + (int)flDistance, 1, iBarSize, self->m_R, self->m_G, self->m_B, self->m_iAlpha);
    Draw_FillImage(g_iWhiteTexture, 318, 240, 5, 1, 0, 0, 0, self->m_iAlpha);
    Draw_FillImage(g_iWhiteTexture, 320, 238, 1, 5, 0, 0, 0, self->m_iAlpha);
    Draw_FillImage(g_iWhiteTexture, 319, 240, 3, 1, 250, 50, 50, self->m_iAlpha);
    Draw_FillImage(g_iWhiteTexture, 320, 239, 1, 3, 250, 50, 50, self->m_iAlpha);
    return 1;
}

/* 1AD800: CHudAmmo_DrawWList - draw weapon menu */
int CHudAmmo_DrawWList(CHudAmmo *self)
{
    int i, iPos, x, y, r, g, b, iActiveSlot;
    WEAPON *p;
    if (!gpActiveSel)
        return 0;
    if (gpActiveSel == WEAPON_MENU_EMPTY)
        iActiveSlot = -1;                    /* current slot has no weapons */
    else
        iActiveSlot = gpActiveSel->iSlot;
    if (iActiveSlot > 0 && !WeaponsResource_GetFirstPos(gWR, iActiveSlot)) {         /* ensure that there are available choices in the active slot */
        gpActiveSel = WEAPON_MENU_EMPTY;
        iActiveSlot = -1;
    }

    x = 162;
    for (i = 0; i < MAX_WEAPON_SLOTS; i++) { /* draw top line */
        int iWidth = giBucketWidth;
        gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, self->m_HUD_bucket0 + i), 255, 255, 255);
        if (i == iActiveSlot) {              /* make active slot wide enough to accomodate gun pictures */
            p = WeaponsResource_GetFirstPos(gWR, iActiveSlot);
            if (p) iWidth = p->rcActive.right - p->rcActive.left;
        }
        gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, 27 + SAFE_Y, CHud_GetSpriteRect(&gHUD, self->m_HUD_bucket0 + i));
        x += iWidth + 5;
    }

    x = 162;
    for (i = 0; i < MAX_WEAPON_SLOTS; i++) { /* draw all of the buckets */
        y = giBucketHeight + 10;
        if (i == iActiveSlot) {              /* if this is the active slot, draw the bigger pictures, otherwise just draw boxes */
            int iWidth = giBucketWidth;
            p = WeaponsResource_GetFirstPos(gWR, i);
            if (p) iWidth = p->rcActive.right - p->rcActive.left;
            for (iPos = 0; iPos < MAX_WEAPON_POSITIONS; iPos++) {
                p = g_rgWeaponSlots[i][iPos];
                if (!p || !p->iId)
                    continue;
                if (WEAPON_HasAmmo(p))       /* if active, then we must have ammo. */
                    r = g = b = 192;
                else {
                    r = 85;
                    g = b = 8;
                }
                if (gpActiveSel == p) {
                    gEngfuncs.pfnSPR_Set(p->hActive, r, g, b);
                    gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, &p->rcActive);
                    gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, self->m_HUD_selection), r, g, b);
                    gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, CHud_GetSpriteRect(&gHUD, self->m_HUD_selection));
                } else {                     /* draw Weapon if Red if no ammo */
                    gEngfuncs.pfnSPR_Set(p->hInactive, r, g, b);
                    gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, &p->rcInactive);
                }
                y += p->rcActive.bottom - p->rcActive.top + 5;
            }
            x += iWidth + 5;
        } else {                             /* draw Row of weapons. */
            for (iPos = 0; iPos < MAX_WEAPON_POSITIONS; iPos++) {
                p = g_rgWeaponSlots[i][iPos];
                if (!p || !p->iId)
                    continue;
                if (WEAPON_HasAmmo(p))
                    gEngfuncs.pfnFillRGBA(x + SAFE_X, y + SAFE_Y, giBucketWidth, giBucketHeight, 255, 255, 255, 128);
                else
                    gEngfuncs.pfnFillRGBA(x + SAFE_X, y + SAFE_Y, giBucketWidth, giBucketHeight, 170, 16, 16, 96);
                y += giBucketHeight + 5;
            }
            x += giBucketWidth + 5;
        }
    }
    return 1;
}
