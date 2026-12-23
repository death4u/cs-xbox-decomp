/* scoreboard_c2.c - the scoreboard and what is known of the players (CS: vgui_ScorePanel.cpp).  The panel sorts the players;
 * on the Xbox the result is shown by the table of the "Scoreboard" screen of the menus. */
#include "hud_c2.h"
#include "../ui/vgui_c2.h"
#include "../ui/xboxui_parse_c2.h"
#include "../ui/ui_c2.h"
typedef struct { char id[16]; } playerid_t;
#define MAX_TEAMS 16
#define MAX_TEAM_NAME 16
#define NUM_ROWS 27
enum { ROW_PLAYER, ROW_TEAM, ROW_SPECTATORS, ROW_BLANK };     /* m_iIsATeam */
GLOBAL(byte, g_bUsePlayerIDTable);           /* 552CA4: the ids come from the table below, not from the engine */
GLOBAL(playerid_t, g_PlayerIDs[]);           /* 548918: by client number */
GLOBAL(byte, g_bPlayerIDValid[]);            /* 548D40 */
GLOBAL(team_info_t, g_TeamInfo[MAX_TEAMS + 2]);              /* 548A28: by team, from 1 */
GLOBAL(hostage_info_t, g_HostageInfo[5]);    /* 576C78 */
GLOBAL(void *, ScorePanel_vtbl[]);           /* 3620B8 */
GLOBAL(float, g_ScoreWhite[4]);              /* 3A3ED4 */
GLOBAL(float, g_ScoreTransparent[4]);        /* 552F04 */
GLOBAL(int, g_TeamColors[][3]);              /* 380B90 */
GLOBAL(byte, g_bDedicatedServer);            /* 554344: playing on a dedicated Xbox */
GLOBAL(char, g_szDedicatedHostName[]);       /* 5548E8: the player that runs it */
GLOBAL(cvar_t, mp_dedicated_server);         /* 377720 */
GLOBAL(int, cl_intermission);                /* 74A27C */
GLOBAL(unsigned char, g_x55234C);
int swprintf(wchar16 *, const wchar16 *, ...);
UIDialog *UI_FindDialog(const char *name); void UI_CloseAll(void); void ClientUI_Command(const char *command);
int stricmp(const char *, const char *); int strcmp(const char *, const char *);
void CounterStrikeViewport_GetAllPlayersInfo(CounterStrikeViewport *self);
void ScorePanel_Initialize(ScorePanel *self); void ScorePanel_SortTeams(ScorePanel *self);
void ScorePanel_SortPlayers(ScorePanel *self, int iTeam, const char *team); void ScorePanel_FillGrid(ScorePanel *self);

/* 1B91E0: ScorePanel_Construct */
ScorePanel *ScorePanel_Construct(ScorePanel *self, int x, int y, int wide, int tall)
{
    UIDialog *screen;
    Panel_Construct(self, x, y, wide, tall);
    Panel_Construct(&self->m_TitleLabel, 0, 0, 10, 10);
    self->vtbl = ScorePanel_vtbl;
    self->m_TitleLabel.vtbl = Label_vtbl;
    Label_init(&self->m_TitleLabel, 1, "", TRUE);
    screen = UI_FindDialog("Scoreboard");
    if (screen) {
        self->m_pTable = screen->passiveTable;
        if (self->m_pTable) ScorePanel_Initialize(self);
    }
    return self;
}

/* 1B9250: ScorePanel_Initialize - called each time a new level is started */
void ScorePanel_Initialize(ScorePanel *self)
{
    self->m_iLastKilledBy = 0;
    self->m_fLastKillTime = 0;
    self->m_iPlayerNum = 0;
    self->m_iNumTeams = 0;
    memset(g_PlayerExtraInfo, 0, (MAX_PLAYERS + 2) * sizeof(extra_player_info_t));
    memset(g_TeamInfo, 0, sizeof(g_TeamInfo));
    memset(g_HostageInfo, 0, sizeof(g_HostageInfo));
}

/* 1B92A0: HACK_GetPlayerUniqueID */
byte HACK_GetPlayerUniqueID(int iPlayer, char *playerID)
{
    if (!g_bUsePlayerIDTable)
        return gEngfuncs.GetPlayerUniqueID(iPlayer, playerID) != 0;
    if (!g_bPlayerIDValid[iPlayer])
        return FALSE;
    *(playerid_t *)playerID = g_PlayerIDs[iPlayer];
    return TRUE;
}

/* 1B92F0: ScorePanel_Update - recalculate the internal scoreboard data */
void ScorePanel_Update(ScorePanel *self)
{
    int i;
    self->m_iRows = 0;
    CounterStrikeViewport_GetAllPlayersInfo(gViewPort);
    for (i = 0; i < NUM_ROWS; i++) {
        self->m_iSortedRows[i] = 0;
        self->m_iIsATeam[i] = ROW_PLAYER;
    }
    memset(self->m_bHasBeenSorted, FALSE, sizeof(self->m_bHasBeenSorted));
    ScorePanel_SortTeams(self);
    ScorePanel_FillGrid(self);
}

/* 1B9370: ScorePanel_SortTeams - sort all the teams, and their players */
void ScorePanel_SortTeams(ScorePanel *self)
{
    int i, j, iBestTeam;
    for (i = 1; i <= self->m_iNumTeams; i++) {
        if (!g_TeamInfo[i].scores_overriden)
            g_TeamInfo[i].frags = g_TeamInfo[i].deaths = 0;
        g_TeamInfo[i].ping = g_TeamInfo[i].packetloss = 0;
    }
    /* recalc the team scores, then draw them */
    for (i = 1; i <= MAX_PLAYERS + 1; i++) {
        extra_player_info_t *extra = &g_PlayerExtraInfo[i];
        if (!g_PlayerInfoList[i].name || !extra->teamname[0] || extra->teamnumber == 0)
            continue;                        /* empty player slot, skip */
        for (j = 1; j <= self->m_iNumTeams; j++)
            if (!stricmp(extra->teamname, g_TeamInfo[j].name)) break;
        if (j > self->m_iNumTeams)           /* player is not in a team, skip to the next guy */
            continue;
        g_TeamInfo[j].ping += g_PlayerInfoList[i].ping;
        g_TeamInfo[j].packetloss += g_PlayerInfoList[i].packetloss;
        g_TeamInfo[j].teamnumber = extra->teamnumber;
        g_TeamInfo[j].ownteam = g_PlayerInfoList[i].thisplayer != 0;
    }
    /* find team ping/packetloss averages */
    for (i = 1; i <= self->m_iNumTeams; i++) {
        g_TeamInfo[i].already_drawn = FALSE;
        if (g_TeamInfo[i].players > 0) {
            g_TeamInfo[i].ping /= g_TeamInfo[i].players;
            g_TeamInfo[i].packetloss /= g_TeamInfo[i].players;
        }
    }
    /* the teams with players, the last one first */
    for (;;) {
        iBestTeam = 0;
        for (i = 1; i <= self->m_iNumTeams; i++)
            if (g_TeamInfo[i].players >= 1 && !g_TeamInfo[i].already_drawn) iBestTeam = i;
        if (!iBestTeam) break;
        g_TeamInfo[iBestTeam].already_drawn = TRUE;
        if (stricmp(g_TeamInfo[iBestTeam].name, "CT") && stricmp(g_TeamInfo[iBestTeam].name, "TERRORIST"))
            continue;
        self->m_iSortedRows[self->m_iRows] = iBestTeam;
        self->m_iIsATeam[self->m_iRows] = ROW_TEAM;
        self->m_iRows++;
        ScorePanel_SortPlayers(self, 0, g_TeamInfo[iBestTeam].name);
    }
    /* add all the players who aren't in a team yet into spectators */
    ScorePanel_SortPlayers(self, ROW_SPECTATORS, NULL);
}

/* 1B9580: ScorePanel_SortPlayers - by frags, then by deaths */
void ScorePanel_SortPlayers(ScorePanel *self, int iTeam, const char *team)
{
    byte bCreatedTeam = FALSE;
    for (;;) {
        int highest_frags = -99999, lowest_deaths = 99999, best_player = 0, i;
        for (i = 1; i <= MAX_PLAYERS + 1; i++) {
            extra_player_info_t *extra = &g_PlayerExtraInfo[i];
            if (self->m_bHasBeenSorted[i] || !g_PlayerInfoList[i].name || extra->frags < highest_frags || !gEngfuncs.GetEntityByIndex(i))
                continue;
            if (team && stricmp(extra->teamname, team))
                continue;
            if (extra->frags > highest_frags || extra->deaths < lowest_deaths) {
                best_player = i;
                lowest_deaths = extra->deaths;
                highest_frags = extra->frags;
            }
        }
        if (!best_player) break;
        if (!bCreatedTeam && iTeam) {        /* if we haven't created the Team yet, do it first */
            self->m_iIsATeam[self->m_iRows] = iTeam;
            self->m_iRows++;
            bCreatedTeam = TRUE;
        }
        self->m_iSortedRows[self->m_iRows] = best_player;
        self->m_bHasBeenSorted[best_player] = TRUE;
        self->m_iRows++;
    }
    if (team) {
        self->m_iIsATeam[self->m_iRows] = ROW_BLANK;
        self->m_iRows++;
    }
}

/* 1B96B0: ScorePanel_RebuildTeams - recalculate the teams from the names in the players' data */
void ScorePanel_RebuildTeams(ScorePanel *self)
{
    int i, j;
    for (i = 1; i <= self->m_iNumTeams; i++) g_TeamInfo[i].players = 0;
    CounterStrikeViewport_GetAllPlayersInfo(gViewPort);
    self->m_iNumTeams = 0;
    for (i = 1; i <= MAX_PLAYERS + 1; i++) {
        const char *teamname = g_PlayerExtraInfo[i].teamname;
        if (!g_PlayerInfoList[i].name || !teamname[0]) continue;
        for (j = 1; j <= self->m_iNumTeams; j++)     /* is this player in an existing team? */
            if (!g_TeamInfo[j].name[0] || !stricmp(teamname, g_TeamInfo[j].name)) break;
        if (j > self->m_iNumTeams) {         /* they aren't in a listed team, so make a new one */
            for (j = 1; j <= self->m_iNumTeams; j++)
                if (!g_TeamInfo[j].name[0]) break;
            if (j > self->m_iNumTeams) self->m_iNumTeams = j;
            strncpy(g_TeamInfo[j].name, teamname, MAX_TEAM_NAME);
            g_TeamInfo[j].players = 0;
        }
        g_TeamInfo[j].players++;
    }
    /* clear out any empty teams */
    for (i = 1; i <= self->m_iNumTeams; i++)
        if (g_TeamInfo[i].players < 1) memset(&g_TeamInfo[i], 0, sizeof(team_info_t));
    ScorePanel_Update(self);
}

static UICell *AddText(UIRow *row, const wchar16 *text)
{
    WString string;
    UICell *cell;
    WString_Init(&string);
    WString_Set(&string, text);
    cell = UIRow_AddText(row, g_ScoreWhite, &string, g_ScoreTransparent);
    WString_Free(&string);
    return cell;
}

static inline void SetColor(float *color, float r, float g, float b, float a) { color[0] = r; color[1] = g; color[2] = b; color[3] = a; }

/* 1B99C0: ScorePanel_MakeTeamRow - "Terrorist Forces (5 Players)" and the rounds that the team has won */
byte ScorePanel_MakeTeamRow(int row, UIRow *out, ScorePanel *self)
{
    const team_info_t *team = &g_TeamInfo[self->m_iSortedRows[row]];
    wchar16 text[252];
    float foreground[4], background[4];
    SetColor(foreground, 1, 1, 1, 1);
    text[0] = 0;                             /* not set in the original, but every team here has a number */
    switch (team->teamnumber) {
    case 0: SetColor(foreground, 0.8f, 0.8f, 0.8f, 1); break;
    case 1: SetColor(foreground, 0.9f, 0.3f, 0.2f, 1); break;
    case 2: SetColor(foreground, 0.2f, 0.4f, 0.8f, 1); break;
    }
    memcpy(background, g_ScoreTransparent, sizeof(background));
    if (team->teamnumber == 1 || team->teamnumber == 2) {
        const wchar16 *players = UI_LocalizeText(team->players == 1 ? "Player" : "Players");
        const wchar16 *name = UI_LocalizeText(team->teamnumber == 1 ? "Terrorist Forces" : "CT Forces");
        swprintf(text, u"%ls (%d %ls)", name, team->players, players);
    }
    AddText(out, u" ");
    AddText(out, text);
    swprintf(text, u"%d", team->frags);
    AddText(out, text);
    swprintf(text, u" ", team->deaths);
    AddText(out, text);
    AddText(out, u" ");
    UIRow_SetForeground(out, foreground);
    UIRow_SetBackground(out, background);
    return TRUE;
}

/* 1B9E00: ScorePanel_MakeSpectatorsRow - the title over the players without a team */
byte ScorePanel_MakeSpectatorsRow(UIRow *out)
{
    WString string;
    float foreground[4];
    WString_Init(&string);
    WString_Set(&string, u"Spectators");
    UIRow_AddLabel(out, g_ScoreWhite, &string, g_ScoreTransparent);
    WString_Free(&string);
    AddText(out, u"");
    AddText(out, u"");
    AddText(out, u"");
    SetColor(foreground, 1, 1, 0.2f, 0.76f);
    UIRow_SetForeground(out, foreground);
    return TRUE;
}

/* 1BA000: ScorePanel_MakePlayerRow; false for the player that only runs a dedicated server */
byte ScorePanel_MakePlayerRow(ScorePanel *self, UIRow *out, int row)
{
    int player = self->m_iSortedRows[row];
    const hud_player_info_t *info = &g_PlayerInfoList[player];
    const extra_player_info_t *extra = &g_PlayerExtraInfo[player];
    float foreground[4], background[4], rowBackground[4];
    wchar16 text[256];
    UICell *cell;
    if (!info->name) return FALSE;
    if ((g_bDedicatedServer || mp_dedicated_server.value > 0) && !strcmp(g_szDedicatedHostName, info->name)) return FALSE;
    SetColor(foreground, 1, 1, 1, 1);
    if (info->thisplayer) {
        const int *color = g_TeamColors[extra->teamnumber];
        SetColor(foreground, 0.7f, 0.7f, 0.7f, 1);
        SetColor(background, (xreal)color[0] * 0.00392156886f, (xreal)color[1] * 0.00392156886f, (xreal)color[2] * 0.00392156886f, 0.8f);
    } else {
        switch (extra->teamnumber) {
        case 0: SetColor(foreground, 0.8f, 0.8f, 0.8f, 1); break;
        case 1: SetColor(foreground, 0.8f, 0.3f, 0.2f, 1); break;
        case 2: SetColor(foreground, 0.2f, 0.4f, 0.7f, 1); break;
        }
        memcpy(background, g_ScoreTransparent, sizeof(background));
    }
    if (!cl_intermission && extra->dead) out->flags |= UIROW_DISABLED;
    swprintf(text, extra->has_c4 ? u"/139/" : u" ");     /* /139/: a picture in the font */
    SetColor(rowBackground, 0, 0, 0, 0);
    cell = AddText(out, text);
    SetColor(cell->background, 0, 0, 0, 0);
    SetColor(cell->foreground, 0.4f, 0.4f, 0.4f, 1);
    swprintf(text, u"%S", info->name);
    cell = AddText(out, text);
    memcpy(cell->background, background, sizeof(background));
    SetColor(cell->foreground, foreground[0], foreground[1], foreground[2], 1);
    if (extra->teamnumber == 0) {
        AddText(out, u"");
        AddText(out, u"");
        AddText(out, u"");
        return TRUE;
    }
    swprintf(text, u"%d", extra->frags);
    AddText(out, text);
    swprintf(text, u"%d", extra->deaths);
    AddText(out, text);
    AddText(out, extra->m_x48 == 0 ? u"  " : u"/144/");      /* the original also prints the number, but does not use it */
    UIRow_SetBackground(out, rowBackground);
    UIRow_SetForeground(out, foreground);
    return TRUE;
}

/* 1B9820: ScorePanel_FillGrid - put the rows into the table of the screen */
void ScorePanel_FillGrid(ScorePanel *self)
{
    int i;
    UITable_Clear(self->m_pTable);
    for (i = 0; i <= self->m_iRows; i++) {
        UIRow row;
        byte used;
        UIRow_Construct(&row);
        if (self->m_iIsATeam[i] == ROW_TEAM) used = ScorePanel_MakeTeamRow(i, &row, self);
        else if (self->m_iIsATeam[i] == ROW_SPECTATORS) used = ScorePanel_MakeSpectatorsRow(&row);
        else used = ScorePanel_MakePlayerRow(self, &row, i);
        if (used == TRUE) UIRowVector_PushBack(&self->m_pTable->rows, &row);
        UIRow_Destroy(&row);
    }
}

/* 1BA6A0: ScorePanel_DeathMsg */
void ScorePanel_DeathMsg(ScorePanel *self, int killer, int victim, int survived)
{
    /* if we were the one killed, or the world killed us, set the scoreboard to indicate suicide */
    if (victim == self->m_iPlayerNum || killer == 0) {
        self->m_iLastKilledBy = killer ? killer : self->m_iPlayerNum;
        self->m_fLastKillTime = (int)((xreal)gHUD.m_flTime + 10.0f);
        if (killer == self->m_iPlayerNum) self->m_iLastKilledBy = self->m_iPlayerNum;
    }
    if (victim) {
        if (!survived) g_PlayerExtraInfo[victim].dead = TRUE;
        g_PlayerExtraInfo[victim].has_c4 = 0;
    }
}

/* 1BA710: ScorePanel_Open */
void ScorePanel_Open(ScorePanel *self)
{
    ScorePanel_RebuildTeams(self);
    if (gHUD.m_iIntermission) {
        V_Panel_setVisible(gViewPort->m_pSpectatorPanel, FALSE);
        UI_CloseAll();
        g_x55234C = 0;
    }
    ClientUI_Command("open Scoreboard");
}
