/* client_command_c2.c - console commands of the players: menus, votes, radio, ammunition (decompiled from default.xbe; ReGameDLL client.cpp) */
#include "gamerules_c2.h"

typedef struct { CNetPlayer *first, *last; } netplayers_t;   /* the players of the Xbox session (0x60 bytes each) */
GLOBAL(netplayers_t, g_NetPlayers);          /* 554244 */
GLOBAL(char, g_szNextMap[64]);               /* 526EC0 */
GLOBAL(char, g_szMissionBriefing[512]);      /* 527890 */
GLOBAL(float, g_flTimeLimit);                /* 552A94 */
int rand(void);

/* 13E600: HandleRadioAliasCommands (radio messages by name, for the voice commands of the Xbox) */
BOOL HandleRadioAliasCommands(CBasePlayer *pPlayer, const char *pszCommand)
{
    static const struct { const char *alias; void (*func)(CBasePlayer *, int); int slot; } radioInfo[] = {
        { "coverme", Radio1, 1 }, { "takepoint", Radio1, 2 }, { "holdpos", Radio1, 3 }, { "regroup", Radio1, 4 }, { "followme", Radio1, 5 }, { "takingfire", Radio1, 6 },
        { "go", Radio2, 1 }, { "fallback", Radio2, 2 }, { "sticktog", Radio2, 3 }, { "getinpos", Radio2, 4 }, { "stormfront", Radio2, 5 }, { "report", Radio2, 6 },
        { "roger", Radio3, 1 }, { "enemyspot", Radio3, 2 }, { "needbackup", Radio3, 3 }, { "sectorclear", Radio3, 4 }, { "inposition", Radio3, 5 },
        { "reportingin", Radio3, 6 }, { "getout", Radio3, 7 }, { "negative", Radio3, 8 }, { "enemydown", Radio3, 9 },
    };
    for (unsigned i = 0; i < sizeof(radioInfo) / sizeof(radioInfo[0]); i++)
        if (FStrEq(pszCommand, radioInfo[i].alias)) {
            radioInfo[i].func(pPlayer, radioInfo[i].slot);
            return TRUE;
        }
    if (FStrEq(pszCommand, "needhelp")) {
        if (rand() % 2 == 0) Radio3(pPlayer, 3);   /* need backup */
        else Radio1(pPlayer, 6);                   /* taking fire */
        return TRUE;
    }
    return FALSE;
}

/* 13EF80: BuyGunAmmo (one box; bBlinkMoney: say so when the money is not enough) */
byte BuyGunAmmo(CBasePlayer *pPlayer, CBasePlayerWeapon *weapon, int bBlinkMoney)
{
    int cost;
    const char *classname;
    if (!CBasePlayer_CanPlayerBuy(pPlayer, TRUE)) return FALSE;
    /* ensure that the weapon uses ammo */
    int nAmmo = V_CBasePlayerItem_PrimaryAmmoIndex(weapon);
    if (nAmmo == -1) return FALSE;
    /* can only buy if the player does not already have full ammo */
    if (pPlayer->m_rgAmmo[nAmmo] >= g_ItemInfoArray[weapon->m_iId].iMaxAmmo1) return FALSE;
    switch (weapon->m_iId) {
    case WEAPON_AWP: cost = 125; classname = "ammo_338magnum"; break;
    case WEAPON_SCOUT: case WEAPON_G3SG1: case WEAPON_AK47: cost = 80; classname = "ammo_762nato"; break;
    case WEAPON_XM1014: case WEAPON_M3: cost = 65; classname = "ammo_buckshot"; break;
    case WEAPON_MAC10: case WEAPON_UMP45: case WEAPON_USP: cost = 25; classname = "ammo_45acp"; break;
    case WEAPON_M249: cost = 60; classname = "ammo_556natobox"; break;
    case WEAPON_FIVESEVEN: case WEAPON_P90: case 2: cost = 50; classname = "ammo_57mm"; break;
    case WEAPON_ELITE: case WEAPON_GLOCK18: case WEAPON_MP5N: case WEAPON_TMP: cost = 20; classname = "ammo_9mm"; break;
    case WEAPON_DEAGLE: cost = 40; classname = "ammo_50ae"; break;
    case WEAPON_P228: cost = 50; classname = "ammo_357sig"; break;
    case WEAPON_AUG: case WEAPON_SG550: case WEAPON_GALIL: case WEAPON_FAMAS: case WEAPON_M4A1: case WEAPON_SG552: cost = 60; classname = "ammo_556nato"; break;
    default:
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Tried to buy ammo for an unrecognized gun\n");
        return FALSE;
    }
    if (pPlayer->m_iAccount >= cost) {   /* purchase the ammo if the player has enough money */
        CBasePlayer_GiveNamedItem(pPlayer, classname);
        CBasePlayer_AddAccount(pPlayer, -cost, TRUE);
        if (pPlayer->m_rgAmmo[nAmmo] > g_ItemInfoArray[weapon->m_iId].iMaxAmmo1) pPlayer->m_rgAmmo[nAmmo] = g_ItemInfoArray[weapon->m_iId].iMaxAmmo1;
        return TRUE;
    }
    if (bBlinkMoney & 0xFF) {
        ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money", NULL, NULL);
        BlinkAccount(pPlayer, 2);
    }
    return FALSE;
}

/* 13F180: BuyAmmo (a box for every weapon in the slot) */
byte BuyAmmo(CBasePlayer *pPlayer, int nSlot, int bBlinkMoney)
{
    if (!CBasePlayer_CanPlayerBuy(pPlayer, TRUE) || !(pPlayer->m_signals.m_flState & SIGNAL_BUY)) return FALSE;
    if (nSlot < PRIMARY_WEAPON_SLOT || nSlot > PISTOL_SLOT) return FALSE;
    CBasePlayerItem *pItem = pPlayer->m_rgpPlayerItems[nSlot];
    pPlayer->m_iLastAmmoSlotBought = nSlot;
    if (!pItem) return FALSE;
    while (pItem) {
        if (!BuyGunAmmo(pPlayer, (CBasePlayerWeapon *)pItem, bBlinkMoney)) return FALSE;
        pItem = pItem->m_pNext;
    }
    return TRUE;
}

/* 13F1F0: EntityFromUserID */
CBaseEntity *EntityFromUserID(int userID)
{
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *pTempPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
        if (pTempPlayer->m_iTeam != UNASSIGNED && userID == g_engfuncs.pfnGetPlayerUserId(ENT(pEntity->pev))) return pEntity;
    }
    return NULL;
}

/* 13F2C0: CountPlayersInServer (players of the Xbox session that have joined a team) */
int CountPlayersInServer(void)
{
    int count = 0;
    for (CNetPlayer *p = g_NetPlayers.first; p != g_NetPlayers.last; p++) {
        int team = p->m_teamAndFlags >> 2 & 7;
        if (team != UNASSIGNED && team <= SPECTATOR) count++;
    }
    return count;
}

enum { VGUI_Menu_Team = 2, VGUI_Menu_Buy = 28, VGUI_Menu_Buy_Pistol, VGUI_Menu_Buy_ShotGun, VGUI_Menu_Buy_Rifle, VGUI_Menu_Buy_SubMachineGun, VGUI_Menu_Buy_MachineGun, VGUI_Menu_Buy_Item };
enum { KEY_1 = 1, KEY_2 = 2, KEY_3 = 4, KEY_4 = 8, KEY_5 = 0x10, KEY_6 = 0x20, KEY_7 = 0x40, KEY_8 = 0x80, KEY_9 = 0x100, KEY_0 = 0x200 };   /* the slots a menu accepts */

static void OpenMenu(CBasePlayer *player, int vguiMenu, int menu, int keys, const char *oldMenu)
{
    ShowVGUIMenu(player, keys, vguiMenu, oldMenu);
    player->m_iMenu = menu;
}

/* "vote <user id>": vote for kicking a team mate */
static void Command_Vote(CBasePlayer *player)
{
    if (player->m_flNextVoteTime > gpGlobals->time) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Wait_3_Seconds", NULL, NULL);
        return;
    }
    player->m_flNextVoteTime = (xreal)gpGlobals->time + 3;
    if (player->m_iTeam == UNASSIGNED) return;
    int iVoteID = 0, nArgs = CMD_ARGC_();
    const char *arg = CMD_ARGV_(1);
    int len = strlen_(arg);
    if (nArgs == 2 && len > 0 && len <= 6) iVoteID = atol(arg);
    if (iVoteID <= 0) {
        ListPlayers(player);
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_vote_usage", NULL, NULL);
        return;
    }
    if (CountTeamPlayers(player->m_iTeam, TRUE) < 3) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Cannot_Vote_With_Less_Than_Three", NULL, NULL);
        return;
    }
    CBaseEntity *pKickEntity = EntityFromUserID(iVoteID);
    if (!pKickEntity) {
        ListPlayers(player);
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_vote_player_not_found", UTIL_dtos1(iVoteID), NULL);
        return;
    }
    CBasePlayer *pKickPlayer = GetClassPtr_CBasePlayer(pKickEntity->pev);
    if (pKickPlayer->m_iTeam != player->m_iTeam) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_vote_players_on_your_team", NULL, NULL);
        return;
    }
    if (pKickPlayer == player) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_vote_not_yourself", NULL, NULL);
        return;
    }
    ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_vote_cast", UTIL_dtos1(iVoteID), NULL);
    player->m_iCurrentKickVote = iVoteID;
    ProcessKickVote(player, pKickPlayer);
}

/* "votemap <map number>" */
static void Command_VoteMap(CHalfLifeMultiplay *rules, CBasePlayer *player)
{
    if (player->m_flNextVoteTime > gpGlobals->time) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Wait_3_Seconds", NULL, NULL);
        return;
    }
    player->m_flNextVoteTime = (xreal)gpGlobals->time + 15;
    if (player->m_iTeam == UNASSIGNED) return;
    if (gpGlobals->time < 180) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Cannot_Vote_Map", NULL, NULL);
        return;
    }
    BOOL bFailed = FALSE;
    if (CMD_ARGC_() != 2 || strlen_(CMD_ARGV_(1)) > 5) bFailed = TRUE;
    int iVote = atol(CMD_ARGV_(1));
    if (iVote < 1 || iVote > 100) bFailed = TRUE;
    if (iVote > GetMapCount() || bFailed) {
        CHalfLifeMultiplay_DisplayMaps(rules, player, 0);
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_votemap_usage", NULL, NULL);
        return;
    }
    if (CountPlayersInServer() < 2) {
        ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Cannot_Vote_Need_More_People", NULL, NULL);
        return;
    }
    ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_voted_for_map", UTIL_dtos1(iVote), NULL);
    CHalfLifeMultiplay_ProcessMapVote(rules, player, iVote);
}

static void Command_TimeLeft(CBasePlayer *player)
{
    if (!(player->m_iTimeCheckAllowed < gpGlobals->time)) return;
    if (cv_mp_timelimit.value != 0) {
        int iTimeRemaining = (int)((xreal)g_flTimeLimit - gpGlobals->time);
        if (iTimeRemaining < 0) iTimeRemaining = 0;
        int seconds = iTimeRemaining % 60, minutes = iTimeRemaining / 60;
        char secs[4];
        const char *s = UTIL_dtos2(seconds);
        if (seconds < 10) {
            secs[0] = '0';
            secs[1] = s[0];
        } else {
            secs[0] = s[0];
            secs[1] = s[1];
        }
        secs[2] = 0;
        ClientPrint(player->pev, HUD_PRINTTALK, "#Game_timelimit", UTIL_dtos1(minutes), secs);
    } else
        ClientPrint(player->pev, HUD_PRINTTALK, "#Game_no_timelimit", NULL, NULL);
    player->m_iTimeCheckAllowed = (int)((xreal)gpGlobals->time + 1);
}

static void OpenBuyItemMenu(CHalfLifeMultiplay *rules, CBasePlayer *player)
{
    if (!(player->m_signals.m_flState & SIGNAL_BUY)) return;
    BOOL bCT = player->m_iTeam == CT;
    const char *menu;
    if (rules->m_bMapHasBombTarget == TRUE) menu = bCT ? "#DCT_BuyItem" : "#DT_BuyItem";
    else menu = bCT ? "#CT_BuyItem" : "#T_BuyItem";
    int keys = KEY_1 | KEY_2 | KEY_3 | KEY_4 | KEY_5 | KEY_7 | KEY_0;
    if (bCT) keys |= rules->m_bMapHasBombTarget == TRUE ? KEY_6 | KEY_8 : KEY_8;   /* defuse kit, shield */
    OpenMenu(player, VGUI_Menu_Buy_Item, Menu_BuyItem, keys, menu);
}

/* buys ammunition for a slot until it is full or the money is gone */
static void BuyAllAmmo(CBasePlayer *player, int slot)
{
    if ((player->m_signals.m_flState & SIGNAL_BUY) && BuyAmmo(player, slot, TRUE))
        while (BuyAmmo(player, slot, FALSE)) ;
}

static void OpenBuySubMenu(CHalfLifeMultiplay *rules, CBasePlayer *player, int slot)
{
    BOOL bCT = player->m_iTeam == CT, bVIPMap = rules->m_iMapHasVIPSafetyZone == 1, bVIPMapT = bVIPMap && player->m_iTeam == TERRORIST;
    switch (slot) {
    case 1:
        if (bCT) OpenMenu(player, VGUI_Menu_Buy_Pistol, Menu_BuyPistol, KEY_1 | KEY_2 | KEY_3 | KEY_4 | KEY_6 | KEY_0, "#CT_BuyPistol");
        else OpenMenu(player, VGUI_Menu_Buy_Pistol, Menu_BuyPistol, KEY_1 | KEY_2 | KEY_3 | KEY_4 | KEY_5 | KEY_0, "#T_BuyPistol");
        break;
    case 2:
        if (bVIPMapT) OpenMenu(player, VGUI_Menu_Buy_ShotGun, Menu_BuyShotgun, KEY_0, "#AS_BuyShotgun");
        else OpenMenu(player, VGUI_Menu_Buy_ShotGun, Menu_BuyShotgun, KEY_1 | KEY_2 | KEY_0, "#BuyShotgun");
        break;
    case 3:
        if (bVIPMap) {
            if (bCT) OpenMenu(player, VGUI_Menu_Buy_SubMachineGun, Menu_BuySubMachineGun, KEY_1 | KEY_2 | KEY_3 | KEY_5 | KEY_0, "#AS_CT_BuySubMachineGun");
            else OpenMenu(player, VGUI_Menu_Buy_SubMachineGun, Menu_BuySubMachineGun, KEY_4 | KEY_5 | KEY_0, "#AS_T_BuySubMachineGun");
        } else {
            if (bCT) OpenMenu(player, VGUI_Menu_Buy_SubMachineGun, Menu_BuySubMachineGun, KEY_1 | KEY_2 | KEY_3 | KEY_5 | KEY_0, "#CT_BuySubMachineGun");
            else OpenMenu(player, VGUI_Menu_Buy_SubMachineGun, Menu_BuySubMachineGun, KEY_1 | KEY_3 | KEY_4 | KEY_5 | KEY_0, "#T_BuySubMachineGun");
        }
        break;
    case 4:
        if (bVIPMap) {
            if (bCT) OpenMenu(player, VGUI_Menu_Buy_Rifle, Menu_BuyRifle, KEY_1 | KEY_2 | KEY_3 | KEY_6 | KEY_0, "#AS_CT_BuyRifle");
            else OpenMenu(player, VGUI_Menu_Buy_Rifle, Menu_BuyRifle, KEY_1 | KEY_2 | KEY_5 | KEY_0, "#AS_T_BuyRifle");
        } else
            OpenMenu(player, VGUI_Menu_Buy_Rifle, Menu_BuyRifle, 0xFF | KEY_0, bCT ? "#CT_BuyRifle" : "#T_BuyRifle");
        break;
    case 5:
        if (bVIPMapT) OpenMenu(player, VGUI_Menu_Buy_MachineGun, Menu_BuyMachineGun, KEY_0, "#AS_T_BuyMachineGun");
        else OpenMenu(player, VGUI_Menu_Buy_MachineGun, Menu_BuyMachineGun, KEY_1 | KEY_0, "#BuyMachineGun");
        break;
    case 6: BuyAllAmmo(player, PRIMARY_WEAPON_SLOT); break;
    case 7: BuyAllAmmo(player, PISTOL_SLOT); break;
    case 8: OpenBuyItemMenu(rules, player); break;
    }
}

/* "menuselect <slot>": what it means depends on the menu that is open */
static void Command_MenuSelect(CHalfLifeMultiplay *rules, CBasePlayer *player)
{
    int slot = atol(CMD_ARGV_(1));
    if (slot == 10) player->m_iMenu = Menu_OFF;   /* exit */
    switch (player->m_iMenu) {
    case Menu_OFF: break;
    case Menu_ChooseTeam:
        if (HandleMenu_ChooseTeam(player, slot)) break;
        if (player->m_iJoiningState == JOINED) OpenMenu(player, VGUI_Menu_Team, Menu_ChooseTeam, KEY_1 | KEY_2 | KEY_5 | KEY_0, "#IG_Team_Select");
        else OpenMenu(player, VGUI_Menu_Team, Menu_ChooseTeam, KEY_1 | KEY_2 | KEY_5, "#Team_Select");
        break;
    case Menu_IGChooseTeam: HandleMenu_ChooseTeam(player, slot); break;
    case Menu_ChooseAppearance: HandleMenu_ChooseAppearance(player, slot); break;
    case Menu_Buy: OpenBuySubMenu(rules, player, slot); break;
    case Menu_BuyPistol: BuyPistol(player, slot); break;
    case Menu_BuyShotgun: BuyShotgun(player, slot); break;
    case Menu_BuySubMachineGun: BuySubMachineGun(player, slot); break;
    case Menu_BuyRifle: BuyRifle(player, slot); break;
    case Menu_BuyMachineGun: BuyMachineGun(player, slot); break;
    case Menu_BuyItem: BuyItem(player, slot); break;
    case Menu_Radio1: Radio1(player, slot); break;
    case Menu_Radio2: Radio2(player, slot); break;
    case Menu_Radio3: Radio3(player, slot); break;
    default: g_engfuncs.pfnAlertMessage(AT_CONSOLE, "ClientCommand(): Invalid menu selected\n"); break;
    }
}

/* "switch <player index>": the host moves a player to the other team */
static void Command_Switch(edict_t *pEntity)
{
    CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(atol(CMD_ARGV_(1)));
    if (!player) return;
    switch (player->m_iTeam) {
    case UNASSIGNED: ClientPrint(&pEntity->v, HUD_PRINTCENTER, "#Cannot_Switch_From_Unassigned", NULL, NULL); break;
    case TERRORIST:
        player->m_iLastTeamChangeRound = -1;   /* allowed at any time */
        HandleMenu_ChooseTeam(player, CT);
        break;
    case CT:
        player->m_iLastTeamChangeRound = -1;
        HandleMenu_ChooseTeam(player, TERRORIST);
        break;
    case SPECTATOR: ClientPrint(&pEntity->v, HUD_PRINTCENTER, "#Cannot_Switch_From_Spectator", NULL, NULL); break;
    }
}

static void Command_ChooseTeam(CHalfLifeMultiplay *rules, CBasePlayer *player)
{
    if (player->m_iMenu == Menu_ChooseAppearance) return;
    if (player->m_bReceivesNoMoneyNextRound && player->pev->deadflag != DEAD_NO) {
        ClientPrint(player->pev, HUD_PRINTCENTER, "#Only_1_Team_Change", NULL, NULL);
        return;
    }
    BOOL bVIP = rules->m_iMapHasVIPSafetyZone == 1 && player->m_iJoiningState == JOINED && player->m_iTeam == CT;
    BOOL bSpectate = V_CHalfLifeMultiplay_IsFreezePeriod(g_pGameRules) || player->pev->deadflag != DEAD_NO;
    const char *menu = bVIP ? bSpectate ? "#IG_VIP_Team_Select_Spect" : "#IG_VIP_Team_Select" : bSpectate ? "#IG_Team_Select_Spect" : "#IG_Team_Select";
    OpenMenu(player, VGUI_Menu_Team, Menu_ChooseTeam, KEY_1 | KEY_2 | KEY_5 | KEY_0 | (bVIP ? KEY_3 : 0) | (bSpectate ? KEY_6 : 0), menu);
}

/* commands of living players only */
static void LivingPlayerCommand(CHalfLifeMultiplay *rules, edict_t *pEntity, CBasePlayer *player, const char *pcmd)
{
    if (FStrEq(pcmd, "nightvision")) {
        if (!player->m_bHasNightVision) return;
        BOOL bOn = !player->m_bNightVisionOn;
        edict_t *ed = ENT(player->pev);
        EMIT_SOUND(ed, CHAN_ITEM, bOn ? "items/nvg_on.wav" : "items/nvg_off.wav", g_engfuncs.pfnRandomFloat(0.92f, 1), 0.8f);
        MESSAGE_BEGIN(MSG_ONE, gmsgNVGToggle, NULL, ENT(player->pev));
        WRITE_BYTE(bOn);
        MESSAGE_END();
        player->m_bNightVisionOn = bOn;
        return;
    }
    if (HandleRadioAliasCommands(player, pcmd)) return;
    if (FStrEq(pcmd, "radio1")) {
        ShowMenu(player, KEY_1 | KEY_2 | KEY_3 | KEY_4 | KEY_5 | KEY_6 | KEY_0, -1, FALSE, "#RadioA");
        player->m_iMenu = Menu_Radio1;
    } else if (FStrEq(pcmd, "radio2")) {
        ShowMenu(player, KEY_1 | KEY_2 | KEY_3 | KEY_4 | KEY_5 | KEY_6 | KEY_0, -1, FALSE, "#RadioB");
        player->m_iMenu = Menu_Radio2;
    } else if (FStrEq(pcmd, "radio3")) {
        ShowMenu(player, 0x3FF, -1, FALSE, "#RadioC");
        player->m_iMenu = Menu_Radio3;
    } else if (FStrEq(pcmd, "drop")) CBasePlayer_DropPlayerItem(player, CMD_ARGV_(1), TRUE);
    else if (FStrEq(pcmd, "fov")) return;
    else if (FStrEq(pcmd, "use")) CBasePlayer_SelectItem(player, CMD_ARGV_(1));
    else if (strstr(pcmd, "weapon_") == pcmd) CBasePlayer_SelectItem(player, pcmd);
    else if (FStrEq(pcmd, "lastinv")) CBasePlayer_SelectLastItem(player);
    else if (FStrEq(pcmd, "buyammo1")) {
        if (player->m_signals.m_flState & SIGNAL_BUY) BuyAmmo(player, PRIMARY_WEAPON_SLOT, TRUE);
    } else if (FStrEq(pcmd, "buyammo2")) {
        if (player->m_signals.m_flState & SIGNAL_BUY) BuyAmmo(player, PISTOL_SLOT, TRUE);
    } else if (FStrEq(pcmd, "buyequip")) OpenBuyItemMenu(rules, player);
    else if (FStrEq(pcmd, "buy")) {
        if (player->m_signals.m_flState & SIGNAL_BUY) OpenMenu(player, VGUI_Menu_Buy, Menu_Buy, 0xFF | KEY_0, "#Buy");
    } else if (!V_CHalfLifeMultiplay_ClientCommand(g_pGameRules, player, pcmd)) {
        char command[128];
        /* tell the user they entered an unknown command; check the length of the command (prevents crash), max total length is 192 ... and we're adding a string below ("Unknown command: %s\n") */
        strncpy(command, pcmd, 127);
        command[127] = 0;
        ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "#Game_unknown_command", command, NULL);
    }
}

/* 13F2F0: ClientCommand (called each time a player uses a "cmd" command, from the console or a menu) */
void ClientCommand(edict_t *pEntity)
{
    const char *pcmd = CMD_ARGV_(0);
    CHalfLifeMultiplay *rules = g_pGameRules;
    if (!pEntity->pvPrivateData) return;   /* is the client spawned yet? */
    CBasePlayer *player = GetClassPtr_CBasePlayer(&pEntity->v);
    if (FStrEq(pcmd, "say")) Host_Say(pEntity, FALSE);
    else if (FStrEq(pcmd, "say_team")) Host_Say(pEntity, TRUE);
    else if (FStrEq(pcmd, "fullupdate")) CBasePlayer_ForceClientDllUpdate(player);
    else if (FStrEq(pcmd, "vote")) Command_Vote(player);
    else if (FStrEq(pcmd, "listmaps")) CHalfLifeMultiplay_DisplayMaps(rules, player, 0);
    else if (FStrEq(pcmd, "votemap")) Command_VoteMap(rules, player);
    else if (FStrEq(pcmd, "changemap")) {
        if (gpGlobals->time < 60 && !Xbox_IsSinglePlayer() && !Xbox_IsTraining()) ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Cannot_Change_Map", NULL, NULL);
        else Xbox_LoadMap(g_szNextMap);
    } else if (FStrEq(pcmd, "timeleft")) Command_TimeLeft(player);
    else if (FStrEq(pcmd, "listplayers")) ListPlayers(player);
    else if (FStrEq(pcmd, "menuselect")) Command_MenuSelect(rules, player);
    else if (FStrEq(pcmd, "switch")) Command_Switch(pEntity);
    else if (FStrEq(pcmd, "switch_to_counter_terrorist")) HandleMenu_ChooseTeam(player, CT);
    else if (FStrEq(pcmd, "switch_to_terrorist")) HandleMenu_ChooseTeam(player, TERRORIST);
    else if (FStrEq(pcmd, "switch_to_spectator")) HandleMenu_ChooseTeam(player, 6);
    else if (FStrEq(pcmd, "switch_to_auto")) {
        if (!HandleMenu_ChooseTeam(player, 5) && player->pev->deadflag == DEAD_NO) HandleMenu_ChooseTeam(player, 6);   /* no room: watch */
    } else if (FStrEq(pcmd, "chooseteam")) Command_ChooseTeam(rules, player);
    else if (FStrEq(pcmd, "showbriefing")) {
        if (player->m_iMenu != Menu_OFF || !g_szMissionBriefing[0] || player->m_iTeam == UNASSIGNED || (player->m_afPhysicsFlags & PFLAG_OBSERVER)) return;
        MenuPrint(player, g_szMissionBriefing);
        player->m_bMissionBriefing = TRUE;
    } else if (FStrEq(pcmd, "ignoremsg")) {
        if (player->m_iIgnoreGlobalChat == 0) {
            player->m_iIgnoreGlobalChat = 1;
            ClientPrint(player->pev, HUD_PRINTCENTER, "#Ignore_Broadcast_Messages", NULL, NULL);
        } else if (player->m_iIgnoreGlobalChat == 1) {
            player->m_iIgnoreGlobalChat = 2;
            ClientPrint(player->pev, HUD_PRINTCENTER, "#Ignore_Broadcast_Team_Messages", NULL, NULL);
        } else {
            player->m_iIgnoreGlobalChat = 0;
            ClientPrint(player->pev, HUD_PRINTCENTER, "#Accept_All_Messages", NULL, NULL);
        }
    } else if (FStrEq(pcmd, "ignorerad")) {
        player->m_bIgnoreRadio = !player->m_bIgnoreRadio;
        ClientPrint(player->pev, HUD_PRINTCENTER, player->m_bIgnoreRadio ? "#Ignore_Radio" : "#Accept_Radio", NULL, NULL);
    } else if (FStrEq(pcmd, "become_vip")) {
        if (player->m_iJoiningState == JOINED && player->m_iTeam == CT) CHalfLifeMultiplay_AddToVIPQueue(rules, player);
        else ClientPrint(player->pev, HUD_PRINTCENTER, "#Command_Not_Available", NULL, NULL);
    } else if (FStrEq(pcmd, "spectate") && (player->pev->flags & FL_PROXY)) HandleMenu_ChooseTeam(player, 6);   /* clients wants to become a spectator */
    else if (FStrEq(pcmd, "specmode")) {   /* new spectator mode */
        if (player->pev->iuser1) CBasePlayer_Observer_SetMode(player, atol(CMD_ARGV_(1)));
    } else if (FStrEq(pcmd, "follownext")) {   /* follow next player */
        if (player->pev->iuser1) CBasePlayer_Observer_FindNextPlayer(player, atol(CMD_ARGV_(1)) != 0);
    } else if (!V_CHalfLifeMultiplay_ClientCommand_DeadOrAlive(g_pGameRules, player, pcmd) && player->pev->deadflag == DEAD_NO)
        LivingPlayerCommand(rules, pEntity, player, pcmd);
}
