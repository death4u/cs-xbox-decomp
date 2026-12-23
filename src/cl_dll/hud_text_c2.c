/* hud_text_c2.c: the texts of the HUD: menus, radio and chat, the name of who is in the crosshair, messages in the middle, death
 * notices, the hint for the use button (hlsdk cl_dll/menu.cpp, saytext.cpp, statusbar.cpp, text_message.cpp, death.cpp) */
#include "hud_elements_c2.h"
#define MAX_MENU_STRING 512
GLOBAL(char, g_szMenuString[1024]);              /* 549350 */
GLOBAL(char, g_szPrelocalisedMenuString[MAX_MENU_STRING]);       /* 549148 */
GLOBAL(int, menu_r); GLOBAL(int, menu_g); GLOBAL(int, menu_b);   /* 549348, 549144, 549554 */
GLOBAL(int, menu_x); GLOBAL(int, menu_ralign);   /* 549558, 549550 */
GLOBAL(char, g_szLookupBuffer[]);                /* 5BEEB8 */
GLOBAL(char, g_szTextMsg[5][128]);               /* 5D1178: the format and its arguments */
GLOBAL(char, g_szTextBuffer[]);                  /* 5D13F8 */
GLOBAL(byte, g_bClientInBombZone);
GLOBAL(int, g_iTrainingTeam);
GLOBAL(globalvars_t *, gpGlobals);
GLOBAL(vec3_t, v_angles);
GLOBAL(vec3_t, pm_localorigin);
GLOBAL(void *, g_pPlayerStats);
/* one line of the list of the killed */
typedef struct {
    char szKiller[0x23], szVictim[0x25];         /* MAX_PLAYER_NAME_LENGTH 32 */
    int iId;                                     /* 48: the index number of the associated sprite */
    int iSuicide, iTeamKill, iNonPlayerKill;
    float flDisplayTime;                         /* 58 */
    float *KillerColor, *VictimColor;
} DeathNoticeItem;
_Static_assert(__builtin_offsetof(DeathNoticeItem, szVictim) == 0x23 && __builtin_offsetof(DeathNoticeItem, iId) == 0x48 && sizeof(DeathNoticeItem) == 0x64, "DeathNoticeItem");
#define MAX_DEATHNOTICES 4
#define DEATHNOTICE_TOP 32
#define DEATH_NAME_WIDTH g_iDeathNameWidth
GLOBAL(DeathNoticeItem, rgDeathNoticeList[MAX_DEATHNOTICES + 1]);    /* 548F50 */
GLOBAL(int, DEATHNOTICE_DISPLAY_TIME);           /* 380D48 */
GLOBAL(int, g_iDeathNameWidth);                  /* 380D4C: 200 */
GLOBAL(const char *, g_pszEllipsis);             /* 380D50 */
GLOBAL(int, g_iEllipsisWidth);                   /* 552CB8 */
GLOBAL(float, g_ColorBlue[3]); GLOBAL(float, g_ColorRed[3]); GLOBAL(float, g_ColorYellow[3]); GLOBAL(float, g_ColorGreen[3]); GLOBAL(float, g_ColorGrey[3]);     /* 380D54 .. */
char *strncat(char *, const char *, unsigned);
const wchar16 *UI_WidenText(const char *text);
void UI_SetRadioText(const char *name, const char *text); void UI_SetChatText(const char *name, const char *text);
void hudPlaySound(const char *name, float volume, int positional);
int UTIL_ReplaceKeyBindings(const char *pszText, char **ppszResult);
void ScorePanel_DeathMsg(void *self, int killer, int victim, int teamkill);
void CHudSpectator_DeathMessage(CHudSpectator *self, int victim);
void CounterStrikeViewport_GetAllPlayersInfo(CounterStrikeViewport *self);
int parsemsg_READ_SHORT(void);
bool_t CHudAmmo_HasC4(CHudAmmo *self, int bInHand);
float *UTIL_ClampVectorToBox(float *result, const float *input, const float *clampSize);
bool_t NextUseEntity(int *index, const float *origin, float radius, float *entityOrigin, float *mins, float *maxs, byte *isItem, char *model, float *distance);
float XFont_TextWidth(int font, const wchar16 *text); float XFont_TextHeight(int font, const wchar16 *text);

/* 1D6720: GetClientColor */
float *GetClientColor(int clientIndex)
{
    switch (g_PlayerExtraInfo[clientIndex].teamnumber) {
    case 1: return g_ColorRed;
    case 2: return g_ColorBlue;
    case 3: return g_ColorYellow;
    case 4: return g_ColorGreen;
    }
    return g_ColorGrey;
}

/* ---- menu ---- */
/* 1D7AA0: CHudMenu_InitHUDData */
void CHudMenu_InitHUDData(CHudMenu *self)
{
    int i;

    for (i = 0; i <= MAX_PLAYERS; i++) {
        g_PlayerExtraInfo[i].radarflash = -1;
        g_PlayerExtraInfo[i].dead = TRUE;
    }
    self->m_fMenuDisplayed = 0;
    self->m_bitsValidSlots = 0;
    V_CHudBase_Reset(self);
}

/* 1D7AD0: CHudMenu_Reset */
void CHudMenu_Reset(CHudMenu *self)
{
    g_szPrelocalisedMenuString[0] = 0;
    self->m_fWaitingForMore = FALSE;
}

static inline void SetMenuColor(int r, int g, int b)
{
    menu_r = r;
    menu_g = g;
    menu_b = b;
}

/* 1D7AE0: ParseEscapeToken - \w \d \y \r: colours, \R: right aligned; returns what follows */
const char *ParseEscapeToken(const char *token)
{
    if (*token != '\\')
        return token;
    token++;
    switch (*token) {
    case '\0':
        return token;
    case 'w':
        SetMenuColor(255, 255, 255);
        break;
    case 'd':
        SetMenuColor(100, 100, 100);
        break;
    case 'y':
        SetMenuColor(255, 210, 64);
        break;
    case 'r':
        SetMenuColor(210, 24, 0);
        break;
    case 'R':
        menu_x = 299;
        menu_ralign = TRUE;
        break;
    }
    return token + 1;
}

/* 1D7C20: CHudMenu_Draw */
int CHudMenu_Draw(CHudMenu *self, float flTime)
{
    const char *sptr;
    int i, y, nlc = 0;

    if (self->m_flShutoffTime > 0 && self->m_flShutoffTime <= gHUD.m_flTime) {   /* check for if menu is set to disappear */
        self->m_fMenuDisplayed = 0;              /* times up, shutoff */
        self->m_iFlags &= ~HUD_ACTIVE;
        return 1;
    }
    if (gViewPort && gViewPort->m_pScoreBoard && V_Panel_isVisible(gViewPort->m_pScoreBoard) & 0xFF)     /* don't draw the menu if the scoreboard is being shown */
        return 1;
    for (i = 0; i < MAX_MENU_STRING && g_szMenuString[i]; i++)       /* draw the menu, along the left-hand side of the screen: count the number of newlines */
        if (g_szMenuString[i] == '\n')
            nlc++;
    y = 164 - nlc / 2 * 12;                      /* center it */
    SetMenuColor(255, 255, 255);
    menu_x = 20;
    menu_ralign = FALSE;
    for (sptr = g_szMenuString; *sptr; ) {
        if (*sptr == '\\')
            sptr = ParseEscapeToken(sptr);
        else if (*sptr == '\n') {
            menu_ralign = FALSE;
            menu_x = 20;
            y += 12;
            sptr++;
        } else if (menu_ralign) {                /* IMPORTANT: Right-to-left rendered text does not parse escape tokens! */
            menu_x = CHud_DrawHudStringReverse(sptr, menu_x, y, 0, menu_r, menu_g, menu_b);
            while (*sptr && *sptr != '\n')
                sptr++;
        } else {
            menu_x = CHud_DrawHudString(sptr, menu_x, y, menu_r, menu_g, menu_b);
            while (*sptr && *sptr != '\n' && *sptr != '\\')
                sptr++;
        }
    }
    return 1;
}

/* 1D7E00: CHudMenu_SelectMenuItem - selects an item from the menu */
void CHudMenu_SelectMenuItem(CHudMenu *self, int menu_item)
{
    const CMenuPanel *menu = gViewPort->m_pCurrentMenu;

    if (menu && menu->m_iMenuID == 5)
        return;
    /* if menu_item is in a valid slot, send a menuselect command to the server */
    if (menu_item > 0 && (self->m_bitsValidSlots & 1 << (menu_item - 1))) {
        char szbuf[32];

        sprintf(szbuf, "menuselect %d\n", menu_item);
        gEngfuncs.pfnClientCmd(szbuf);
        self->m_fMenuDisplayed = 0;              /* remove the menu */
        self->m_iFlags &= ~HUD_ACTIVE;
    }
}

/* 1D7E80: CHudMenu_MsgFunc_ShowMenu */
int CHudMenu_MsgFunc_ShowMenu(CHudMenu *self, int iSize, void *pbuf)
{
    int DisplayTime, NeedMore;
    char *temp = NULL;

    BEGIN_READ(pbuf, iSize);
    self->m_bitsValidSlots = READ_SHORT();       /* the options that are valid to press */
    DisplayTime = READ_CHAR();                   /* how many seconds to show the menu before it disappears; -1: forever */
    NeedMore = READ_BYTE();                      /* is this the last message of the menu? */
    if (DisplayTime > 0)
        self->m_flShutoffTime = (xreal)DisplayTime + gHUD.m_flTime;
    else
        self->m_flShutoffTime = -1;
    if (self->m_bitsValidSlots) {
        if (!self->m_fWaitingForMore)            /* this is the start of a new menu */
            strncpy(g_szPrelocalisedMenuString, READ_STRING(), MAX_MENU_STRING);
        else {                                   /* append to the current menu string */
            int room = MAX_MENU_STRING - strlen_(g_szPrelocalisedMenuString);

            strncat(g_szPrelocalisedMenuString, READ_STRING(), room);
        }
        g_szPrelocalisedMenuString[MAX_MENU_STRING - 1] = 0;     /* ensure null termination */
        if (!NeedMore) {                         /* we have the whole string, so we can localise it now */
            SetLocalisedText(g_szPrelocalisedMenuString, g_szLocalisedText, sizeof(g_szLocalisedText));
            strcpy_(g_szMenuString, g_szLocalisedText);
            if (UTIL_ReplaceKeyBindings(g_szMenuString, &temp)) {        /* Swap in characters */
                strcpy_(g_szMenuString, temp);
                free(temp);
            }
        }
        self->m_fMenuDisplayed = 1;
        self->m_iFlags |= HUD_ACTIVE;
    } else {
        self->m_fMenuDisplayed = 0;              /* no valid slots means that the menu should be turned off */
        self->m_iFlags &= ~HUD_ACTIVE;
    }
    self->m_fWaitingForMore = NeedMore;
    return 1;
}

/* 1D7A10: MsgFunc_ShowMenu */
int MsgFunc_ShowMenu(const char *pszName, int iSize, void *pbuf) { return CHudMenu_MsgFunc_ShowMenu(gHudMenu, iSize, pbuf); }

/* 1D7A30: CHudMenu_Init */
int CHudMenu_Init(CHudMenu *self)
{
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    HOOK_MESSAGE(ShowMenu);
    V_CHudBase_InitHUDData(self);
    return 1;
}

/* ---- radio ---- */
/* 1D8140: PlayRadioSentence - "%!name": the sentence; cuts the mark out of szText */
void PlayRadioSentence(char *szText)
{
    char sound[32] = "misc/talk.wav";
    char *mark = strstr(szText, "%!");

    if (mark) {
        const char *src = mark + 1;
        char *dst = sound;

        while (*src > ' ' && *src < 'z')
            *dst++ = *src++;
        *dst = 0;
        strcpy_(mark, src);
    }
    hudPlaySound(sound, 1.0f, 0);
}

static inline void FlashOnRadar(int client)
{
    g_PlayerExtraInfo[client].radarflash = gHUD.m_flTime;
    g_PlayerExtraInfo[client].radarflashon = 1;
    g_PlayerExtraInfo[client].radarflashes = 22;
}

/* 1D81F0: CHudSayText_MsgFunc_SendAudio */
int CHudSayText_MsgFunc_SendAudio(CHudSayText *self, int iSize, void *pbuf)
{
    int sender;

    BEGIN_READ(pbuf, iSize);
    sender = READ_BYTE();
    PlayRadioSentence(READ_STRING());
    FlashOnRadar(sender);
    return 1;
}

/* 1D8270: CHudSayText_MsgFunc_BotRadio - the bots have their own voices */
int CHudSayText_MsgFunc_BotRadio(CHudSayText *self, int iSize, void *pbuf)
{
    char sentence[260];
    const char *name;
    int sender;

    BEGIN_READ(pbuf, iSize);
    sender = READ_BYTE();
    name = READ_STRING();
    if (strnicmp(name, "%!MRAD_", 7) == 0)
        sprintf(sentence, "%%!MBOT_%s", name + 7);
    else
        strcpy_(sentence, name);
    PlayRadioSentence(sentence);
    FlashOnRadar(sender);
    return 1;
}

/* 1D8050: MsgFunc_SendAudio */
int MsgFunc_SendAudio(const char *pszName, int iSize, void *pbuf) { return CHudSayText_MsgFunc_SendAudio(gHudSayText, iSize, pbuf); }
/* 1D8070: MsgFunc_BotRadio */
int MsgFunc_BotRadio(const char *pszName, int iSize, void *pbuf) { return CHudSayText_MsgFunc_BotRadio(gHudSayText, iSize, pbuf); }

/* 1D8090: CHudSayText_Init */
int CHudSayText_Init(CHudSayText *self)
{
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    HOOK_MESSAGE(SendAudio);
    HOOK_MESSAGE(BotRadio);
    self->m_HUD_saytext = gEngfuncs.pfnRegisterVariable("hud_saytext", "1", 0);
    self->m_HUD_saytext_time = gEngfuncs.pfnRegisterVariable("hud_saytext_time", "5", 0);
    self->m_iFlags |= HUD_INTERMISSION;          /* is always drawn during an intermission */
    return 1;
}

/* ---- status bar: who is in the crosshair ---- */
/* 1D8AD0: CHudStatusBar_MsgFunc_StatusText - byte: line number of status bar, string: the status bar string, %p5 %h2 ... are values */
int CHudStatusBar_MsgFunc_StatusText(CHudStatusBar *self, int iSize, void *pbuf)
{
    int line;

    BEGIN_READ(pbuf, iSize);
    line = READ_BYTE();
    if (line < 0 || line >= 2)
        return 1;
    strncpy(self->m_szStatusText[line], READ_STRING(), 128);
    self->m_szStatusText[line][127] = 0;         /* ensure it's null terminated */
    self->m_iFlags |= HUD_ACTIVE;                /* we have status text, so turn on the status bar */
    self->m_bReparseString = TRUE;
    return 1;
}

/* 1D8B70: CHudStatusBar_MsgFunc_StatusValue */
int CHudStatusBar_MsgFunc_StatusValue(CHudStatusBar *self, int iSize, void *pbuf)
{
    int index;

    BEGIN_READ(pbuf, iSize);
    index = READ_BYTE();
    if (index < 1 || index >= 8)
        return 1;                                /* index out of range */
    self->m_iStatusValues[index] = parsemsg_READ_SHORT();
    self->m_bReparseString = TRUE;
    return 1;
}

/* 1D8380: MsgFunc_StatusText */
int MsgFunc_StatusText(const char *pszName, int iSize, void *pbuf) { return CHudStatusBar_MsgFunc_StatusText(gHudStatusBar, iSize, pbuf); }
/* 1D83A0: MsgFunc_StatusValue */
int MsgFunc_StatusValue(const char *pszName, int iSize, void *pbuf) { return CHudStatusBar_MsgFunc_StatusValue(gHudStatusBar, iSize, pbuf); }

/* 1D83C0: CHudStatusBar_Init */
int CHudStatusBar_Init(CHudStatusBar *self)
{
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    HOOK_MESSAGE(StatusText);
    HOOK_MESSAGE(StatusValue);
    V_CHudBase_Reset(self);
    gEngfuncs.pfnRegisterVariable("hud_centerid", "0", FCVAR_ARCHIVE);
    return 1;
}

/* 1D8450: CHudStatusBar_Reset */
void CHudStatusBar_Reset(CHudStatusBar *self)
{
    int i;

    self->m_iFlags &= ~HUD_ACTIVE;               /* start out inactive */
    for (i = 0; i < 2; i++)
        self->m_szStatusText[i][0] = 0;
    memset(self->m_iStatusValues, 0, sizeof(self->m_iStatusValues));
    self->m_iStatusValues[0] = 1;                /* 0 is the special index, which always returns true */
    for (i = 0; i <= MAX_PLAYERS; i++)
        g_PlayerExtraInfo[i].showhealth = 0;
    self->m_pflNameColors[0] = self->m_pflNameColors[1] = g_ColorYellow;
}

/* the text of titles.txt, or the name itself */
static void CopyTitle(char *dst, const char *name)
{
    const client_textmessage_t *msg = gEngfuncs.pfnTextMessageGet(name);

    strcpy_(dst, msg ? msg->pMessage : name);
}

/* 1D84D0: CHudStatusBar_ParseStatusString - constructs the status bar from the text string and the values: each line "<value
 * index that must be set> text %<type><value index> ..." */
void CHudStatusBar_ParseStatusString(CHudStatusBar *self, int line_num)
{
    char szBuffer[128], szRepString[32] = "";    /* the original leaves it unset: garbage for an unknown relation */
    char *src = szBuffer, *dst = self->m_szStatusBar[line_num], *dst_start = dst;

    memset(szBuffer, 0, sizeof(szBuffer));
    SetLocalisedText(self->m_szStatusText[line_num], szBuffer, sizeof(szBuffer));
    memset(self->m_szStatusBar[line_num], 0, 128);
    while (*src != 0) {
        int index;

        while (*src == '\n')
            src++;                               /* skip over any newlines */
        if (src - szBuffer >= 128 || dst - dst_start >= 128)
            break;
        index = atoi(src);
        if (index < 0 || index >= 8 || self->m_iStatusValues[index] == 0) {      /* should we draw this line? if not, skip to the next one */
            while (*src != 0 && *src != '\n')
                src++;
            continue;
        }
        while (*src >= '0' && *src <= '9')
            src++;                               /* parse this line and append result to the status bar */
        while (*src != '\n' && *src != 0) {      /* no, it's just a normal character */
            char valtype;
            const char *cp;
            int indexval;

            if (*src != '%') {
                *dst++ = *src++;
                continue;
            }
            valtype = *++src;                    /* move over %, get the next character */
            if (valtype == '%') {                /* if it's a %, draw a % sign */
                *dst++ = valtype;
                src++;
                continue;
            }
            index = atoi(++src);                 /* move over descriptor, then get and move over index */
            while (*src >= '0' && *src <= '9')
                src++;
            if (index < 0 || index >= 8)
                continue;
            indexval = self->m_iStatusValues[index];
            switch (valtype) {                   /* get the string to substitute in place of the %XX */
            case 'p':                            /* player name */
                gEngfuncs.pfnGetPlayerInfo(indexval, &g_PlayerInfoList[indexval]);
                if (g_PlayerInfoList[indexval].name) {
                    strncpy(szRepString, g_PlayerInfoList[indexval].name, 32);
                    gHudHealth->m_iPlayerLastPointedAt = indexval;
                    self->m_pflNameColors[line_num] = GetClientColor(indexval);
                } else
                    strcpy_(szRepString, "******");
                break;
            case 'i': {                          /* number: the health of that player */
                extra_player_info_t *info = &g_PlayerExtraInfo[gHudHealth->m_iPlayerLastPointedAt];

                info->showhealth = gHUD.m_flTime + 5;
                info->health = indexval;
                sprintf(szRepString, "%d", indexval);
                break;
            }
            case 'h':
                CopyTitle(szRepString, "Health");
                break;
            case 'c':                            /* relation */
                if (indexval == 1)
                    CopyTitle(szRepString, "Friend");
                else if (indexval == 2)
                    CopyTitle(szRepString, "Enemy");
                else if (indexval == 3)
                    CopyTitle(szRepString, "Hostage");
                break;
            default:
                szRepString[0] = 0;
            }
            for (cp = szRepString; *cp != 0 && dst - dst_start < 128; cp++, dst++)
                *dst = *cp;
        }
    }
}

/* 1D88E0: CHudStatusBar_Draw */
int CHudStatusBar_Draw(CHudStatusBar *self, float fTime)
{
    int i;

    if (self->m_bReparseString) {
        for (i = 0; i < 2; i++) {
            self->m_pflNameColors[i] = g_ColorYellow;
            CHudStatusBar_ParseStatusString(self, i);
        }
        self->m_bReparseString = FALSE;
    }
    if (g_iUser1 > 0)
        return 0;
    /* draw the status bar lines */
    for (i = 0; i < 2; i++) {
        const char *line = self->m_szStatusBar[i];
        const wchar16 *text;
        const float *color;
        float width, height;
        int key = 1, y;

        if (!line[0])
            continue;
        if (strncmp(line, " Friend", 7) == 0 || strncmp(line, " Enemy", 6) == 0 || strncmp(line, " Hostage", 8) == 0)
            text = UI_WidenText(line);           /* already translated */
        else
            text = UI_LocalizeText(line);
        if (!g_bFontsLoaded)
            LoadFonts();
        Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), text, &width, &height, 1);
        y = 353 - (int)height * i;
        color = self->m_pflNameColors[i];
        if (color) {
            gEngfuncs.pfnDrawSetTextColor(color[0], color[1], color[2]);
            color = self->m_pflNameColors[i];
            XFont_DrawText(text, 10, 320, y, (int)((xreal)color[0] * 255), (int)((xreal)color[1] * 255), (int)((xreal)color[2] * 255), 255, 510, 1);
        } else
            XFont_DrawText(text, 10, 320, y, 255, 255, 255, 255, 510, 1);
        if (text)
            free((void *)text);
    }
    return 1;
}

/* ---- text messages ---- */
/* 1D8E80: SetLocalisedText - converts all '#' tokens of the message to the texts of titles.txt */
void SetLocalisedText(const char *msg, char *dst_buffer, int buffer_size)
{
    char *dst = dst_buffer;
    const char *src = msg;

    while (*src != 0 && buffer_size > 0) {
        if (*src == '#') {                       /* cut msg name out of string */
            const char *wordbuf = src++;
            const client_textmessage_t *clmsg;
            char *word = g_szLookupBuffer;

            while ((*src >= 'A' && *src <= 'z') || (*src >= '0' && *src <= '9'))
                *word++ = *src++;
            *word = 0;
            clmsg = gEngfuncs.pfnTextMessageGet(g_szLookupBuffer);       /* lookup msg name in titles.txt */
            if (!clmsg || !clmsg->pMessage) {
                src = wordbuf;
                *dst++ = *src++;
            } else {
                const char *wsrc;

                for (wsrc = clmsg->pMessage; *wsrc != 0; wsrc++)     /* copy string into message over the msg name */
                    *dst++ = *wsrc;
                *dst = 0;
            }
        } else {
            *dst++ = *src++;
            *dst = 0;
        }
        buffer_size--;
    }
    dst_buffer[buffer_size - 1] = 0;             /* ensure null termination */
}

/* 1D8F60: BufferedLocaliseText */
char *BufferedLocaliseText(const char *msg)
{
    SetLocalisedText(msg, g_szLocalisedText, sizeof(g_szLocalisedText));
    return g_szLocalisedText;
}

/* LookupString: simplified version of SetLocalisedText; assumes string is already in a local buffer space */
static const char *LookupString(const char *msg, int *msg_dest)
{
    if (!msg)
        return "";
    if (msg[0] == '#') {                         /* this is a message name, so look up the real message */
        const client_textmessage_t *clmsg = gEngfuncs.pfnTextMessageGet(msg + 1);

        if (!clmsg || !clmsg->pMessage)
            return msg;                          /* lookup failed, so return the original string */
        if (msg_dest && clmsg->effect < 0)       /* check to see if titles.txt info overrides msg destination: if clmsg->effect is less than 0, then clmsg->effect holds -1 * message_destination */
            *msg_dest = -clmsg->effect;
        return clmsg->pMessage;
    }
    return msg;                                  /* nothing special about this message, so just return the same string */
}

/* 1D8F80: StripEndNewlinesFromString */
void StripEndNewlinesFromString(char *str)
{
    int s = strlen_(str) - 1;

    while (str[s] == '\n' || str[s] == '\r') {
        str[s] = 0;
        s = strlen_(str) - 1;
    }
}

/* 1D8FC0: StripEndNewlineFromString */
char *StripEndNewlineFromString(char *str)
{
    int s = strlen_(str) - 1;

    if (str[s] == '\n' || str[s] == '\r')
        str[s] = 0;
    return str;
}

/* 1D8FF0: ConvertCRtoNL - converts all '\r' characters to '\n', so that the engine can deal with the properly */
char *ConvertCRtoNL(char *str)
{
    char *ch;

    for (ch = str; *ch != 0; ch++)
        if (*ch == '\r')
            *ch = '\n';
    return str;
}

/* 1D9010: CHudTextMessage_MsgFunc_TextMsg - displays a message with up to 4 arguments */
int CHudTextMessage_MsgFunc_TextMsg(int iSize, void *pbuf)
{
    int msg_dest, i;

    BEGIN_READ(pbuf, iSize);
    msg_dest = READ_BYTE();                      /* destination message of the text */
    strcpy_(g_szTextMsg[0], LookupString(READ_STRING(), &msg_dest));
    for (i = 1; i < 5; i++) {                    /* keep reading strings and using C format strings for substituting the strings into the localised text string */
        strcpy_(g_szTextMsg[i], LookupString(READ_STRING(), NULL));
        StripEndNewlinesFromString(g_szTextMsg[i]);      /* these strings are meant for subsitution into the main strings, so cull the automatic end newlines */
    }
    if (gViewPort && MenuHidesTexts())
        return 1;
    switch (msg_dest) {
    case 3:                                      /* HUD_PRINTTALK */
        if (strncmp(g_szTextMsg[0], "%s (RADIO): %s", 14) == 0) {
            UI_SetRadioText(g_szTextMsg[1], g_szTextMsg[2]);
            return 1;
        }
        /* fall through */
    case 1:                                      /* the Xbox shows everything in the middle */
    case 2:
    case 4:
        if (strncmp(g_szTextMsg[0], "%s ", 3) == 0) {
            UI_SetChatText(g_szTextMsg[1], StripEndNewlineFromString(g_szTextMsg[0] + 3));
            return 1;
        }
        sprintf(g_szTextBuffer, g_szTextMsg[0], g_szTextMsg[1], g_szTextMsg[2], g_szTextMsg[3], g_szTextMsg[4]);
        gEngfuncs.pfnCenterPrint(StripEndNewlineFromString(ConvertCRtoNL(g_szTextBuffer)));
        break;
    }
    return 1;
}

/* 1D8DF0: MsgFunc_TextMsg */
int MsgFunc_TextMsg(const char *pszName, int iSize, void *pbuf) { return CHudTextMessage_MsgFunc_TextMsg(iSize, pbuf); }

/* 1D8E00: CHudTextMessage_Init */
int CHudTextMessage_Init(CHudBase *self)
{
    HOOK_MESSAGE(TextMsg);
    CHud_AddHudElem(&gHUD, self);
    V_CHudBase_Reset(self);
    return 1;
}

/* ---- death notices ---- */
/* 1D6770: CHudDeathNotice_Init */
int MsgFunc_DeathMsg(const char *pszName, int iSize, void *pbuf);
int CHudDeathNotice_Init(CHudDeathNotice *self)
{
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    HOOK_MESSAGE(DeathMsg);
    gEngfuncs.pfnRegisterVariable("hud_deathnotice_time", "6", 0);
    return 1;
}

/* 1D67F0: CHudDeathNotice_InitHUDData */
void CHudDeathNotice_InitHUDData(CHudDeathNotice *self) { memset(rgDeathNoticeList, 0, sizeof(rgDeathNoticeList)); }

/* 1D6810: CHudDeathNotice_VidInit */
int CHudDeathNotice_VidInit(CHudDeathNotice *self)
{
    self->m_HUD_d_skull = CHud_GetSpriteIndex(&gHUD, "d_skull");
    return 1;
}

static inline void SetTextColor(const float *color)
{
    if (color)
        gEngfuncs.pfnDrawSetTextColor(color[0], color[1], color[2]);
}

/* 1D6830: CHudDeathNotice_Draw */
int CHudDeathNotice_Draw(CHudDeathNotice *self, float flTime)
{
    int i;

    for (i = 0; i < MAX_DEATHNOTICES; i++) {
        DeathNoticeItem *item = &rgDeathNoticeList[i];
        const wrect_t *rc;
        int x, y, id, r, g, b, width, height;
        xreal limit;

        if (item->iId == 0)
            break;                               /* we've gone through them all */
        if (item->flDisplayTime < flTime) {      /* display time has expired: remove the current item from the list */
            memmove(item, item + 1, sizeof(DeathNoticeItem) * (MAX_DEATHNOTICES - i));
            i--;                                 /* continue on the next item; stop the counter getting incremented */
            continue;
        }
        limit = (xreal)DEATHNOTICE_DISPLAY_TIME + gHUD.m_flTime;
        item->flDisplayTime = limit > item->flDisplayTime ? item->flDisplayTime : limit;
        if (!gViewPort || MenuHidesTexts())      /* only draw if the viewport will let me */
            continue;
        /* draw the death notice */
        y = (int)(408 / (xreal)(unsigned)g_iScreenHeight * DEATHNOTICE_TOP + 17.5f) + 20 * i + 27;
        id = item->iId == -1 ? self->m_HUD_d_skull : item->iId;
        rc = CHud_GetSpriteRect(&gHUD, id);
        gEngfuncs.pfnDrawConsoleStringLen(item->szVictim, &width, &height);
        x = 568 - width - SpriteWidth(rc);
        if (!item->iSuicide) {
            gEngfuncs.pfnDrawConsoleStringLen(item->szKiller, &width, &height);
            x += -5 - width;
            SetTextColor(item->KillerColor);     /* draw killers name */
            x = 5 + gEngfuncs.pfnDrawConsoleString(x, y + 20, item->szKiller) + x;
        }
        r = 255;
        g = 80;
        b = 0;
        if (item->iTeamKill) {                   /* display it in sickly green */
            r = 10;
            g = 240;
            b = 10;
        }
        gEngfuncs.pfnSPR_Set(CHud_GetSprite(&gHUD, id), r, g, b);        /* draw death weapon */
        rc = CHud_GetSpriteRect(&gHUD, id);
        gEngfuncs.pfnSPR_DrawAdditive(0, x + 2, y + SAFE_Y, rc);
        x += SpriteWidth(rc);
        if (!item->iNonPlayerKill) {             /* draw victims name (if it was a player that was killed) */
            SetTextColor(item->VictimColor);
            gEngfuncs.pfnDrawConsoleString(x, y + 20, item->szVictim);
        }
    }
    return 1;
}

/* a name that is wider than its place loses its end */
static void FitName(char *name)
{
    int width, height, len;

    gEngfuncs.pfnDrawConsoleStringLen(name, &width, &height);
    if (width <= g_iDeathNameWidth - g_iEllipsisWidth)
        return;
    for (len = strlen_(name); len != 0; name[len] = 0) {
        gEngfuncs.pfnDrawConsoleStringLen(name, &width, &height);
        if (width <= g_iDeathNameWidth - g_iEllipsisWidth)
            break;
        len--;
    }
    strcpy_(name + strlen_(name), g_pszEllipsis);
}

/* 1D6BD0: CHudDeathNotice_MsgFunc_DeathMsg - this message handler may be better off elsewhere */
int CHudDeathNotice_MsgFunc_DeathMsg(CHudDeathNotice *self, int iSize, void *pbuf)
{
    int killer, victim, headshot, teamkill, i, spr, localIndex, width, height;
    char killedwith[36] = "d_";
    DeathNoticeItem *item;
    const char *name;

    self->m_iFlags |= HUD_ACTIVE;
    BEGIN_READ(pbuf, iSize);
    killer = READ_BYTE();
    victim = READ_BYTE();
    headshot = READ_BYTE();
    teamkill = READ_BYTE();                      /* Xbox */
    strncat(killedwith, READ_STRING(), 32);
    if (gViewPort)
        ScorePanel_DeathMsg(gViewPort->m_pScoreBoard, killer, victim, teamkill);
    localIndex = gEngfuncs.GetLocalPlayer()->index;
    if (killer == localIndex)
        V_CPlayerStats_OnKill(g_pPlayerStats, victim, headshot != 0);
    if (victim == localIndex)
        V_CPlayerStats_OnDeath(g_pPlayerStats, killer, headshot != 0, teamkill != 0);
    CHudSpectator_DeathMessage(&gHUD.m_Spectator, victim);
    for (i = 0; i < MAX_DEATHNOTICES; i++)
        if (rgDeathNoticeList[i].iId == 0)
            break;
    if (i == MAX_DEATHNOTICES) {                 /* move the rest of the list forward to make room for this item */
        memmove(rgDeathNoticeList, rgDeathNoticeList + 1, sizeof(DeathNoticeItem) * MAX_DEATHNOTICES);
        i = MAX_DEATHNOTICES - 1;
    }
    item = &rgDeathNoticeList[i];
    if (gViewPort)
        CounterStrikeViewport_GetAllPlayersInfo(gViewPort);
    name = g_PlayerInfoList[killer].name;        /* get the Killer's name */
    if (!name)
        item->szKiller[0] = 0;
    else {
        item->KillerColor = GetClientColor(killer);
        strncpy(item->szKiller, name, 32);
        item->szKiller[31] = 0;
    }
    name = (signed char)victim == -1 ? NULL : g_PlayerInfoList[victim].name;     /* get the Victim's name; if victim is -1, the killer killed a specific, non-player object (like a sentrygun) */
    if (!name)
        item->szVictim[0] = 0;
    else {
        item->VictimColor = GetClientColor(victim);
        strncpy(item->szVictim, name, 32);
        item->szVictim[31] = 0;
    }
    if (g_iEllipsisWidth <= 0) {
        gEngfuncs.pfnDrawConsoleStringLen(g_pszEllipsis, &width, &height);
        g_iEllipsisWidth = width;
    }
    FitName(item->szKiller);
    FitName(item->szVictim);
    if ((signed char)victim == -1) {             /* is it a non-player object kill? */
        item->iNonPlayerKill = TRUE;
        strcpy_(item->szVictim, killedwith + 2); /* store the object's name in the Victim slot (skip the d_ bit) */
    } else {
        if (killer == victim || killer == 0)
            item->iSuicide = TRUE;
        if (FStrEq(killedwith, "d_teammate"))
            item->iTeamKill = TRUE;
    }
    spr = CHud_GetSpriteIndex(&gHUD, headshot ? "d_headshot" : killedwith);      /* find the sprite in the list */
    item->iId = spr;
    DEATHNOTICE_DISPLAY_TIME = (int)CVAR_GET_FLOAT_CL("hud_deathnotice_time");
    item->flDisplayTime = (xreal)DEATHNOTICE_DISPLAY_TIME + gHUD.m_flTime;
    if (item->iNonPlayerKill) {
        gEngfuncs.pfnConsolePrint(item->szKiller);
        gEngfuncs.pfnConsolePrint(" killed a ");
        gEngfuncs.pfnConsolePrint(item->szVictim);
        gEngfuncs.pfnConsolePrint("\n");
        return 1;
    }
    if (item->iSuicide) {                        /* record the death notice in the console */
        gEngfuncs.pfnConsolePrint(item->szVictim);
        gEngfuncs.pfnConsolePrint(FStrEq(killedwith, "d_world") ? " died" : " killed self");
    } else {
        if (!item->iTeamKill && headshot)
            gEngfuncs.pfnConsolePrint("*** ");
        gEngfuncs.pfnConsolePrint(item->szKiller);
        gEngfuncs.pfnConsolePrint(item->iTeamKill ? " killed his teammate " : " killed ");
        gEngfuncs.pfnConsolePrint(item->szVictim);
    }
    if (killedwith[0] && killedwith[0] > 13 && !FStrEq(killedwith, "d_world") && !item->iTeamKill) {
        gEngfuncs.pfnConsolePrint(headshot ? " with a headshot from " : " with ");
        /* replace the code names with the 'real' names */
        if (FStrEq(killedwith + 2, "egon"))
            strcpy_(killedwith, "d_gluon gun");
        if (FStrEq(killedwith + 2, "gauss"))
            strcpy_(killedwith, "d_tau cannon");
        gEngfuncs.pfnConsolePrint(killedwith + 2);       /* skip over the "d_" part */
    }
    if (headshot)
        gEngfuncs.pfnConsolePrint(" ***");
    gEngfuncs.pfnConsolePrint("\n");
    return 1;
}

/* 1D6700: MsgFunc_DeathMsg */
int MsgFunc_DeathMsg(const char *pszName, int iSize, void *pbuf) { return CHudDeathNotice_MsgFunc_DeathMsg(gHudDeathNotice, iSize, pbuf); }

/* ---- the hint for the use button (Xbox) ---- */
enum { USE_FACE_BOMBZONE = 1, USE_PLANT, USE_DEFUSE, USE_TOUCH, USE_NOTHING };   /* m_iAction; the bots' and the gamepad code read it too */

/* 1CED20: MsgFunc_UseFeedback */
int MsgFunc_UseFeedback(const char *pszName, int iSize, void *pbuf)
{
    strncpy(gHudUseIcon->m_szText, pszName, sizeof(gHudUseIcon->m_szText));
    gHudUseIcon->m_szText[sizeof(gHudUseIcon->m_szText) - 1] = 0;
    return 1;
}

/* 1CED50: CHudUseIcon_Init */
int CHudUseIcon_Init(CHudUseIcon *self)
{
    HOOK_MESSAGE(UseFeedback);
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    V_CHudBase_Reset(self);
    gEngfuncs.pfnRegisterVariable("weapon_pickupdot", "0.97", FCVAR_ARCHIVE);
    gEngfuncs.pfnRegisterVariable("weapon_pickupradius", "75.0", FCVAR_ARCHIVE);
    return 1;
}

/* 1CEDF0: CHudUseIcon_Reset */
void CHudUseIcon_Reset(CHudUseIcon *self)
{
    memset(self->m_x14, 0, 0x30);
    self->m_iFlags = HUD_ACTIVE;
    self->m_iAction = USE_NOTHING;
}

/* 1CEE20: CHudUseIcon_Draw */
int CHudUseIcon_Draw(CHudUseIcon *self, float flTime)
{
    const wchar16 *text;
    int w, h;

    if (gHudHealth->m_iHealth <= 0 || g_iUser1 || !self->m_szText[0])
        return 1;
    text = UI_LocalizeText(self->m_szText);
    w = (int)XFont_TextWidth(1, text);
    h = (int)XFont_TextHeight(1, text);
    XFont_DrawText(text, 8, (int)(((unsigned)g_iScreenWidth >> 1) - w / 2), (int)(((unsigned)g_iScreenHeight >> 1) - h * 2), 80, 80, 80, 200, g_iScreenWidth, 1);
    if (self->m_hSprite) {
        gEngfuncs.pfnSPR_Set(self->m_hSprite, 250, 0, 0);
        gEngfuncs.pfnSPR_DrawAdditive(0, 37, 29, &self->m_rc);
    }
    return 1;
}

/* 1CEF20: CHudUseIcon_Think - what would the use button do?  /129/ in the texts is the picture of the button */
void CHudUseIcon_Think(CHudUseIcon *self)
{
    static const char plant[] = "Hold down /129/ to plant the bomb.";
    const float *forward;

    if (!gpGlobals || !g_pClientGlobals) {
        self->m_iAction = USE_NOTHING;
        self->m_szText[0] = 0;
        return;
    }
    gEngfuncs.pfnAngleVectors(v_angles, g_pClientGlobals->v_forward, g_pClientGlobals->v_right, g_pClientGlobals->v_up);
    self->m_iAction = USE_NOTHING;
    self->m_szText[0] = 0;
    if (g_bClientInBombZone && CHudAmmo_HasC4(&gHUD.m_Ammo, TRUE)) {
        self->m_iAction = USE_PLANT;
        strcpy_(self->m_szText, plant);
    } else if (g_bClientInBombZone && CHudAmmo_HasC4(&gHUD.m_Ammo, FALSE) && g_pClientGlobals->v_forward[2] < -0.5f) {
        self->m_iAction = USE_FACE_BOMBZONE;
        strcpy_(self->m_szText, plant);
    } else {                                     /* the thing nearest to the middle of the view */
        vec3_t origin, mins, maxs, target, dir;
        char model[64], bestModel[64];
        float radius, bestDot = 0.7f, distance, dot;
        int index = 0, best = -1;
        byte isItem;

        radius = CVAR_GET_FLOAT_CL("weapon_pickupradius");
        while (NextUseEntity(&index, pm_localorigin, 64, origin, maxs, mins, &isItem, model, &distance)) {
            xreal minDot;
            int isHostage;

            if (g_iTrainingTeam == 1) {          /* the terrorists do not defuse or rescue */
                if (FStrEq(model, "models/w_c4.mdl") || strncmp(model, "models/hostage", 14) == 0)
                    continue;
            } else if (FStrEq(model, "models/w_backpack.mdl"))
                continue;
            isHostage = strncmp("models/hostage", model, 14) == 0;
            if (!isItem && isHostage)
                VectorSet(target, mins[0] + 10, mins[1] + 10, mins[2] + 31);
            else
                VectorCopy(origin, target);
            VectorSubtract(target, pm_localorigin, dir);
            if (isItem && sqrtl((xreal)dir[2] * dir[2] + (xreal)dir[1] * dir[1] + (xreal)dir[0] * dir[0]) > radius)
                continue;
            if (!isItem && isHostage) {
                vec3_t size = { 10, 10, 31 }, clamped;

                UTIL_ClampVectorToBox(clamped, dir, size);
                VectorCopy(clamped, dir);
            } else {
                vec3_t unit;

                Vector_Normalize(dir, unit);
                VectorCopy(unit, dir);
            }
            forward = g_pClientGlobals->v_forward;
            dot = (xreal)dir[1] * forward[1] + (xreal)dir[2] * forward[2] + (xreal)dir[0] * forward[0];
            minDot = isItem ? CVAR_GET_FLOAT_CL("weapon_pickupdot") : 0.7f;
            if (dot > minDot && FStrEq(model, "models/w_c4.mdl")) {      /* the planted bomb comes first */
                best = index;
                strcpy_(bestModel, model);
                break;
            }
            if ((dot > bestDot || best < 0) && dot > minDot) {
                best = index;
                bestDot = dot;
                strcpy_(bestModel, model);
            }
        }
        if (best >= 0) {
            if (FStrEq(bestModel, "models/w_c4.mdl")) {
                sprintf(self->m_szText, "Hold down /129/ to defuse the bomb.");
                self->m_iAction = USE_DEFUSE;
            } else {
                sprintf(self->m_szText, strncmp(bestModel, "models/hostage", 14) == 0 ? "Press /129/ to talk to the hostage."
                    : FStrEq(bestModel, "models/w_backpack.mdl") ? "Press /129/ to pick up the bomb." : "Press /129/ to pick up the weapon.");
                self->m_iAction = USE_TOUCH;
            }
        }
    }
    if (self->m_iAction == USE_NOTHING && !g_bClientInBombZone && CHudAmmo_HasC4(&gHUD.m_Ammo, TRUE)) {
        self->m_iAction = USE_PLANT;
        self->m_szText[0] = 0;
    }
    self->m_hSprite = 0;
}
