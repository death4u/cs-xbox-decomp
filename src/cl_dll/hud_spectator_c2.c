/* hud_spectator_c2.c - watching a match: the modes of the camera, the messages of the director, the overview map (hlsdk cl_dll/hud_spectator.cpp) */
#include "hud_c2.h"
#include "ref_params_c2.h"
#include "xmath_c2.h"
#define DRC_FLAG_DRAMATIC (1 << 5)
#define DRC_FLAG_FINAL (1 << 9)
#define SPECTATOR_WAIT_TIME 0.2
#define MAX_OVERVIEW_ENTITIES 128
#define MAX_SPEC_HUD_MESSAGES 8
#define SPEC_HUD_MESSAGE_LENGTH 128
enum { DRC_CMD_NONE, DRC_CMD_START, DRC_CMD_EVENT_, DRC_CMD_MODE, DRC_CMD_CAMERA, DRC_CMD_TIMESCALE, DRC_CMD_MESSAGE, DRC_CMD_SOUND, DRC_CMD_STATUS, DRC_CMD_BANNER, DRC_CMD_FADE, DRC_CMD_SHAKE, DRC_CMD_STUFFTEXT };
enum { TRI_NONE = 1, TRI_TRIANGLES = 0, TRI_QUADS = 2 };
#define XPROJECT(x) ((1.0f + (x)) * 272.0f)
#define YPROJECT(y) ((1.0f - (y)) * 204.0f)
typedef void (*SetCrosshairFn)(int hspr, wrect_t rc, int r, int g, int b);
GLOBAL(int, iJumpSpectator);                 /* 5D8EBC: put the camera to vJumpOrigin */
GLOBAL(vec3_t, vJumpOrigin); GLOBAL(vec3_t, vJumpAngles);
GLOBAL(vec3_t, vec3_origin_cl);              /* 552F14 */
GLOBAL(vec3_t, v_origin); GLOBAL(vec3_t, v_angles); GLOBAL(vec3_t, v_cl_angles); GLOBAL(int, v_resetCamera);
GLOBAL(wrect_t, nullrc);                     /* 5D0DF8 */
GLOBAL(char, g_szLocalisedText[1024]);       /* 5C9870 */
GLOBAL(CVoiceStatus, g_ClientVoiceMgr);
GLOBAL(int, g_iPlayerClass);                 /* 54873C */
void V_GetChasePos(int target, float *cl_angles, float *origin, float *angles);
void V_GetInEyePos(int target, float *origin, float *angles);
void ScorePanel_Open(void *self); void SpectatorPanel_ShowMenu(void *self, int isVisible); void SpectatorPanel_EnableInsetView(void *self); void CImageLabel_LoadImage(void *self, const char *pImageName);
void CounterStrikeViewport_UpdateSpectatorPanel(CounterStrikeViewport *self); void CounterStrikeViewport_ShowVGUIMenu(CounterStrikeViewport *self, int iMenu); void CounterStrikeViewport_GetAllPlayersInfo(CounterStrikeViewport *self);
void CounterStrikeViewport_ShowDuckMessage(const char *text);
void SetLocalisedText(const char *msg, char *dst_buffer, int buffer_size); char *BufferedLocaliseText(const char *msg);
int CHud_MsgFunc_ResetHUD(CHud *self); int CHud_MsgFunc_InitHUD(CHud *self); void CHudMessage_MessageAdd(void *self, client_textmessage_t *msg);
void UTIL_StringToVector(float *pVector, const char *pString); float *GetClientColor(int clientIndex); void AngleMatrix_cl(const float *angles, float (*matrix)[4]);
void LoadScreen_WriteHighPoint(void);
float READ_FLOAT(void); float READ_COORD(void); long atol(const char *);
void CHudSpectator_SetModes(CHudSpectator *self, int iNewMainMode, int iNewInsetMode);
void CHudSpectator_FindNextPlayer(CHudSpectator *self, byte bReverse);
byte CHudSpectator_AddOverviewEntityToList(CHudSpectator *self, int sprite, cl_entity_t *ent, double killTime);

/* the commands.  1A8020: SpectatorMode_f */
void SpectatorMode_f(void)
{
    if (gEngfuncs.Cmd_Argc() <= 1) {
        gEngfuncs.Con_Printf("usage:  spec_mode <Main Mode> [<Inset Mode>]\n");
        return;
    }
    /* SetModes() will decide if command is executed on server or local */
    if (gEngfuncs.Cmd_Argc() == 2)
        CHudSpectator_SetModes(&gHUD.m_Spectator, atol(gEngfuncs.Cmd_Argv(1)), -1);
    else if (gEngfuncs.Cmd_Argc() == 3) {
        int iInsetMode = atol(gEngfuncs.Cmd_Argv(2));
        CHudSpectator_SetModes(&gHUD.m_Spectator, atol(gEngfuncs.Cmd_Argv(1)), iInsetMode);
    }
}

/* 1A8090: SpectatorSpray_f */
void SpectatorSpray_f(void)
{
    vec3_t forward;
    char string[128];
    int i;
    pmtrace_t *trace;
    if (!gEngfuncs.IsSpectateOnly())
        return;
    gEngfuncs.pfnAngleVectors(v_angles, forward, NULL, NULL);
    for (i = 0; i < 3; i++) forward[i] = (xreal)forward[i] * 128 + v_origin[i];
    trace = gEngfuncs.PM_TraceLine(v_origin, forward, 1 /* PM_TRACELINE_ANYVISIBLE */, 2, -1);
    if (trace->fraction != 1.0) {
        sprintf(string, "drc_spray %.2f %.2f %.2f %i", trace->endpos[0], trace->endpos[1], trace->endpos[2], trace->ent);
        gEngfuncs.pfnServerCmd(string);
    }
}

/* 1A8190: SpectatorHelp_f */
void SpectatorHelp_f(void)
{
    if (gViewPort)
        CounterStrikeViewport_ShowVGUIMenu(gViewPort, 9 /* MENU_SPECHELP */);
    else {
        const char *text = g_szLocalisedText;
        SetLocalisedText("#Spec_Help_Text", g_szLocalisedText, sizeof(g_szLocalisedText));
        for (; *text; text++)
            if (*text != 13)
                gEngfuncs.Con_Printf("%c", *text);
    }
}

/* 1A81F0: SpectatorMenu_f */
void SpectatorMenu_f(void)
{
    if (gEngfuncs.Cmd_Argc() <= 1) {
        gEngfuncs.Con_Printf("usage:  spec_menu <0|1>\n");
        return;
    }
    int bShow = atol(gEngfuncs.Cmd_Argv(1)) != 0;
    SpectatorPanel_ShowMenu(gViewPort->m_pSpectatorPanel, bShow);
}

/* 1A8240: ToggleScores_f */
void ToggleScores_f(void)
{
    if (!gViewPort)
        return;
    if (gViewPort->m_pScoreBoard && V_Panel_isVisible(gViewPort->m_pScoreBoard)) {
        if (gHUD.m_iIntermission)            /* prevent removal of scoreboard during intermission */
            return;
        V_Panel_setVisible(gViewPort->m_pScoreBoard, FALSE);
        g_ClientVoiceMgr.m_bInSquelchMode = FALSE;
        V_IVoiceStatusHelper_UpdateCursorState(g_ClientVoiceMgr.m_pHelper);
    } else if (gViewPort->m_pScoreBoard && gEngfuncs.GetMaxClients() > 1)    /* no scoreboard in single-player */
        ScorePanel_Open(gViewPort->m_pScoreBoard);
}

/* 1A82C0: CHudSpectator_Init */
int CHudSpectator_Init(CHudSpectator *self)
{
    CHud_AddHudElem(&gHUD, (CHudBase *)self);
    self->m_iFlags |= HUD_ACTIVE;
    self->m_flNextObserverInput = 0.0f;
    self->m_zoomDelta = 0.0f;
    self->m_moveDelta = 0.0f;
    self->m_chatEnabled = 0;
    iJumpSpectator = 0;
    memset(&self->m_OverviewData, 0, sizeof(self->m_OverviewData));
    memset(&self->m_OverviewEntities, 0, sizeof(self->m_OverviewEntities));
    self->m_lastPrimaryObject = self->m_lastSecondaryObject = 0;

    gEngfuncs.pfnAddCommand("spec_mode", SpectatorMode_f);
    gEngfuncs.pfnAddCommand("spec_decal", SpectatorSpray_f);
    gEngfuncs.pfnAddCommand("spec_help", SpectatorHelp_f);
    gEngfuncs.pfnAddCommand("spec_menu", SpectatorMenu_f);
    gEngfuncs.pfnAddCommand("togglescores", ToggleScores_f);

    self->m_drawnames = CVAR_CREATE("spec_drawnames", "1", 0);
    self->m_drawcone = CVAR_CREATE("spec_drawcone", "1", 0);
    self->m_drawstatus = CVAR_CREATE("spec_drawstatus", "1", 0);
    self->m_autoDirector = CVAR_CREATE("spec_autodirector", "1", 0);
    self->m_pip = CVAR_CREATE("spec_pip", "1", 0);
    if (!self->m_drawnames || !self->m_drawcone || !self->m_drawstatus || !self->m_autoDirector || !self->m_pip) {
        gEngfuncs.Con_Printf("ERROR! Couldn't register all spectator variables.\n");
        return 0;
    }
    return 1;
}

/* 1A8470: UTIL_FindEntityInMap - the position and the angles of the first entity of a class in the entity lump of the map */
int UTIL_FindEntityInMap(const char *name, float *origin, float *angle)
{
    int n, found = 0;
    char keyname[256], token[1024];
    char *data;
    cl_entity_t *pEnt = gEngfuncs.GetEntityByIndex(0);       /* get world model */
    if (!pEnt || !pEnt->model)
        return 0;
    data = ((hud_model_t *)pEnt->model)->entities;
    while (data) {
        data = gEngfuncs.COM_ParseFile(data, token);
        if (token[0] == '}' || token[0] == 0)
            break;
        if (!data) {
            gEngfuncs.Con_DPrintf("UTIL_FindEntityInMap: EOF without closing brace\n");
            return 0;
        }
        if (token[0] != '{') {
            gEngfuncs.Con_DPrintf("UTIL_FindEntityInMap: expected {\n");
            return 0;
        }
        for (;;) {                           /* we parse the first { now parse entities properties */
            data = gEngfuncs.COM_ParseFile(data, token);     /* parse key */
            if (token[0] == '}')
                break;                       /* finish parsing this entity */
            if (!data) {
                gEngfuncs.Con_DPrintf("UTIL_FindEntityInMap: EOF without closing brace\n");
                return 0;
            }
            strcpy_(keyname, token);
            n = strlen_(keyname);
            while (n && keyname[n - 1] == ' ')       /* another hack to fix keynames with trailing spaces */
                keyname[--n] = 0;

            data = gEngfuncs.COM_ParseFile(data, token);     /* parse value */
            if (!data) {
                gEngfuncs.Con_DPrintf("UTIL_FindEntityInMap: EOF without closing brace\n");
                return 0;
            }
            if (token[0] == '}') {
                gEngfuncs.Con_DPrintf("UTIL_FindEntityInMap: closing brace without data");
                return 0;
            }
            if (!strcmp_(keyname, "classname") && !strcmp_(token, name))
                found = 1;                   /* that's our entity */
            if (!strcmp_(keyname, "angle")) {
                xreal y = atof(token);
                if (y >= 0) {
                    angle[0] = 0.0f;
                    angle[1] = y;
                } else {
                    angle[0] = (int)y == -1 ? -90.0f : 90.0f;
                    angle[1] = 0.0f;
                }
                angle[2] = 0.0f;
            }
            if (!strcmp_(keyname, "angles"))
                UTIL_StringToVector(angle, token);
            if (!strcmp_(keyname, "origin"))
                UTIL_StringToVector(origin, token);
        }
        if (found)
            return 1;
    }
    return 0;                                /* we search all entities, but didn't found the correct */
}

/* 1A8740: CHudSpectator_SetSpectatorStartPosition */
void CHudSpectator_SetSpectatorStartPosition(CHudSpectator *self)
{
    /* search for info_player start */
    if (!UTIL_FindEntityInMap("trigger_camera", self->m_cameraOrigin, self->m_cameraAngles) &&
        !UTIL_FindEntityInMap("info_player_start", self->m_cameraOrigin, self->m_cameraAngles) &&
        !UTIL_FindEntityInMap("info_player_deathmatch", self->m_cameraOrigin, self->m_cameraAngles) &&
        !UTIL_FindEntityInMap("info_player_coop", self->m_cameraOrigin, self->m_cameraAngles)) {
        VectorCopy(vec3_origin_cl, self->m_cameraOrigin);    /* jump to 0,0,0 if no better position was found */
        VectorCopy(vec3_origin_cl, self->m_cameraAngles);
    }
    VectorCopy(self->m_cameraOrigin, vJumpOrigin);
    VectorCopy(self->m_cameraAngles, vJumpAngles);
    iJumpSpectator = 1;                      /* jump anyway */
}

/* 1A8830: CHudSpectator_VidInit */
int CHudSpectator_VidInit(CHudSpectator *self)
{
    self->m_hsprPlayer = gEngfuncs.pfnSPR_Load("sprites/iplayer.spr");
    self->m_hsprPlayerBlue = gEngfuncs.pfnSPR_Load("sprites/iplayerblue.spr");
    self->m_hsprPlayerRed = gEngfuncs.pfnSPR_Load("sprites/iplayerred.spr");
    self->m_hsprPlayerDead = gEngfuncs.pfnSPR_Load("sprites/iplayerdead.spr");
    self->m_hsprPlayerVIP = gEngfuncs.pfnSPR_Load("sprites/iplayervip.spr");
    self->m_hsprPlayerC4 = gEngfuncs.pfnSPR_Load("sprites/iplayerc4.spr");
    self->m_hsprUnkownMap = gEngfuncs.pfnSPR_Load("sprites/tile.spr");
    self->m_hsprBomb = gEngfuncs.pfnSPR_Load("sprites/ic4.spr");
    self->m_hsprBackpack = gEngfuncs.pfnSPR_Load("sprites/ibackpack.spr");
    self->m_hsprBeam = gEngfuncs.pfnSPR_Load("sprites/laserbeam.spr");
    self->m_hsprCamera = gEngfuncs.pfnSPR_Load("sprites/camera.spr");
    self->m_hsprHostage = gEngfuncs.pfnSPR_Load("sprites/ihostage.spr");
    return 1;
}

/* is a point of the screen in the inset window? */
static inline int CHudSpectator_IsInInset(const overview_t *o, const float *pos)
{
    float xScale = 544.0f / (unsigned)g_iScreenWidth, yScale = 408.0f / (unsigned)g_iScreenHeight;
    return pos[0] > (int)(xScale * o->insetWindowX + 24.5f) && pos[1] > (int)(yScale * o->insetWindowY + 17.5f) &&
           pos[0] < (int)((xreal)xScale * (o->insetWindowX + o->insetWindowWidth) + 24.5f) && pos[1] < (int)((xreal)yScale * (o->insetWindowY + o->insetWindowHeight) + 17.5f);
}

/* 1A8910: CHudSpectator_Draw - moves the overview map, and writes the names of the players on it */
int CHudSpectator_Draw(CHudSpectator *self, float flTime)
{
    char string[256];
    int i;
    if (!g_iUser1)                           /* draw only in spectator mode */
        return 0;
    /* if user pressed zoom, aplly changes */
    if (self->m_zoomDelta != 0.0f && g_iUser1 == OBS_MAP_FREE) {
        self->m_mapZoom += self->m_zoomDelta;
        if (self->m_mapZoom > 3.0f) self->m_mapZoom = 3.0f;
        if (self->m_mapZoom < 0.5f) self->m_mapZoom = 0.5f;
    }
    /* if user moves in map mode, change map origin */
    if (self->m_moveDelta != 0.0f && g_iUser1 != OBS_ROAMING) {
        vec3_t right;
        gEngfuncs.pfnAngleVectors(v_angles, NULL, right, NULL);
        VectorNormalize(right);
        for (i = 0; i < 3; i++) self->m_mapOrigin[i] = (xreal)right[i] * self->m_moveDelta + self->m_mapOrigin[i];
    }
    if (g_iUser1 < OBS_MAP_FREE)             /* only draw the icon names only if map mode is in main mode */
        return 1;
    if (!self->m_drawnames->value)
        return 1;
    CounterStrikeViewport_GetAllPlayersInfo(gViewPort);      /* make sure we have player info */
    for (i = 0; i < MAX_PLAYERS + 1; i++) {  /* loop through all the players and draw additional infos to their sprites on the map */
        const float *pos = self->m_vPlayerPos[i], *color;
        int len;
        if (pos[2] < 0)                      /* marked as invisible? */
            continue;
        if (self->m_pip->value != INSET_OFF && CHudSpectator_IsInInset(&self->m_OverviewData, pos))
            continue;                        /* check if name would be in inset window: player is under the inset window */
        color = GetClientColor(i + 1);
        sprintf(string, "%s", g_PlayerInfoList[i + 1].name);     /* draw the players name and health underneath */
        len = strlen_(string);
        gEngfuncs.pfnDrawSetTextColor(color[0], color[1], color[2]);
        gEngfuncs.pfnDrawConsoleString((int)((xreal)pos[0] - len * 3), (int)pos[1], string);
    }
    return 1;
}

/* 1A8C70: CHudSpectator_DirectorMessage */
void CHudSpectator_DirectorMessage(CHudSpectator *self, int iSize, void *pbuf)
{
    float f1;
    const char *string;
    client_textmessage_t *msg;
    int i, cmd, primary, secondary, color;
    BEGIN_READ(pbuf, iSize);
    cmd = READ_BYTE();
    switch (cmd) {                           /* director command byte */
    case DRC_CMD_START:                      /* now we have to do some things clientside, since the proxy doesn't know our mod */
        g_iPlayerClass = 0;
        g_iTeamNumber = 0;
        CHud_MsgFunc_InitHUD(&gHUD);         /* fake a InitHUD & ResetHUD message */
        CHud_MsgFunc_ResetHUD(&gHUD);
        CounterStrikeViewport_ShowDuckMessage(BufferedLocaliseText("#Spec_Duck"));
        break;
    case DRC_CMD_EVENT_:
        primary = self->m_lastPrimaryObject = READ_SHORT();
        secondary = self->m_lastSecondaryObject = READ_SHORT();
        self->m_iObserverFlags = READ_LONG();
        if (self->m_autoDirector->value) {
            if (g_iUser2 != primary || g_iUser3 != secondary)
                v_resetCamera = 1;
            g_iUser2 = primary;
            g_iUser3 = secondary;
        }
        break;
    case DRC_CMD_MODE:
        if (self->m_autoDirector->value)
            CHudSpectator_SetModes(self, READ_BYTE(), -1);
        break;
    case DRC_CMD_CAMERA:
        if (self->m_autoDirector->value) {
            for (i = 0; i < 3; i++) vJumpOrigin[i] = READ_COORD();   /* position */
            for (i = 0; i < 3; i++) vJumpAngles[i] = READ_COORD();   /* view angles */
            gEngfuncs.SetViewAngles(vJumpAngles);
            iJumpSpectator = 1;
        }
        break;
    case DRC_CMD_MESSAGE:
        msg = &self->m_HUDMessages[self->m_lastHudMessage];
        msg->effect = READ_BYTE();           /* effect */
        color = READ_LONG();                 /* color */
        msg->r1 = msg->r2 = color >> 16;
        msg->g1 = msg->g2 = color >> 8;
        msg->b1 = msg->b2 = color;
        msg->a1 = msg->a2 = 0xFF;            /* not transparent */
        msg->x = READ_FLOAT();               /* x pos */
        msg->y = READ_FLOAT();               /* y pos */
        msg->fadein = READ_FLOAT();
        msg->fadeout = READ_FLOAT();
        msg->holdtime = READ_FLOAT();
        msg->fxtime = READ_FLOAT();
        strncpy(self->m_HUDMessageText[self->m_lastHudMessage], READ_STRING(), SPEC_HUD_MESSAGE_LENGTH);
        self->m_HUDMessageText[self->m_lastHudMessage][SPEC_HUD_MESSAGE_LENGTH - 1] = 0;     /* text */
        msg->pMessage = self->m_HUDMessageText[self->m_lastHudMessage];
        msg->pName = "HUD_MESSAGE";
        CHudMessage_MessageAdd(&gHUD.m_Message, msg);
        self->m_lastHudMessage = (self->m_lastHudMessage + 1) % MAX_SPEC_HUD_MESSAGES;
        break;
    case DRC_CMD_SOUND:
        string = READ_STRING();
        f1 = READ_FLOAT();
        gEngfuncs.pEventAPI->EV_PlaySound(0, v_origin, 4 /* CHAN_BODY */, string, f1, 0.8f /* ATTN_NORM */, 0, 100 /* PITCH_NORM */);
        break;
    case DRC_CMD_TIMESCALE:
        READ_FLOAT();
        break;
    case DRC_CMD_STATUS:
        READ_LONG();                         /* total number of spectator slots */
        self->m_iSpectatorNumber = READ_LONG();      /* total number of spectator */
        READ_SHORT();                        /* total number of relay proxies */
        CounterStrikeViewport_UpdateSpectatorPanel(gViewPort);
        break;
    case DRC_CMD_BANNER:
        CImageLabel_LoadImage(gViewPort->m_pSpectatorPanel->m_TopBanner, READ_STRING());
        CounterStrikeViewport_UpdateSpectatorPanel(gViewPort);
        break;
    case DRC_CMD_FADE:
        break;
    case DRC_CMD_STUFFTEXT:
        gEngfuncs.pfnClientCmd(READ_STRING());
        break;
    default:
        gEngfuncs.Con_DPrintf("CHudSpectator::DirectorMessage: unknown command %i.\n", cmd);
    }
}

/* 1A9740: CHudSpectator_IsActivePlayer */
int CHudSpectator_IsActivePlayer(cl_entity_t *ent)
{
    return ent && ent->player && ent->curstate.solid != SOLID_NOT && ent != gEngfuncs.GetLocalPlayer() && g_PlayerInfoList[ent->index].name != NULL;
}

/* the camera goes to the new target, or to the start position if there is none */
static inline void CHudSpectator_JumpToTarget(CHudSpectator *self, cl_entity_t *pEnt)
{
    if (!g_iUser2) {                         /* did we find a target? */
        gEngfuncs.Con_DPrintf("No observer targets.\n");
        VectorCopy(self->m_cameraOrigin, vJumpOrigin);       /* take save camera position */
        VectorCopy(self->m_cameraAngles, vJumpAngles);
    } else {                                 /* use new entity position for roaming */
        VectorCopy(pEnt->origin, vJumpOrigin);
        VectorCopy(pEnt->angles, vJumpAngles);
    }
    iJumpSpectator = 1;
}

/* 1A9000: CHudSpectator_FindNextPlayer - find the next client in the game */
void CHudSpectator_FindNextPlayer(CHudSpectator *self, byte bReverse)
{
    /* MOD AUTHORS: Modify the logic of this function if you want to restrict the observer to watching
       only a subset of the players. e.g. Make it check the target's team. */
    int iStart, iCurrent, iDir;
    char cmdstring[32];
    cl_entity_t *pEnt = NULL;
    if (!gEngfuncs.IsSpectateOnly()) {       /* if we are NOT in HLTV mode, spectator targets are set on server */
        sprintf(cmdstring, "follownext %i", bReverse ? 1 : 0);
        gEngfuncs.pfnServerCmd(cmdstring);
        return;
    }
    iStart = g_iUser2 ? g_iUser2 : 1;
    g_iUser2 = 0;
    iCurrent = iStart;
    iDir = bReverse ? -1 : 1;
    CounterStrikeViewport_GetAllPlayersInfo(gViewPort);      /* make sure we have player info */
    do {
        iCurrent += iDir;
        if (iCurrent > MAX_PLAYERS + 1)      /* loop through the clients */
            iCurrent = 1;
        else if (iCurrent < 1)
            iCurrent = MAX_PLAYERS + 1;
        pEnt = gEngfuncs.GetEntityByIndex(iCurrent);
        if (!CHudSpectator_IsActivePlayer(pEnt))
            continue;
        g_iUser2 = iCurrent;                 /* MOD AUTHORS: Add checks on target here. */
        break;
    } while (iCurrent != iStart);
    CHudSpectator_JumpToTarget(self, pEnt);
}

/* 1A91B0: CHudSpectator_FindPlayer */
void CHudSpectator_FindPlayer(CHudSpectator *self, const char *name)
{
    int i;
    char cmdstring[32];
    cl_entity_t *pEnt = NULL;
    if (!gEngfuncs.IsSpectateOnly()) {       /* if we are NOT in HLTV mode, spectator targets are set on server */
        sprintf(cmdstring, "follow %s", name);
        gEngfuncs.pfnServerCmd(cmdstring);
        return;
    }
    g_iUser2 = 0;
    CounterStrikeViewport_GetAllPlayersInfo(gViewPort);      /* make sure we have player info */
    for (i = 1; i < MAX_PLAYERS + 1; i++) {
        pEnt = gEngfuncs.GetEntityByIndex(i);
        if (!CHudSpectator_IsActivePlayer(pEnt))
            continue;
        if (!stricmp(g_PlayerInfoList[pEnt->index].name, name)) {
            g_iUser2 = i;
            break;
        }
    }
    CHudSpectator_JumpToTarget(self, pEnt);
}

/* 1A9330: CHudSpectator_HandleButtonsDown */
void CHudSpectator_HandleButtonsDown(CHudSpectator *self, int ButtonPressed)
{
    double time = gEngfuncs.GetClientTime();
    int iNewInsetMode = (int)self->m_pip->value;
    if (!gViewPort)                          /* not in intermission. */
        return;
    if (gHUD.m_iIntermission)
        return;
    if (!g_iUser1)                           /* dont do anything if not in spectator mode */
        return;
    if (gEngfuncs.pDemoAPI->IsPlayingback() && !gEngfuncs.IsSpectateOnly())
        return;
    if (self->m_flNextObserverInput > time)  /* slow down mouse clicks. */
        return;
    if (ButtonPressed & IN_USE)              /* enable spectator screen */
        iNewInsetMode = INSET_OFF;
    if (gEngfuncs.IsSpectateOnly()) {        /* attack moves to the next player, attack2 to the last one */
        if (ButtonPressed & (IN_ATTACK | IN_ATTACK2)) {
            CHudSpectator_FindNextPlayer(self, ButtonPressed & IN_ATTACK2 ? 1 : 0);
            if (g_iUser1 == OBS_ROAMING) {
                gEngfuncs.SetViewAngles(vJumpAngles);
                iJumpSpectator = 1;
                gHUD.m_iHealthPlayer = g_iUser2;     /* show his health */
                g_PlayerExtraInfo[g_iUser2].showhealth = (xreal)gHUD.m_flTime + 3;
            }
            self->m_autoDirector->value = 0.0f;      /* lease directed mode if player want to see another player */
        }
    }
    CHudSpectator_SetModes(self, -1, iNewInsetMode);
    if (g_iUser1 == OBS_MAP_FREE) {
        if (ButtonPressed & IN_FORWARD) self->m_zoomDelta = 0.01f;
        if (ButtonPressed & IN_BACK) self->m_zoomDelta = -0.01f;
        if (ButtonPressed & IN_MOVELEFT) self->m_moveDelta = -12.0f;
        if (ButtonPressed & IN_MOVERIGHT) self->m_moveDelta = 12.0f;
    }
    self->m_flNextObserverInput = time + SPECTATOR_WAIT_TIME;
}

static inline void CHudSpectator_SetMapToOverview(CHudSpectator *self)
{
    VectorCopy(self->m_OverviewData.origin, self->m_mapOrigin);
    self->m_mapZoom = self->m_OverviewData.zoom;
}

/* 1A9480: CHudSpectator_SetModes - -1 keeps the current mode */
void CHudSpectator_SetModes(CHudSpectator *self, int iNewMainMode, int iNewInsetMode)
{
    char cmdstring[32];
    SetCrosshairFn SetCrosshair = (SetCrosshairFn)gEngfuncs.pfnSetCrosshair;
    if (iNewMainMode == -1)
        iNewMainMode = g_iUser1;
    if (iNewInsetMode == -1)
        iNewInsetMode = (int)self->m_pip->value;
    self->m_pip->value = iNewInsetMode;      /* inset mode is handled only clients side */
    if (iNewMainMode < OBS_CHASE_LOCKED || iNewMainMode > OBS_MAP_CHASE) {
        gEngfuncs.Con_Printf("Invalid spectator mode.\n");
        return;
    }
    if (iNewMainMode != g_iUser1) {          /* main modes should be changed: if we are NOT in HLTV mode, main spectator mode is set on server */
        if (!gEngfuncs.IsSpectateOnly()) {
            sprintf(cmdstring, "specmode %i", iNewMainMode);
            gEngfuncs.pfnServerCmd(cmdstring);
            return;
        }
        if (!g_iUser2 && iNewMainMode != OBS_ROAMING) {      /* make sure we have a target */
            if (CHudSpectator_IsActivePlayer(gEngfuncs.GetEntityByIndex(self->m_lastPrimaryObject))) {       /* choose last Director object if still available */
                g_iUser2 = self->m_lastPrimaryObject;
                g_iUser3 = self->m_lastSecondaryObject;
            } else
                CHudSpectator_FindNextPlayer(self, FALSE);   /* find any target */
        }
        switch (iNewMainMode) {
        case OBS_CHASE_LOCKED: g_iUser1 = OBS_CHASE_LOCKED; break;
        case OBS_CHASE_FREE: g_iUser1 = OBS_CHASE_FREE; break;
        case OBS_ROAMING:                    /* jump to current vJumpOrigin/angle */
            g_iUser1 = OBS_ROAMING;
            if (g_iUser2) {
                V_GetInEyePos(g_iUser2, vJumpOrigin, vJumpAngles);
                gEngfuncs.SetViewAngles(vJumpAngles);
                iJumpSpectator = 1;
            }
            break;
        case OBS_IN_EYE: g_iUser1 = OBS_IN_EYE; break;
        case OBS_MAP_FREE:                   /* reset user values */
            g_iUser1 = OBS_MAP_FREE;
            CHudSpectator_SetMapToOverview(self);
            break;
        case OBS_MAP_CHASE:                  /* reset user values */
            g_iUser1 = OBS_MAP_CHASE;
            CHudSpectator_SetMapToOverview(self);
            break;
        }
        if (g_iUser1 == OBS_ROAMING && CVAR_GET_FLOAT_CL("cl_observercrosshair") != 0)
            SetCrosshair(gHUD.m_Ammo.m_hObserverCrosshair, gHUD.m_Ammo.m_rcObserverCrosshair, 255, 255, 255);
        else
            SetCrosshair(0, nullrc, 0, 0, 0);
    }
    CounterStrikeViewport_UpdateSpectatorPanel(gViewPort);
}

/* 1A9780: CHudSpectator_DrawOverviewLayer - the picture of the map in 4:3 tiles, or 8 x 6 tiles of the default sprite */
void CHudSpectator_DrawOverviewLayer(CHudSpectator *self)
{
    overview_t *o = &self->m_OverviewData;
    triangleapi_t *tri = gEngfuncs.pTriAPI;
    int hasMapImage = self->m_MapSprite ? 1 : 0, ix, iy, i, xTiles, yTiles, frame;
    model_t *dummySprite = (model_t *)gEngfuncs.GetSpritePointer(self->m_hsprUnkownMap);
    float screenaspect, xs, ys, xStep, yStep, x, y, z;
    if (hasMapImage) {
        i = ((hud_model_t *)self->m_MapSprite)->numframes / (4 * 3);
        i = (int)xsqrt((xreal)i);
        xTiles = i * 4;
        yTiles = i * 3;
    } else {
        xTiles = 8;
        yTiles = 6;
    }
    screenaspect = 4.0f / 3.0f;
    xs = o->origin[0];
    ys = o->origin[1];
    z = ((xreal)90.0f - v_angles[0]) * 0.0111111114f * o->layersHeights[0];

    tri->RenderMode(kRenderTransTexture);
    tri->CullFace(TRI_NONE);
    tri->Color4f(1, 1, 1, 1);
    frame = 0;
    if (o->rotated) {                        /* rotated view ? */
        xStep = (8192.0f / o->zoom) / xTiles;
        yStep = -(8192.0f * (1.0f / ((xreal)o->zoom * screenaspect)) / yTiles);
        y = (xreal)4096.0f * (1.0f / ((xreal)o->zoom * screenaspect)) + ys;
        for (iy = 0; iy < yTiles; iy++) {
            x = xs - (xreal)4096.0f / o->zoom;
            for (ix = 0; ix < xTiles; ix++) {
                if (hasMapImage) tri->SpriteTexture(self->m_MapSprite, frame);
                else tri->SpriteTexture(dummySprite, 0);
                tri->Begin(TRI_QUADS);
                tri->TexCoord2f(0, 0); tri->Vertex3f(x, y, z);
                tri->TexCoord2f(1, 0); tri->Vertex3f(x + xStep, y, z);
                tri->TexCoord2f(1, 1); tri->Vertex3f(x + xStep, y + yStep, z);
                tri->TexCoord2f(0, 1); tri->Vertex3f(x, y + yStep, z);
                tri->End();
                frame++;
                x += xStep;
            }
            y += yStep;
        }
    } else {
        xStep = -((8192.0f / o->zoom) / xTiles);
        yStep = -(8192.0f * (1.0f / ((xreal)o->zoom * screenaspect)) / yTiles);
        x = (xreal)4096.0f * (1.0f / ((xreal)o->zoom * screenaspect)) + xs;
        for (ix = 0; ix < yTiles; ix++) {
            y = (xreal)4096.0f / o->zoom + ys;
            for (iy = 0; iy < xTiles; iy++) {
                if (hasMapImage) tri->SpriteTexture(self->m_MapSprite, frame);
                else tri->SpriteTexture(dummySprite, 0);
                tri->Begin(TRI_QUADS);
                tri->TexCoord2f(0, 0); tri->Vertex3f(x, y, z);
                tri->TexCoord2f(0, 1); tri->Vertex3f(x + yStep, y, z);
                tri->TexCoord2f(1, 1); tri->Vertex3f(x + yStep, y + xStep, z);
                tri->TexCoord2f(1, 0); tri->Vertex3f(x, y + xStep, z);
                tri->End();
                frame++;
                y += xStep;
            }
            x += yStep;
        }
    }
}

/* a corner of an icon on the map: 64 units along up and right */
static inline void DrawIconCorner(const float *origin, const float *up, const float *right, float upSign, float rightSign, float zScale)
{
    vec3_t point;
    int i;
    for (i = 0; i < 3; i++) point[i] = (xreal)up[i] * (upSign * 64) + origin[i] + (xreal)right[i] * (rightSign * 64);
    point[2] = ((xreal)up[2] * (upSign * 64) + origin[2] + (xreal)right[2] * (rightSign * 64)) * zScale;
    gEngfuncs.pTriAPI->Vertex3fv(point);
}
static inline void DrawBeamQuad(const float *origin, float dx, float zScale, float zFloor)
{
    triangleapi_t *tri = gEngfuncs.pTriAPI;
    tri->Begin(TRI_QUADS);
    tri->TexCoord2f(1, 0); tri->Vertex3f(origin[0] + dx, origin[1] + 4, origin[2] - zScale);
    tri->TexCoord2f(0, 0); tri->Vertex3f(origin[0] - dx, origin[1] - 4, origin[2] - zScale);
    tri->TexCoord2f(0, 1); tri->Vertex3f(origin[0] - dx, origin[1] - 4, zFloor);
    tri->TexCoord2f(1, 1); tri->Vertex3f(origin[0] + dx, origin[1] + 4, zFloor);
    tri->End();
}
static inline void VectorTransform_(const float *in1, float (*in2)[4], float *out)
{
    int i;
    for (i = 0; i < 3; i++) out[i] = (xreal)in1[0] * in2[i][0] + (xreal)in1[1] * in2[i][1] + (xreal)in1[2] * in2[i][2] + in2[i][3];
}

/* 1A9BD0: CHudSpectator_DrawOverviewEntities */
void CHudSpectator_DrawOverviewEntities(CHudSpectator *self)
{
    triangleapi_t *tri = gEngfuncs.pTriAPI;
    vec3_t origin, angles, forward, right, left, up, screen, offset;
    float rmatrix[3][4], x, y, z, zScale = ((xreal)90.0f - v_angles[0]) * 0.0111111114f;
    int i;
    z = (xreal)self->m_OverviewData.layersHeights[0] * zScale;
    tri->CullFace(TRI_NONE);
    for (i = 0; i < MAX_PLAYERS + 1; i++)
        self->m_vPlayerPos[i][2] = -1;       /* mark as invisible */

    for (i = 0; i < MAX_OVERVIEW_ENTITIES; i++) {    /* draw all players */
        cl_entity_t *ent = self->m_OverviewEntities[i].entity;
        if (!self->m_OverviewEntities[i].hSprite)
            continue;
        tri->SpriteTexture((model_t *)gEngfuncs.GetSpritePointer(self->m_OverviewEntities[i].hSprite), 0);
        tri->RenderMode(kRenderTransTexture);
        gEngfuncs.pfnAngleVectors(ent->angles, right, up, NULL);     /* see R_DrawSpriteModel: draws players sprite */
        VectorCopy(ent->origin, origin);
        tri->Begin(TRI_QUADS);
        tri->Color4f(1.0f, 1.0f, 1.0f, 1.0f);
        tri->TexCoord2f(1, 0); DrawIconCorner(origin, up, right, 1, 1, zScale);
        tri->TexCoord2f(0, 0); DrawIconCorner(origin, up, right, 1, -1, zScale);
        tri->TexCoord2f(0, 1); DrawIconCorner(origin, up, right, -1, -1, zScale);
        tri->TexCoord2f(1, 1); DrawIconCorner(origin, up, right, -1, 1, zScale);
        tri->End();
        if (!ent->player)
            continue;

        origin[2] *= zScale;                 /* draw line under player icons */
        tri->RenderMode(kRenderTransAdd);
        tri->SpriteTexture((model_t *)gEngfuncs.GetSpritePointer(self->m_hsprBeam), 0);
        tri->Color4f(1.0f, 1.0f, 1.0f, 0.3f);
        DrawBeamQuad(origin, 4, zScale, z);
        DrawBeamQuad(origin, -4, zScale, z);

        if (tri->WorldToScreen(origin, screen))      /* calculate screen position for name and infromation in hud::draw() */
            continue;                        /* object is behind viewer */
        screen[0] = XPROJECT(screen[0]);
        screen[1] = YPROJECT(screen[1]);
        origin[0] += 32.0f;                  /* calculate some offset under the icon */
        origin[1] += 32.0f;
        tri->WorldToScreen(origin, offset);
        offset[0] = XPROJECT((xreal)offset[0]) - screen[0];
        offset[1] = YPROJECT((xreal)offset[1]) - screen[1];
        self->m_vPlayerPos[ent->index - 1][0] = screen[0];
        self->m_vPlayerPos[ent->index - 1][1] = xsqrt((xreal)offset[0] * offset[0] + (xreal)offset[1] * offset[1]) + screen[1];
        self->m_vPlayerPos[ent->index - 1][2] = 1;   /* mark player as visible */
    }

    if (!self->m_pip->value || !self->m_drawcone->value)
        return;
    /* get current camera position and angle */
    if (self->m_pip->value == INSET_IN_EYE || g_iUser1 == OBS_IN_EYE)
        V_GetInEyePos(g_iUser2, origin, angles);
    else if (self->m_pip->value == INSET_CHASE_FREE || g_iUser1 == OBS_CHASE_FREE)
        V_GetChasePos(g_iUser2, v_cl_angles, origin, angles);
    else if (g_iUser1 != OBS_ROAMING)        /* roaming: the values are left as they were */
        V_GetChasePos(g_iUser2, NULL, origin, angles);

    x = origin[0];                           /* draw camera sprite */
    y = origin[1];
    z = origin[2];
    angles[0] = 0;                           /* always show horizontal camera sprite */
    {
        model_t *camera = (model_t *)gEngfuncs.GetSpritePointer(self->m_hsprCamera);
        tri->RenderMode(kRenderTransAdd);
        tri->SpriteTexture(camera, 0);
    }
    tri->Color4f(1.0f, 1.0f, 1.0f, 1.0f);
    gEngfuncs.pfnAngleVectors(angles, forward, NULL, NULL);
    for (i = 0; i < 3; i++) forward[i] *= 512.0f;
    offset[0] = 0.0f;
    offset[1] = 45.0f;
    offset[2] = 0.0f;
    AngleMatrix_cl(offset, rmatrix);
    VectorTransform_(forward, rmatrix, right);
    offset[1] = -45.0f;
    AngleMatrix_cl(offset, rmatrix);
    VectorTransform_(forward, rmatrix, left);
    tri->Begin(TRI_TRIANGLES);
    tri->TexCoord2f(0, 0); tri->Vertex3f(x + right[0], y + right[1], ((xreal)z + right[2]) * zScale);
    tri->TexCoord2f(0, 1); tri->Vertex3f(x, y, z * zScale);
    tri->TexCoord2f(1, 1); tri->Vertex3f(x + left[0], y + left[1], ((xreal)z + left[2]) * zScale);
    tri->End();
}

/* 1AA640: CHudSpectator_CheckOverviewEntities - removes the icons that are too old */
void CHudSpectator_CheckOverviewEntities(CHudSpectator *self)
{
    xreal time = gEngfuncs.GetClientTime();
    int i;
    for (i = 0; i < MAX_OVERVIEW_ENTITIES; i++)
        if (self->m_OverviewEntities[i].killTime < time)
            memset(&self->m_OverviewEntities[i], 0, sizeof(overviewEntity_t));
}

/* 1AA5F0: CHudSpectator_DrawOverview */
void CHudSpectator_DrawOverview(CHudSpectator *self)
{
    if (!g_iUser1)                           /* draw only in sepctator mode */
        return;
    /* Only draw the overview if Map Mode is selected for this view */
    if (self->m_iDrawCycle == 0 && g_iUser1 != OBS_MAP_FREE && g_iUser1 != OBS_MAP_CHASE)
        return;
    if (self->m_iDrawCycle == 1 && self->m_pip->value < INSET_MAP_FREE)
        return;
    CHudSpectator_DrawOverviewLayer(self);
    CHudSpectator_DrawOverviewEntities(self);
    CHudSpectator_CheckOverviewEntities(self);
}

/* 1AA680: CHudSpectator_AddOverviewEntity - an icon for a player, the bomb or a hostage that is drawn in this frame */
byte CHudSpectator_AddOverviewEntity(CHudSpectator *self, int type, cl_entity_t *ent, const char *modelname)
{
    int hSprite;
    if (!ent)
        return FALSE;
    if (type == 1 /* ET_PLAYER */) {
        extra_player_info_t *info;
        if (ent->curstate.solid == SOLID_NOT)
            return FALSE;
        info = &g_PlayerExtraInfo[ent->index];
        switch (info->teamnumber) {
        case 1: hSprite = self->m_hsprPlayerRed; break;      /* blue and red teams are swapped in CS and TFC */
        case 2: hSprite = self->m_hsprPlayerBlue; break;
        default: hSprite = self->m_hsprPlayer;
        }
        if (info->vip) hSprite = self->m_hsprPlayerVIP;
        if (info->has_c4) hSprite = self->m_hsprPlayerC4;
    } else if (type == 0 /* ET_NORMAL */) {
        if (!strcmp_("models/w_c4.mdl", modelname))
            hSprite = self->m_hsprBomb;
        else if (!strcmp_("models/w_backpack.mdl", modelname))
            hSprite = self->m_hsprBackpack;
        else if (!strncmp("models/hostage", modelname, 14) || !strncmp("models/scientist", modelname, 16))
            hSprite = self->m_hsprHostage;
        else
            return FALSE;
    } else
        return FALSE;
    return CHudSpectator_AddOverviewEntityToList(self, hSprite, ent, (xreal)gEngfuncs.GetClientTime() - 1.0);
}

/* 1AA790: CHudSpectator_DeathMessage */
void CHudSpectator_DeathMessage(CHudSpectator *self, int victim)
{
    cl_entity_t *pl = gEngfuncs.GetEntityByIndex(victim);
    if (!pl || !pl->player)                  /* find out where the victim is */
        return;
    CHudSpectator_AddOverviewEntityToList(self, self->m_hsprPlayerDead, pl, (xreal)gEngfuncs.GetClientTime() + 4.0f);
    if (pl->index == gEngfuncs.GetLocalPlayer()->index) {
        self->m_iObserverFlags = DRC_FLAG_DRAMATIC | DRC_FLAG_FINAL;         /* our own death: a dramatic look at the killer */
        v_resetCamera = 1;
    }
}

/* 1AA7F0: CHudSpectator_AddOverviewEntityToList */
byte CHudSpectator_AddOverviewEntityToList(CHudSpectator *self, int sprite, cl_entity_t *ent, double killTime)
{
    int i;
    for (i = 0; i < MAX_OVERVIEW_ENTITIES; i++)
        if (!self->m_OverviewEntities[i].entity) {   /* find empty entity slot */
            self->m_OverviewEntities[i].entity = ent;
            self->m_OverviewEntities[i].hSprite = sprite;
            self->m_OverviewEntities[i].killTime = killTime;
            return TRUE;
        }
    return FALSE;                            /* maximum overview entities reached */
}

/* 1AA850: CHudSpectator_CheckSettings */
void CHudSpectator_CheckSettings(CHudSpectator *self)
{
    if (!self->m_pip)
        return;
    self->m_pip->value = (int)self->m_pip->value;    /* disallow same inset mode as main mode */
    if (g_iUser1 < OBS_MAP_FREE) {           /* otherwise both would show in World picures */
        if (self->m_pip->value == INSET_CHASE_FREE || self->m_pip->value == INSET_IN_EYE)
            self->m_pip->value = INSET_MAP_FREE;
    } else if (self->m_pip->value >= INSET_MAP_FREE)
        self->m_pip->value = INSET_CHASE_FREE;       /* both would show map views */
    if (gHUD.m_iIntermission)                /* disble in intermission screen */
        self->m_pip->value = INSET_OFF;
    if ((g_iTeamNumber == 1 || g_iTeamNumber == 2) && g_iUser1 == OBS_IN_EYE)        /* disable for real players in the eyes of others */
        self->m_pip->value = INSET_OFF;
    if (gEngfuncs.GetLocalPlayer && gEngfuncs.GetLocalPlayer() && gViewPort && gViewPort->m_pSpectatorPanel) {      /* draw small border around inset view, adjust upper black bar */
        gEngfuncs.GetLocalPlayer();
        SpectatorPanel_EnableInsetView(gViewPort->m_pSpectatorPanel);
    }
}

/* 1AA980: CHudSpectator_Reset */
void CHudSpectator_Reset(CHudSpectator *self)
{
    if (strcmp_(self->m_OverviewData.map, gEngfuncs.pfnGetLevelName()))
        LoadScreen_WriteHighPoint();         /* on the PC the overview description of the new map is read here */
    memset(&self->m_OverviewEntities, 0, sizeof(self->m_OverviewEntities));
    CHudSpectator_SetSpectatorStartPosition(self);
}

/* 1AA9F0: CHudSpectator_InitHUDData */
void CHudSpectator_InitHUDData(CHudSpectator *self)
{
    self->m_lastPrimaryObject = self->m_lastSecondaryObject = 0;
    self->m_flNextObserverInput = 0.0f;
    self->m_lastHudMessage = 0;
    self->m_iSpectatorNumber = 0;
    iJumpSpectator = 0;
    g_iUser1 = g_iUser2 = 0;
    memset(&self->m_OverviewData, 0, sizeof(self->m_OverviewData));
    memset(&self->m_OverviewEntities, 0, sizeof(self->m_OverviewEntities));
    if (gEngfuncs.IsSpectateOnly() || gEngfuncs.pDemoAPI->IsPlayingback())
        self->m_autoDirector->value = 1.0f;
    else
        self->m_autoDirector->value = 0.0f;
    V_CHudBase_Reset(self);
    CHudSpectator_SetModes(self, OBS_CHASE_LOCKED, INSET_OFF);
    g_iUser2 = 0;                            /* fake not target until first camera command */
    gHUD.m_iFOV = (int)CVAR_GET_FLOAT_CL("default_fov");     /* reset HUD FOV */
}
