/* hud_account_c2.c - the money of the player (CS: account_ballance.cpp) */
#include "hud_c2.h"
#define DELTA_TIME 5.0f
GLOBAL(int, g_iLocalMoney);                  /* 552C74: for the buy menu */
void Cbuf_AddText(const char *text);
int CHud_DrawHudNumber2(CHud *self, int x, int y, int iNumber, int r, int g, int b);
int CHudAccountBalance_MsgFunc_Money(CHudAccountBalance *self, int iSize, void *pbuf);
int CHudAccountBalance_MsgFunc_BlinkAcct(CHudAccountBalance *self, int iSize, void *pbuf);

/* 1ADC40: MsgFunc_Money */
int MsgFunc_Money(const char *pszName, int iSize, void *pbuf) { return CHudAccountBalance_MsgFunc_Money(&gHUD.m_AccountBalance, iSize, pbuf); }

/* 1ADC60: MsgFunc_BlinkAcct */
int MsgFunc_BlinkAcct(const char *pszName, int iSize, void *pbuf) { return CHudAccountBalance_MsgFunc_BlinkAcct(&gHUD.m_AccountBalance, iSize, pbuf); }

/* 1ADC80: MsgFunc_SrtBuyMenu - opens the Xbox buy menu */
int MsgFunc_SrtBuyMenu(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    Cbuf_AddText("xbui buymenu");
    return 1;
}

/* 1ADCC0: CHudAccountBalance_Init */
int CHudAccountBalance_Init(CHudAccountBalance *self)
{
    gEngfuncs.pfnHookUserMsg("Money", MsgFunc_Money);
    gEngfuncs.pfnHookUserMsg("BlinkAcct", MsgFunc_BlinkAcct);
    gEngfuncs.pfnHookUserMsg("SrtBuyMenu", MsgFunc_SrtBuyMenu);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    V_CHudBase_Reset(self);
    return 1;
}

/* 1ADD60: CHudAccountBalance_VidInit */
int CHudAccountBalance_VidInit(CHudAccountBalance *self)
{
    self->m_HUD_dollar = CHud_GetSpriteIndex(&gHUD, "dollar");
    self->m_HUD_minus = CHud_GetSpriteIndex(&gHUD, "minus");
    self->m_HUD_plus = CHud_GetSpriteIndex(&gHUD, "plus");
    return 1;
}

/* 1ADDA0: CHudAccountBalance_Reset */
void CHudAccountBalance_Reset(CHudAccountBalance *self)
{
    self->m_iFlags |= HUD_ACTIVE;
    self->m_iAccount = 0;
    self->m_iDelta = 0;
    self->m_flFadeTime = 0;
    self->m_flDeltaTime = 0;
    self->m_iBlinkAmt = 0;
    self->m_flLastBlink = 0;
}

/* a sprite of hud.txt with its right side at x */
static inline void DrawLeftOf(int index, int x, int y, int r, int g, int b)
{
    wrect_t *prc;
    gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, index), r, g, b);
    prc = CHud_GetSpriteRect(&gHUD, index);
    gEngfuncs.pfnSPR_DrawAdditive(0, x + prc->left - prc->right + SAFE_X, y + SAFE_Y, prc);
}

/* 1ADDC0: CHudAccountBalance_Draw - a change makes the number green or red for a while and is shown above it */
int CHudAccountBalance_Draw(CHudAccountBalance *self, float flTime)
{
    int r = 255, g = 255, b = 255, r2 = 0, g2 = 0, b2 = 0, alpha = 100, x, y, iWidth;
    if (gEngfuncs.IsSpectateOnly())
        return 1;
    if (self->m_flFadeTime != 0) {
        float t = (xreal)self->m_flFadeTime - gHUD.m_flTimeDelta;
        self->m_flFadeTime = t;
        if (t <= 0) {
            self->m_flFadeTime = 0;
            self->m_iDelta = 0;
        } else {
            xreal white = ((xreal)DELTA_TIME - t) * 51.0f;   /* 255 / 5 */
            alpha = (int)((xreal)t * 25.6f + 100.0f);
            if (self->m_iDelta > 0) {
                r = b = (int)((xreal)t * 0.0f + white);
                g = (int)((xreal)t * 51.0f + white);
            } else if (self->m_iDelta < 0) {
                r = (int)((xreal)t * 51.0f + white);
                g = b = (int)((xreal)t * 0.0f + white);
            }
        }
    }
    ScaleColors(&r, &g, &b, alpha);
    if (self->m_bShowDelta && self->m_flDeltaTime != 0) {
        xreal t = (xreal)self->m_flDeltaTime - gHUD.m_flTimeDelta;
        self->m_flDeltaTime = t;
        if (t <= 0) {
            self->m_flDeltaTime = 0;
            self->m_bShowDelta = FALSE;
        } else {
            r2 = r;
            g2 = g;
            b2 = b;
            ScaleColors(&r2, &g2, &b2, (int)(t * 102.4));    /* 256 / 2.5 */
        }
    }

    if (self->m_iBlinkAmt > 0) {             /* not enough money */
        if (flTime > self->m_flLastBlink) {
            self->m_flLastBlink = (xreal)flTime + 0.05;
            self->m_iBlinkAmt--;
        }
        if (self->m_iBlinkAmt & 1)
            return 1;
    }
    if (gHUD.m_iHideHUDDisplay & HIDEHUD_MONEY || g_iUser1)
        return 1;

    iWidth = CHud_GetSpriteRect(&gHUD, gHUD.m_HUD_number_0)->right - CHud_GetSpriteRect(&gHUD, gHUD.m_HUD_number_0)->left;
    x = 552 - 5 * iWidth;
    if (gHUD.m_iWeaponBits & 1 << 31)        /* above the ammunition */
        y = 425 - 3 * gHUD.m_iFontHeight;
    else
        y = (85 - gHUD.m_iFontHeight) * 5;
    DrawLeftOf(self->m_HUD_dollar, x, y, r, g, b);
    CHud_DrawHudNumber2(&gHUD, x, y, self->m_iAccount, r, g, b);
    if (self->m_bShowDelta) {
        y -= gHUD.m_iFontHeight + gHUD.m_iFontHeight / 2;
        DrawLeftOf(self->m_iDelta < 0 ? self->m_HUD_minus : self->m_HUD_plus, x, y, r2, g2, b2);
        CHud_DrawHudNumber2(&gHUD, x, y, self->m_iDelta < 0 ? -self->m_iDelta : self->m_iDelta, r2, g2, b2);
    }
    return 1;
}

/* 1AE160: CHudAccountBalance_MsgFunc_Money */
int CHudAccountBalance_MsgFunc_Money(CHudAccountBalance *self, int iSize, void *pbuf)
{
    int iOldCount = self->m_iAccount;
    BEGIN_READ(pbuf, iSize);
    self->m_iAccount = READ_LONG();
    self->m_bShowDelta = READ_BYTE();
    g_iLocalMoney = self->m_iAccount;
    self->m_iDelta = self->m_iAccount - iOldCount;
    if (self->m_iDelta) {
        self->m_flFadeTime = DELTA_TIME;
        self->m_flDeltaTime = 2.5f;
    } else
        self->m_bShowDelta = FALSE;
    return 1;
}

/* 1AE200: CHudAccountBalance_MsgFunc_BlinkAcct */
int CHudAccountBalance_MsgFunc_BlinkAcct(CHudAccountBalance *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iBlinkAmt = READ_BYTE() * 2;
    self->m_flLastBlink = 0;
    return 1;
}
