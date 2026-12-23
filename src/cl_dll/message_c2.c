/* message_c2.c: the texts of the map and of the server on the screen (hlsdk cl_dll/message.cpp) */
#include "hud_elements_c2.h"
WString *WString_AppendChars(WString *self, int count, wchar16 character);
#define MESSAGE_WIDTH 640
#define MESSAGE_HEIGHT 408
#define maxHUDMessages 16
void CHudMessage_MessageAddText(const char *pName, CHudMessage *self, float time, int hintMessage);

/* 1D3530: CHudMessage_MsgFunc_HudText */
int CHudMessage_MsgFunc_HudText(CHudMessage *self, int iSize, void *pbuf)
{
    char *pString;
    int hintMessage;

    BEGIN_READ(pbuf, iSize);
    pString = READ_STRING();
    hintMessage = READ_BYTE();
    CHudMessage_MessageAddText(pString, self, gHUD.m_flTime, hintMessage);
    self->m_parms.time = gHUD.m_flTime;          /* remember the time -- to fix up level transitions */
    if (!(self->m_iFlags & HUD_ACTIVE))          /* turn on drawing */
        self->m_iFlags |= HUD_ACTIVE;
    return 1;
}

/* 1D2810: MsgFunc_HudText */
int MsgFunc_HudText(const char *pszName, int iSize, void *pbuf) { return CHudMessage_MsgFunc_HudText(gHudMessage, iSize, pbuf); }

/* 1D2830: MsgFunc_GameTitle */
int MsgFunc_GameTitle(const char *pszName, int iSize, void *pbuf)
{
    CHudMessage *self = gHudMessage;

    self->m_pGameTitle = gEngfuncs.pfnTextMessageGet("GAMETITLE");
    if (self->m_pGameTitle) {
        self->m_gameTitleTime = gHUD.m_flTime;
        if (!(self->m_iFlags & HUD_ACTIVE))      /* turn on drawing */
            self->m_iFlags |= HUD_ACTIVE;
    }
    return 1;
}

/* 1D2870: CHudMessage_Init */
int CHudMessage_Init(CHudMessage *self)
{
    HOOK_MESSAGE(HudText);
    HOOK_MESSAGE(GameTitle);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    V_CHudBase_Reset(self);
    return 1;
}

/* 1D2900: CHudMessage_VidInit */
int CHudMessage_VidInit(CHudMessage *self)
{
    self->m_HUD_title_half = CHud_GetSpriteIndex(&gHUD, "title_half");
    self->m_HUD_title_life = CHud_GetSpriteIndex(&gHUD, "title_life");
    return 1;
}

/* 1D2940: CHudMessage_Reset */
void CHudMessage_Reset(CHudMessage *self)
{
    memset(self->m_pMessages, 0, sizeof(self->m_pMessages));
    memset(self->m_startTime, 0, sizeof(self->m_startTime));
    self->m_gameTitleTime = 0;
    self->m_pGameTitle = NULL;
}

/* 1D2970: CHudMessage_FadeBlend */
float CHudMessage_FadeBlend(float fadein, float fadeout, float hold, float localTime)
{
    float fadeTime = fadein + hold;

    if (localTime < 0)
        return 0;
    if (localTime < fadein)
        return 1 - ((xreal)fadein - localTime) / fadein;
    if (localTime > fadeTime)
        return fadeout > 0 ? 1 - ((xreal)localTime - fadeTime) / fadeout : 0;
    return 1;
}

/* 1D2A10: CHudMessage_XPosition - -1: centred, other negative values count from the right */
int CHudMessage_XPosition(float x, int width, int totalWidth)
{
    int xPos;

    if (x == -1)
        xPos = (MESSAGE_WIDTH - width) / 2;
    else if (x < 0)
        xPos = (int)((1.0 + (xreal)x) * MESSAGE_WIDTH - totalWidth);     /* alignment right */
    else
        xPos = (int)((xreal)x * MESSAGE_WIDTH + 24);
    if (xPos + width > MESSAGE_WIDTH)
        xPos = MESSAGE_WIDTH - width;
    else if (xPos < 0)
        xPos = 0;
    return xPos;
}

/* 1D2A90: CHudMessage_YPosition */
int CHudMessage_YPosition(float y, int height)
{
    int yPos;

    if (y == -1)                                 /* centered? */
        yPos = (int)((MESSAGE_HEIGHT - height) * 0.5);
    else if (y < 0)
        yPos = (int)((1.0 + (xreal)y) * MESSAGE_HEIGHT - height);        /* alignment bottom */
    else
        yPos = (int)((xreal)y * MESSAGE_HEIGHT);
    if (yPos + height > MESSAGE_HEIGHT)
        yPos = MESSAGE_HEIGHT - height;
    else if (yPos < 0)
        yPos = 0;
    return yPos;
}

/* 1D2B20: CHudMessage_MessageScanNextChar - all characters are green here; returns their alpha */
int CHudMessage_MessageScanNextChar(CHudMessage *self)
{
    message_parms_t *parms = &self->m_parms;
    int blend = 0;                               /* pure source */

    switch (parms->pMessage->effect) {
    case 0:                                      /* fade-in / fade-out */
    case 1:
        blend = parms->fadeBlend;
        break;
    case 2: {
        xreal charTime = (xreal)parms->pMessage->fadein + parms->charTime;

        parms->charTime = charTime;
        if (!(charTime > parms->time)) {
            float deltaTime = parms->time - charTime;

            if (parms->time > parms->fadeTime)
                blend = parms->fadeBlend;
            else if (!(deltaTime > parms->pMessage->fxtime))
                blend = (int)(255.0 - (1.0 / parms->pMessage->fxtime * deltaTime * 255.0 + 0.5));
        }
        break;
    }
    }
    if (blend > 255)
        blend = 255;
    else if (blend < 0)
        blend = 0;
    parms->r = GREEN_R;
    parms->g = GREEN_G;
    parms->b = GREEN_B;
    return 255 - blend;
}

/* 1D2C00: CHudMessage_MessageScanStart */
void CHudMessage_MessageScanStart(CHudMessage *self)
{
    message_parms_t *parms = &self->m_parms;
    const client_textmessage_t *msg = parms->pMessage;

    switch (msg->effect) {
    case 0:                                      /* fade-in / out with flicker */
    case 1:
        parms->fadeTime = msg->fadein + msg->holdtime;
        if (parms->time < msg->fadein)
            parms->fadeBlend = (int)(((xreal)msg->fadein - parms->time) * (1.0 / msg->fadein) * 255);
        else if (parms->time > parms->fadeTime) {
            if (msg->fadeout > 0)
                parms->fadeBlend = (int)(((xreal)parms->time - parms->fadeTime) / msg->fadeout * 255);
            else
                parms->fadeBlend = 255;          /* pure dest (off) */
        } else
            parms->fadeBlend = 0;                /* pure source (on) */
        parms->charTime = 0;
        if (msg->effect == 1 && rand() % 100 < 10)
            parms->charTime = 1;
        break;
    case 2:
        parms->fadeTime = (xreal)parms->length * msg->fadein + msg->holdtime;
        if (parms->time > parms->fadeTime && msg->fadeout > 0)
            parms->fadeBlend = (int)(((xreal)parms->time - parms->fadeTime) / msg->fadeout * 255);
        else
            parms->fadeBlend = 0;
        break;
    }
}

/* 1D2D60: CHudMessage_MessageDrawScan - the translated text, always centred between the sides */
void CHudMessage_MessageDrawScan(client_textmessage_t *pMessage, CHudMessage *self, float time)
{
    WString unused = { .size = 0, .reserve = 7 };        /* std::wstring line(100, 0) */
    message_parms_t *parms = &self->m_parms;
    const wchar16 *text;
    const char *pText;
    float width, height;
    int key = 1, alpha;

    unused.buffer[0] = 0;
    WString_AppendChars(&unused, 100, 0);
    parms->pMessage = pMessage;
    parms->time = time;
    parms->lines = 1;
    parms->length = 0;
    for (pText = pMessage->pMessage; *pText; pText++) {
        if (*pText == '\n')
            parms->lines++;
        parms->length++;
    }
    text = UI_LocalizeText(pMessage->pMessage);
    if (!g_bFontsLoaded)
        LoadFonts();
    Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), text, &width, &height, 0);
    parms->totalHeight = (int)(height + 0.5f);
    parms->totalWidth = (int)(width + 0.5f);
    parms->y = CHudMessage_YPosition(pMessage->y, parms->totalHeight);
    parms->charTime = 0;
    CHudMessage_MessageScanStart(self);
    alpha = CHudMessage_MessageScanNextChar(self);
    XFont_DrawText(text, UIALIGN_CENTER, 320, parms->y, parms->r & 0xFF, parms->g & 0xFF, parms->b & 0xFF, alpha, 544, 1);
    if (unused.reserve >= 8 && unused.pointer)
        free(unused.pointer);
}

/* one half of the game's title */
static void DrawTitle(const client_textmessage_t *title, int index, float brightness, int x, int y)
{
    int b = (int)((xreal)title->b1 * brightness), g = (int)((xreal)title->g1 * brightness), r = (int)((xreal)title->r1 * brightness);

    gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, index), r, g, b);
    gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, CHud_GetSpriteRect(&gHUD, index));
}

/* 1D2F20: CHudMessage_Draw */
int CHudMessage_Draw(CHudMessage *self, float fTime)
{
    int i, drawn = 0;
    float endTime = 0;

    if (self->m_gameTitleTime > 0) {
        float localTime = gHUD.m_flTime - self->m_gameTitleTime;
        const client_textmessage_t *title;

        if (self->m_gameTitleTime > gHUD.m_flTime)       /* maybe timer isn't set yet */
            self->m_gameTitleTime = gHUD.m_flTime;
        title = self->m_pGameTitle;
        if (gHUD.m_flTime - (xreal)self->m_gameTitleTime > (xreal)title->holdtime + title->fadeout + title->fadein)
            self->m_gameTitleTime = 0;
        else {
            float brightness = CHudMessage_FadeBlend(title->fadein, title->fadeout, title->holdtime, localTime);
            const wrect_t *half = CHud_GetSpriteRect(&gHUD, self->m_HUD_title_half), *life = CHud_GetSpriteRect(&gHUD, self->m_HUD_title_life);
            int halfWidth = SpriteWidth(half), fullWidth = SpriteWidth(life) + halfWidth, fullHeight = SpriteHeight(half);
            int x = CHudMessage_XPosition(title->x, fullWidth, fullWidth), y = CHudMessage_YPosition(title->y, fullHeight);

            DrawTitle(title, self->m_HUD_title_half, brightness, x, y);
            DrawTitle(self->m_pGameTitle, self->m_HUD_title_life, brightness, x + halfWidth, y);
            drawn = 1;
        }
    }
    /* fixup level transitions */
    for (i = 0; i < maxHUDMessages; i++)
        if (self->m_pMessages[i] && (self->m_startTime[i] > gHUD.m_flTime || self->m_startTime[i] == 1.0))
            self->m_startTime[i] = (xreal)gHUD.m_flTime + self->m_parms.time - self->m_startTime[i] + 0.2;       /* server takes 0.2 seconds to spawn, adjust for this */
    for (i = 0; i < maxHUDMessages; i++) {
        client_textmessage_t *pMessage = self->m_pMessages[i];

        if (!pMessage)
            continue;
        switch (pMessage->effect) {              /* this is when the message is over */
        case 0:
        case 1:
            endTime = (xreal)self->m_startTime[i] + pMessage->holdtime + pMessage->fadeout + pMessage->fadein;
            break;
        case 2:                                  /* fade in is per character in scanning messages */
            endTime = (xreal)strlen_(pMessage->pMessage) * pMessage->fadein + self->m_startTime[i] + pMessage->holdtime + pMessage->fadeout;
            break;
        }
        if (fTime <= endTime) {
            /* draw the message; fade in is included in the hold time */
            CHudMessage_MessageDrawScan(pMessage, self, fTime - self->m_startTime[i]);
            drawn++;
        } else
            self->m_pMessages[i] = NULL;         /* the message is over */
    }
    self->m_parms.time = gHUD.m_flTime;          /* remember the time -- to fix up level transitions */
    if (!drawn)
        self->m_iFlags &= ~HUD_ACTIVE;           /* don't call until we get another message */
    return 1;
}

/* 1D3420: CHudMessage_MessageAddText - the text of titles.txt; "#name" of the server's hints gets a fixed place and look */
void CHudMessage_MessageAddText(const char *pName, CHudMessage *self, float time, int hintMessage)
{
    client_textmessage_t *tempMessage;
    int i;

    for (i = 0; i < maxHUDMessages && self->m_pMessages[i]; i++) ;
    if (i == maxHUDMessages)
        return;
    if (pName[0] == '#') {
        tempMessage = gEngfuncs.pfnTextMessageGet(pName + 1);
        if (tempMessage && hintMessage) {
            xreal holdtime;

            tempMessage->r1 = GREEN_R;
            tempMessage->g1 = GREEN_G;
            tempMessage->b1 = GREEN_B;
            tempMessage->a1 = 200;
            tempMessage->r2 = 0;
            tempMessage->g2 = 255;
            tempMessage->b2 = 0;
            tempMessage->a2 = 200;
            tempMessage->x = -1;
            tempMessage->y = 0.7f;
            tempMessage->fadein = 0.01f;
            tempMessage->fadeout = 0.7f;
            tempMessage->fxtime = 0.07f;
            tempMessage->effect = 2;
            holdtime = strlen_(tempMessage->pMessage) / 25;
            tempMessage->holdtime = holdtime;
            if (holdtime < 1)
                tempMessage->holdtime = 1;
        }
    } else                                       /* trying to load the message by name */
        tempMessage = gEngfuncs.pfnTextMessageGet(pName);
    self->m_pMessages[i] = tempMessage;
    self->m_startTime[i] = time;
}

/* 1D35B0: CHudMessage_MessageAdd */
void CHudMessage_MessageAdd(CHudMessage *self, client_textmessage_t *newMessage)
{
    int i;

    self->m_parms.time = gHUD.m_flTime;
    if (!(self->m_iFlags & HUD_ACTIVE))
        self->m_iFlags |= HUD_ACTIVE;
    for (i = 0; i < maxHUDMessages; i++)
        if (!self->m_pMessages[i]) {
            self->m_pMessages[i] = newMessage;
            self->m_startTime[i] = gHUD.m_flTime;
            return;
        }
}
