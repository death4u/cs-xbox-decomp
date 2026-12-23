/* voice_status_c2.c - who is talking: labels, icons over the heads, the buttons of the scoreboard (hlsdk game_shared/voice_status.cpp) */
#include "hud_c2.h"
#include "xmath_c2.h"
#include "../ui/vgui_c2.h"
#define VOICE_MAX_PLAYERS 17
#define MAX_VOICE_SPEAKERS 7
#define SCOREBOARD_BLINK_FREQUENCY 0.3       /* how often to blink the scoreboard icons */
#define LABEL_BORDER 2                       /* round the label */
GLOBAL(CVoiceStatus *, g_pInternalVoiceStatus);      /* 552CA0 */
GLOBAL(int, g_iBannedPlayerPrintCount);      /* 54874C */
GLOBAL(void *, CVoiceStatus_vtbl[]);         /* 361E44 */
GLOBAL(void *, CVoiceStatus_InputSignal_vtbl[]);     /* 361E18 */
GLOBAL(int, cam_thirdperson);
void CVoiceBanMgr_Construct(void *self); byte CVoiceBanMgr_Init(void *self, const char *pGameDir); void CVoiceBanMgr_Term(void *self); void CVoiceBanMgr_SaveState(void *self, const char *pGameDir);
void *CVoiceBanMgr_GetPlayerBan(void *self, const char *playerID); void CVoiceBanMgr_ForEachBannedPlayer(void *self, void (*callback)(const char *id));
byte HACK_GetPlayerUniqueID(int iPlayer, char *playerID);
char *strupr_(char *s);
double fmod(double, double);
static inline void strcat_(char *d, const char *s) { strcpy_(d + strlen_(d), s); }
void CVoiceStatus_UpdateServerState(CVoiceStatus *self, byte bForce); void CVoiceStatus_HandleVoiceMaskMsg(CVoiceStatus *self, int iSize, void *pbuf);
void CVoiceStatus_UpdateBanButton(CVoiceStatus *self, int iClient); void CVoiceStatus_RepositionLabels(CVoiceStatus *self); void CVoiceStatus_FreeBitmaps(CVoiceStatus *self); void CVoiceStatus_Destruct(CVoiceStatus *self);
/* Label::setText(const char *format, ...) */
#define Label_setTextf(label, ...) ((void (*)(void *, const char *, ...))(*(void ***)(label))[128])(label, __VA_ARGS__)
static inline int IsVoiceDebug(void) { return CVAR_GET_FLOAT_CL("voice_clientdebug") != 0; }

/* the message handlers. */
/* 1B7C60: MsgFunc_VoiceMask */
int MsgFunc_VoiceMask(const char *pszName, int iSize, void *pbuf)
{
    if (g_pInternalVoiceStatus)
        CVoiceStatus_HandleVoiceMaskMsg(g_pInternalVoiceStatus, iSize, pbuf);
    return 1;
}

/* 1B7C80: MsgFunc_ReqState */
int MsgFunc_ReqState(const char *pszName, int iSize, void *pbuf)
{
    CVoiceStatus *status = g_pInternalVoiceStatus;
    if (status) {                            /* CVoiceStatus::HandleReqStateMsg */
        if (IsVoiceDebug())
            gEngfuncs.pfnConsolePrint("CVoiceStatus::HandleReqStateMsg\n");
        CVoiceStatus_UpdateServerState(status, TRUE);
    }
    return 1;
}

/* 1B7CD0: ShowBannedCallback */
void ShowBannedCallback(const char *id)
{
    char str[256];
    sprintf(str, "Ban %d: %2x%2x%2x%2x%2x%2x%2x%2x%2x%2x%2x%2x%2x%2x%2x%2x\n", g_iBannedPlayerPrintCount++,
            id[0], id[1], id[2], id[3], id[4], id[5], id[6], id[7], id[8], id[9], id[10], id[11], id[12], id[13], id[14], id[15]);
    strupr_(str);
    gEngfuncs.pfnConsolePrint(str);
}

/* 1B7D80: ShowBanned_f */
void ShowBanned_f(void)
{
    if (!g_pInternalVoiceStatus)
        return;
    g_iBannedPlayerPrintCount = 0;
    gEngfuncs.pfnConsolePrint("------- BANNED PLAYERS -------\n");
    CVoiceBanMgr_ForEachBannedPlayer(g_pInternalVoiceStatus->m_BanMgr, ShowBannedCallback);
    gEngfuncs.pfnConsolePrint("------------------------------\n");
}

/* 1B7DD0: CVoiceStatus_Construct */
CVoiceStatus *CVoiceStatus_Construct(CVoiceStatus *self)
{
    self->vtbl = CVoiceStatus_vtbl;
    self->vtblInputSignal = CVoiceStatus_InputSignal_vtbl;
    self->m_VoicePlayers = self->m_AudiblePlayers = self->m_VoiceEnabledPlayers = self->m_ServerBannedPlayers = 0;
    CVoiceBanMgr_Construct(self->m_BanMgr);
    self->m_HeadIconPlayers = 0;
    self->m_bBanMgrInitialized = FALSE;
    self->m_LastUpdateServerState = 0;
    self->m_pSpeakerLabelIcon = NULL;
    self->m_pScoreboardNeverSpoken = NULL;
    self->m_pScoreboardNotSpeaking = NULL;
    self->m_pScoreboardSpeaking = NULL;
    self->m_pScoreboardSpeaking2 = NULL;
    self->m_pScoreboardSquelch = NULL;
    self->m_pScoreboardBanned = NULL;
    self->m_pLocalBitmap = NULL;
    self->m_pAckBitmap = NULL;
    self->m_bTalking = self->m_bServerAcked = FALSE;
    memset(self->m_pBanButtons, 0, sizeof(self->m_pBanButtons));
    self->m_pParentPanel = NULL;
    self->m_pchGameDir = NULL;
    self->m_bServerModEnable = -1;
    return self;
}

/* 1B7E80: CVoiceStatus_ScalarDeletingDtor */
void *CVoiceStatus_ScalarDeletingDtor(CVoiceStatus *self, int flags)
{
    CVoiceStatus_Destruct(self);
    if (flags & 1 && self) free(self);
    return self;
}

/* 1B7EB0: CVoiceStatus_Destruct */
void CVoiceStatus_Destruct(CVoiceStatus *self)
{
    int i;
    self->vtbl = CVoiceStatus_vtbl;
    self->vtblInputSignal = CVoiceStatus_InputSignal_vtbl;
    g_pInternalVoiceStatus = NULL;
    for (i = 0; i < MAX_VOICE_SPEAKERS; i++) {
        CVoiceLabel *label = &self->m_Labels[i];
        if (label->m_pLabel) free(label->m_pLabel);
        label->m_pLabel = NULL;
        if (label->m_pIcon) free(label->m_pIcon);
        label->m_pIcon = NULL;
        if (label->m_pBackground) free(label->m_pBackground);
        label->m_pBackground = NULL;
    }
    if (self->m_pLocalLabel) free(self->m_pLocalLabel);
    self->m_pLocalLabel = NULL;
    CVoiceStatus_FreeBitmaps(self);
    if (self->m_pchGameDir) {
        if (self->m_bBanMgrInitialized)
            CVoiceBanMgr_SaveState(self->m_BanMgr, self->m_pchGameDir);
        free(self->m_pchGameDir);
    }
    CVoiceBanMgr_Term(self->m_BanMgr);
}

static inline ImagePanel *newImagePanel(void)
{
    ImagePanel *panel = malloc(sizeof(ImagePanel));
    if (!panel) return NULL;
    Panel_Construct(panel, 0, 0, 64, 64);
    panel->vtbl = ImagePanel_vtbl;
    panel->_image = NULL;
    ((void (THISCALL *)(void *))ImagePanel_vtbl[12])(panel);      /* repaint */
    return panel;
}

/* 1B7FA0: CVoiceStatus_Init - before HUD_VidInit; pParentPanel: where the labels go */
int CVoiceStatus_Init(CVoiceStatus *self, IVoiceStatusHelper *pHelper, Panel **pParentPanel)
{
    int i;
    self->m_VoiceHeadModel = 0;
    memset(self->m_flTalkTime, 0, sizeof(self->m_flTalkTime));
    self->m_pLinger = CVAR_CREATE("voice_icon_linger", "0.4", FCVAR_ARCHIVE);
    CVAR_CREATE("voice_modenable", "1", FCVAR_ARCHIVE);      /* setup the voice_modenable cvar */
    CVAR_CREATE("voice_clientdebug", "0", 0);
    gEngfuncs.pfnAddCommand("voice_showbanned", ShowBanned_f);
    if (gEngfuncs.pfnGetGameDirectory()) {
        CVoiceBanMgr_Init(self->m_BanMgr, gEngfuncs.pfnGetGameDirectory());
        self->m_bBanMgrInitialized = TRUE;
    }
    g_pInternalVoiceStatus = self;
    self->m_BlinkTimer = 0;
    memset(self->m_Labels, 0, sizeof(self->m_Labels));
    for (i = 0; i < MAX_VOICE_SPEAKERS; i++) {
        CVoiceLabel *pLabel = &self->m_Labels[i];
        pLabel->m_pBackground = newLabel("", 1);
        pLabel->m_pLabel = newLabel("", 1);
        if (pLabel->m_pLabel) {
            V_Panel_setVisible(pLabel->m_pLabel, TRUE);
            V_Label_setFont_Scheme(pLabel->m_pLabel, sf_primary2);
            V_Label_setTextAlignment(pLabel->m_pLabel, a_east);
            V_Label_setContentAlignment(pLabel->m_pLabel, a_east);
            V_Panel_setParent(pLabel->m_pLabel, pLabel->m_pBackground);
        }
        pLabel->m_pIcon = newImagePanel();
        if (pLabel->m_pIcon) {
            V_Panel_setVisible(pLabel->m_pIcon, TRUE);
            V_Panel_setParent(pLabel->m_pIcon, pLabel->m_pBackground);
        }
        pLabel->m_clientindex = -1;
    }
    self->m_pLocalLabel = newImagePanel();
    self->m_bInSquelchMode = FALSE;
    self->m_pHelper = pHelper;
    self->m_pParentPanel = pParentPanel;
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    self->m_iFlags = HUD_ACTIVE;
    gEngfuncs.pfnHookUserMsg("VoiceMask", MsgFunc_VoiceMask);
    gEngfuncs.pfnHookUserMsg("ReqState", MsgFunc_ReqState);

    /* cache the game directory for use when we shut down */
    {
        const char *pchGameDirT = gEngfuncs.pfnGetGameDirectory();
        self->m_pchGameDir = malloc(strlen_(pchGameDirT) + 1);
        strcpy_(self->m_pchGameDir, pchGameDirT);
    }
    return 1;
}

/* 1B82E0: CVoiceStatus_VidInit - the bitmaps of the PC version are not loaded, only the sprite over the heads */
int CVoiceStatus_VidInit(CVoiceStatus *self)
{
    if (!self->m_VoiceHeadModel)
        self->m_VoiceHeadModel = gEngfuncs.pfnSPR_Load("sprites/voiceicon.spr");
    return 1;
}

/* 1B8310: CVoiceStatus_Frame */
void CVoiceStatus_Frame(CVoiceStatus *self, double frametime)
{
    int i;
    /* check server banned players once per second */
    if ((xreal)gEngfuncs.GetClientTime() - self->m_LastUpdateServerState > 1)
        CVoiceStatus_UpdateServerState(self, FALSE);
    self->m_BlinkTimer += frametime;
    if (V_IVoiceStatusHelper_CanShowSpeakerLabels(self->m_pHelper)) {        /* update speaker labels */
        for (i = 0; i < MAX_VOICE_SPEAKERS; i++)
            V_Panel_setVisible(self->m_Labels[i].m_pBackground, self->m_Labels[i].m_clientindex != -1);
    } else {
        for (i = 0; i < MAX_VOICE_SPEAKERS; i++)
            V_Panel_setVisible(self->m_Labels[i].m_pBackground, FALSE);
    }
    for (i = 0; i < VOICE_MAX_PLAYERS; i++)
        CVoiceStatus_UpdateBanButton(self, i);
}

/* 1B83B0: CVoiceStatus_CreateEntities - an icon above the head of each player who is or was just talking */
void CVoiceStatus_CreateEntities(CVoiceStatus *self)
{
    int i, iOutModel = 0;
    cl_entity_t *localPlayer;
    if (!self->m_VoiceHeadModel)
        return;
    localPlayer = gEngfuncs.GetLocalPlayer();
    for (i = 0; i < VOICE_MAX_PLAYERS; i++) {
        extra_player_info_t *info = &g_PlayerExtraInfo[i + 1];
        cl_entity_t *pClient, *pEnt;
        float end = (xreal)self->m_pLinger->value + self->m_flTalkTime[i];
        if (!(gEngfuncs.GetClientTime() < end)) {
            if (self->m_HeadIconPlayers & 1u << i) {         /* he flashes no more on the radar */
                info->radarflash = -1;
                info->radarflashon = 0;
                info->radarflashes = 0;
                self->m_HeadIconPlayers &= ~(1u << i);
            }
            info->m_x48 = 0;
            continue;
        }
        pClient = gEngfuncs.GetEntityByIndex(i + 1);
        /* don't show an icon if the player is not in our PVS */
        if (!pClient || pClient->curstate.messagenum < localPlayer->curstate.messagenum)
            continue;
        /* don't show an icon for dead or spectating players (ie: invisible entities) */
        if (pClient->curstate.effects & EF_NODRAW)
            continue;
        /* don't show an icon for the local player unless we're in thirdperson mode */
        if (pClient == localPlayer && !cam_thirdperson)
            continue;
        if (!(self->m_HeadIconPlayers & 1u << i)) {
            self->m_HeadIconPlayers |= 1u << i;
            info->radarflash = gHUD.m_flTime;
            info->radarflashon = 1;
            info->radarflashes = 99999;
        }
        pEnt = (cl_entity_t *)self->m_VoiceHeadModels[iOutModel];
        iOutModel++;
        memset(pEnt, 0, sizeof(cl_entity_t));
        pEnt->curstate.rendermode = kRenderTransAdd;
        pEnt->curstate.renderamt = 255;
        pEnt->baseline.renderamt = 255;
        pEnt->curstate.renderfx = 14 /* kRenderFxNoDissipation */;
        pEnt->curstate.framerate = 1;
        pEnt->curstate.frame = 0;
        pEnt->model = (model_t *)gEngfuncs.GetSpritePointer(self->m_VoiceHeadModel);
        VectorClear(pEnt->angles);
        pEnt->curstate.scale = 0.5f;
        pEnt->origin[0] = pClient->origin[0];
        pEnt->origin[1] = pClient->origin[1];
        pEnt->origin[2] = pClient->origin[2] + 45;
        gEngfuncs.CL_CreateVisibleEntity(0 /* ET_NORMAL */, pEnt);   /* tell the engine */
    }
}

/* 1B8E00: CVoiceStatus_FindVoiceLabel - find the label of a client, or a free one (-1) */
CVoiceLabel *CVoiceStatus_FindVoiceLabel(CVoiceStatus *self, int clientindex)
{
    int i;
    for (i = 0; i < MAX_VOICE_SPEAKERS; i++)
        if (self->m_Labels[i].m_clientindex == clientindex)
            return &self->m_Labels[i];
    return NULL;
}

/* 1B8E30: CVoiceStatus_GetFreeVoiceLabel */
CVoiceLabel *CVoiceStatus_GetFreeVoiceLabel(CVoiceStatus *self)
{
    int i;
    for (i = 0; i < MAX_VOICE_SPEAKERS; i++)
        if (self->m_Labels[i].m_clientindex == -1)
            return &self->m_Labels[i];
    return NULL;
}

/* 1B85F0: CVoiceStatus_UpdateSpeakerStatus - entindex -1: we talk; -2: the server heard us */
void CVoiceStatus_UpdateSpeakerStatus(CVoiceStatus *self, int entindex, int bTalking)
{
    int iClient;
    CVoiceLabel *pLabel;
    if (!self->m_pParentPanel || !*self->m_pParentPanel)
        return;
    if (IsVoiceDebug()) {
        char msg[256];
        _snprintf(msg, sizeof(msg), "CVoiceStatus::UpdateSpeakerStatus: ent %d talking = %d\n", entindex, bTalking);
        gEngfuncs.pfnConsolePrint(msg);
    }
    if (entindex == -1) {                    /* is it the local player talking? */
        self->m_bTalking = bTalking != 0;
        if (bTalking)                        /* enable voice for them automatically if they try to talk */
            gEngfuncs.pfnClientCmd("voice_modenable 1");
    } else if (entindex == -2)
        self->m_bServerAcked = bTalking != 0;
    else if (entindex >= 0 && entindex <= VOICE_MAX_PLAYERS) {
        iClient = entindex - 1;
        if (iClient < 0)
            return;
        pLabel = CVoiceStatus_FindVoiceLabel(self, iClient);
        if (bTalking) {
            self->m_VoicePlayers |= 1u << iClient;
            self->m_VoiceEnabledPlayers |= 1u << iClient;
            if (!pLabel && (pLabel = CVoiceStatus_GetFreeVoiceLabel(self))) {        /* if we don't have a label for this guy yet, then create one */
                hud_player_info_t info;
                char paddedName[512];
                int color[3];
                memset(&info, 0, sizeof(info));      /* get the name from the engine */
                gEngfuncs.pfnGetPlayerInfo(entindex, &info);
                _snprintf(paddedName, sizeof(paddedName), "%s   ", info.name);
                V_IVoiceStatusHelper_GetPlayerTextColor(self->m_pHelper, entindex, color);
                if (pLabel->m_pBackground) {
                    V_Panel_setBgColor_RGBA(pLabel->m_pBackground, color[0], color[1], color[2], 135);
                    V_Panel_setParent(pLabel->m_pBackground, *self->m_pParentPanel);
                    V_Panel_setVisible(pLabel->m_pBackground, V_IVoiceStatusHelper_CanShowSpeakerLabels(self->m_pHelper));
                }
                if (pLabel->m_pLabel) {
                    V_Panel_setFgColor_RGBA(pLabel->m_pLabel, 255, 255, 255, 0);
                    V_Panel_setBgColor_RGBA(pLabel->m_pLabel, 0, 0, 0, 255);
                    Label_setTextf(pLabel->m_pLabel, paddedName);
                }
                pLabel->m_clientindex = iClient;
            }
        } else {
            self->m_VoicePlayers &= ~(1u << iClient);
            if (pLabel) {                    /* if we have a label for this guy, kill it */
                V_Panel_setVisible(pLabel->m_pBackground, FALSE);
                pLabel->m_clientindex = -1;
            }
        }
    }
    CVoiceStatus_RepositionLabels(self);
}

/* 1B8850: CVoiceStatus_UpdateServerState - tells the server whom we do not want to hear */
void CVoiceStatus_UpdateServerState(CVoiceStatus *self, byte bForce)
{
    char msg[256], str[2048], numStr[512];
    unsigned banMask = 0, serverBanMask = 0, i;
    int bCVarModEnable;
    byte bChange = FALSE;
    /* can't do anything when we're not in a level */
    if (gEngfuncs.pfnGetLevelName()[0] == 0) {
        if (IsVoiceDebug())
            gEngfuncs.pfnConsolePrint("CVoiceStatus::UpdateServerState: pLevelName[0]==0\n");
        return;
    }
    bCVarModEnable = CVAR_GET_FLOAT_CL("voice_modenable") != 0;
    if (bForce || self->m_bServerModEnable != bCVarModEnable) {
        self->m_bServerModEnable = bCVarModEnable;
        _snprintf(msg, sizeof(msg), "VModEnable %d", self->m_bServerModEnable);
        gEngfuncs.pfnServerCmd(msg);
        if (IsVoiceDebug()) {
            sprintf(str, "CVoiceStatus::UpdateServerState: Sending '%s'\n", msg);
            gEngfuncs.pfnConsolePrint(str);
        }
    }

    {
        char cmd[2048];
        sprintf(cmd, "vban");
        for (i = 0; i < 32; i++) {           /* build a string with all the players that are banned */
            char playerID[16];
            if (!gEngfuncs.GetPlayerUniqueID(i + 1, playerID))
                continue;
            if (CVoiceBanMgr_GetPlayerBan(self->m_BanMgr, playerID))
                banMask |= 1u << i;
            if (self->m_ServerBannedPlayers & 1u << i)
                serverBanMask |= 1u << i;
        }
        if (serverBanMask != banMask)
            bChange = TRUE;
        sprintf(numStr, " %x", banMask);     /* ok, the server needs to be updated */
        strcat_(cmd, numStr);
        if (bChange || bForce) {
            if (IsVoiceDebug()) {
                sprintf(str, "CVoiceStatus::UpdateServerState: Sending '%s'\n", cmd);
                gEngfuncs.pfnConsolePrint(str);
            }
            gEngfuncs.pfnServerCmdUnreliable(cmd);   /* tell the server.. */
        } else if (IsVoiceDebug())
            gEngfuncs.pfnConsolePrint("CVoiceStatus::UpdateServerState: no change\n");
    }
    self->m_LastUpdateServerState = gEngfuncs.GetClientTime();
}

/* 1B8B00: CVoiceStatus_UpdateBanButton */
void CVoiceStatus_UpdateBanButton(CVoiceStatus *self, int iClient)
{
    Label *pPanel = self->m_pBanButtons[iClient];
    char playerID[16];
    byte bBlink;
    int bTalking, bNeverSpoken;
    if (!pPanel)
        return;
    if (!HACK_GetPlayerUniqueID(iClient + 1, playerID))
        return;
    /* figure out if it's blinking or not */
    bBlink = fmod(self->m_BlinkTimer, SCOREBOARD_BLINK_FREQUENCY * 2) < SCOREBOARD_BLINK_FREQUENCY;
    bTalking = (self->m_VoicePlayers & 1u << iClient) != 0;
    bNeverSpoken = !(self->m_VoiceEnabledPlayers & 1u << iClient);
    if (CVoiceBanMgr_GetPlayerBan(self->m_BanMgr, playerID))         /* get the appropriate image to display on the panel */
        V_Label_setImage(pPanel, self->m_pScoreboardBanned);
    else if (bTalking) {
        V_Label_setImage(pPanel, bBlink ? self->m_pScoreboardSpeaking2 : self->m_pScoreboardSpeaking);
        V_Panel_setFgColor_RGBA(pPanel, 255, 170, 0, 1);
    } else if (bNeverSpoken) {
        V_Label_setImage(pPanel, self->m_pScoreboardNeverSpoken);
        V_Panel_setFgColor_RGBA(pPanel, 100, 100, 100, 1);
    } else
        V_Label_setImage(pPanel, self->m_pScoreboardNotSpeaking);
}

/* 1B8C80: CVoiceStatus_HandleVoiceMaskMsg */
void CVoiceStatus_HandleVoiceMaskMsg(CVoiceStatus *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_AudiblePlayers = READ_LONG();
    self->m_ServerBannedPlayers = READ_LONG();
    if (IsVoiceDebug()) {
        char str[256];
        gEngfuncs.pfnConsolePrint("CVoiceStatus::HandleVoiceMaskMsg\n");
        sprintf(str, "    - m_AudiblePlayers[%d] = %lu\n", 0, (unsigned long)self->m_AudiblePlayers);
        gEngfuncs.pfnConsolePrint(str);
        sprintf(str, "    - m_ServerBannedPlayers[%d] = %lu\n", 0, (unsigned long)self->m_ServerBannedPlayers);
        gEngfuncs.pfnConsolePrint(str);
    }
    self->m_bServerModEnable = READ_BYTE();
}

/* 1B8E60: CVoiceStatus_RepositionLabels */
void CVoiceStatus_RepositionLabels(CVoiceStatus *self)
{
    int i, y = 204, iconWide = 8, iconTall = 8;      /* start at the middle of the right side */
    if (self->m_pSpeakerLabelIcon)
        V_Image_getSize(self->m_pSpeakerLabelIcon, &iconWide, &iconTall);
    /* reposition active labels */
    for (i = 0; i < MAX_VOICE_SPEAKERS; i++) {
        CVoiceLabel *pLabel = &self->m_Labels[i];
        if (pLabel->m_clientindex == -1 || !pLabel->m_pLabel) {
            if (pLabel->m_pBackground)
                V_Panel_setVisible(pLabel->m_pBackground, FALSE);
            continue;
        }
        int textWide, textTall, bgWide, bgTall, iconTop;
        V_Label_getContentSize(pLabel->m_pLabel, &textWide, &textTall);
        /* don't let it stretch too far across their screen */
        if (textWide > 544 * 2 / 3)
            textWide = 544 * 2 / 3;
        /* setup the background label to fit everything in */
        bgWide = textWide + iconWide + LABEL_BORDER * 3;
        bgTall = (textTall > iconTall ? textTall : iconTall) + LABEL_BORDER * 2;
        V_Panel_setBounds(pLabel->m_pBackground, 544 - bgWide - 8, y, bgWide, bgTall);
        /* put the text at the left, and the icon at the right */
        V_Panel_setBounds(pLabel->m_pLabel, LABEL_BORDER, (bgTall - textTall) / 2, textWide, textTall);
        iconTop = (bgTall - iconTall) / 2;
        if (pLabel->m_pIcon) {
            V_ImagePanel_setImage(pLabel->m_pIcon, self->m_pSpeakerLabelIcon);
            V_Panel_setBounds(pLabel->m_pIcon, LABEL_BORDER + textWide + LABEL_BORDER, iconTop, iconWide, iconTall);
        }
        y += bgTall + 2;
    }

    if (self->m_pLocalBitmap && self->m_pAckBitmap && self->m_pLocalLabel && (self->m_bTalking || self->m_bServerAcked)) {
        int sizeX, sizeY, height;
        V_Panel_setParent(self->m_pLocalLabel, *self->m_pParentPanel);
        V_Panel_setVisible(self->m_pLocalLabel, TRUE);
        if (self->m_bServerAcked && IsVoiceDebug())
            V_ImagePanel_setImage(self->m_pLocalLabel, self->m_pAckBitmap);
        else
            V_ImagePanel_setImage(self->m_pLocalLabel, self->m_pLocalBitmap);
        V_Image_getSize(self->m_pLocalBitmap, &sizeX, &sizeY);
        height = V_IVoiceStatusHelper_GetAckIconHeight(self->m_pHelper);
        V_Panel_setPos(self->m_pLocalLabel, 544 - sizeX - 10, height - sizeY);
    } else
        V_Panel_setVisible(self->m_pLocalLabel, FALSE);
}

static inline void FreeImage(Image **image)
{
    if (*image) free(*image);
    *image = NULL;
}

/* 1B90C0: CVoiceStatus_FreeBitmaps */
void CVoiceStatus_FreeBitmaps(CVoiceStatus *self)
{
    int i;
    FreeImage(&self->m_pLocalBitmap);        /* delete all the images we have loaded */
    FreeImage(&self->m_pAckBitmap);
    FreeImage(&self->m_pSpeakerLabelIcon);
    FreeImage(&self->m_pScoreboardNeverSpoken);
    FreeImage(&self->m_pScoreboardNotSpeaking);
    FreeImage(&self->m_pScoreboardSpeaking);
    FreeImage(&self->m_pScoreboardSpeaking2);
    FreeImage(&self->m_pScoreboardSquelch);
    FreeImage(&self->m_pScoreboardBanned);
    for (i = 0; i < VOICE_MAX_PLAYERS; i++)  /* clear references to the images in panels */
        if (self->m_pBanButtons[i])
            V_Label_setImage(self->m_pBanButtons[i], NULL);
    if (self->m_pLocalLabel)
        V_ImagePanel_setImage(self->m_pLocalLabel, NULL);
}
