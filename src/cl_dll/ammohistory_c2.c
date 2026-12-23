/* ammohistory_c2.c: what the player picked up lately, at the right side of the screen (hlsdk cl_dll/ammohistory.cpp) */
#include "hud_elements_c2.h"
int WeaponsResource_HasAmmo(void *self, WEAPON *p);
#define AMMO_PICKUP_HEIGHT_MAX 308               /* the list starts again at the top when it is so long */
GLOBAL(int, HISTORY_DRAW_TIME);                  /* 380DA0 */
int *WeaponsResource_GetAmmoPicFromWeapon(WEAPON *weapons, int iAmmoId, wrect_t *rect);
void SPR_SetRGBA(int hspr, int r, int g, int b, int a);

static inline void WrapHistory(HistoryResource *self)
{
    if ((gHR.iHistoryGap + 5) * self->iCurrentHistorySlot + gHR.iHistoryGap * 2 + 72 > AMMO_PICKUP_HEIGHT_MAX || self->iCurrentHistorySlot >= MAX_HISTORY)
        self->iCurrentHistorySlot = 0;           /* the pic would have to be drawn too high, so start from the bottom */
}

static inline void SetDisplayTime(HIST_ITEM *freeslot)
{
    HISTORY_DRAW_TIME = (int)CVAR_GET_FLOAT_CL("hud_drawhistory_time");
    freeslot->DisplayTime = (xreal)HISTORY_DRAW_TIME + gHUD.m_flTime;
}

/* 1DB440: HistoryResource_AddToHistory */
void HistoryResource_AddToHistory(HistoryResource *self, int iType, int iId, int iCount)
{
    HIST_ITEM *freeslot;

    if (iType == HISTSLOT_AMMO && !iCount)
        return;                                  /* no amount, so don't add */
    WrapHistory(self);
    freeslot = &self->rgAmmoHistory[self->iCurrentHistorySlot++];        /* default to just writing to the first slot */
    HISTORY_DRAW_TIME = (int)CVAR_GET_FLOAT_CL("hud_drawhistory_time");
    freeslot->type = iType;
    freeslot->iId = iId;
    freeslot->iCount = iCount;
    freeslot->DisplayTime = (xreal)HISTORY_DRAW_TIME + gHUD.m_flTime;
}

/* 1DB4D0: HistoryResource_AddItemToHistory */
void HistoryResource_AddItemToHistory(HistoryResource *self, int iType, const char *szName, int iCount)
{
    HIST_ITEM *freeslot;
    int i;

    if (iType != HISTSLOT_ITEM)
        return;
    WrapHistory(self);
    freeslot = &self->rgAmmoHistory[self->iCurrentHistorySlot++];
    i = CHud_GetSpriteIndex(&gHUD, szName);      /* I am really unhappy with all the code in this file */
    if (i == -1)
        return;                                  /* unknown sprite name, don't add it to history */
    freeslot->iId = i;
    freeslot->type = iType;
    freeslot->iCount = iCount;
    SetDisplayTime(freeslot);
}

/* 1DB570: HistoryResource_DrawAmmoHistory */
int HistoryResource_DrawAmmoHistory(HistoryResource *self, float flTime)
{
    int i;

    for (i = 0; i < MAX_HISTORY; i++) {
        HIST_ITEM *item = &self->rgAmmoHistory[i];
        xreal limit, scale;
        int ypos;

        if (!item->type)
            continue;
        limit = (xreal)HISTORY_DRAW_TIME + gHUD.m_flTime;
        if (limit > item->DisplayTime)
            limit = item->DisplayTime;
        item->DisplayTime = limit;
        if (limit <= flTime) {                   /* pic drawing time has expired */
            int j;

            memset(item, 0, sizeof(HIST_ITEM));
            for (j = 0; j < MAX_HISTORY && !self->rgAmmoHistory[j].type; j++) ;      /* CheckClearHistory */
            if (j == MAX_HISTORY)
                self->iCurrentHistorySlot = 0;
            continue;
        }
        scale = (limit - flTime) * 80;
        ypos = (168 - gHR.iHistoryGap) * 2 - (gHR.iHistoryGap + 5) * i;
        if (item->type == HISTSLOT_AMMO) {
            wrect_t rcPic;
            const int *spr = WeaponsResource_GetAmmoPicFromWeapon(rgWeapons, item->iId, &rcPic);

            scale = (float)scale;
            if (spr && *spr) {                   /* weapon isn't loaded yet so just don't draw the pic */
                SPR_SetRGBA(*spr, 255, 255, 255, (int)(scale < 255 ? scale : 255));
                gEngfuncs.pfnSPR_DrawAdditive(0, 520 + SAFE_X, ypos + SAFE_Y, &rcPic);
            }
            CHud_DrawHudNumberString(&gHUD, 510, ypos, 420, item->iCount, 255, 255, 255);        /* draw the number */
        } else if (item->type == HISTSLOT_WEAP) {
            WEAPON *weap = &rgWeapons[item->iId];
            int r = 255, g = 255, b = 255;

            if (!weap)
                return 1;                        /* we don't know about the weapon yet, so don't draw anything */
            if (!WeaponsResource_HasAmmo(gWR, weap)) {
                r = 170;                         /* if the weapon doesn't have ammo, display it as red */
                g = b = 16;
            }
            SPR_SetRGBA(weap->hInactive, r, g, b, (int)(scale < 255 ? scale : 255));
            gEngfuncs.pfnSPR_DrawAdditive(0, 544 - SpriteWidth(&weap->rcInactive) + SAFE_X, ypos + SAFE_Y, &weap->rcInactive);
        } else if (item->type == HISTSLOT_ITEM) {
            wrect_t rect;

            if (!item->iId)
                continue;                        /* sprite not loaded */
            rect = *CHud_GetSpriteRect(&gHUD, item->iId);
            SPR_SetRGBA(CHud_GetSprite(&gHUD, item->iId), 255, 255, 255, (int)(scale < 255 ? scale : 255));
            gEngfuncs.pfnSPR_DrawAdditive(0, 534 - SpriteWidth(&rect) + SAFE_X, ypos + SAFE_Y, &rect);
        }
    }
    return 1;
}
