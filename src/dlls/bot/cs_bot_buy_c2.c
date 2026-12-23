/* cs_bot_buy_c2.c - behaviour state Buy (decompiled from default.xbe; ReGameDLL states/cs_bot_buy.cpp) */
#include "cs_bot_c2.h"
enum { PISTOL, SHOTGUN, SUB_MACHINE_GUN, RIFLE, MACHINE_GUN, SNIPER_RIFLE };
enum { PRIMARY_WEAPON_BUY_COUNT = 14 };
typedef struct { int type; bool preferred; const char *menu, *slot; } BuyInfo;      /* where it is in the buy menu */
GLOBAL(BuyInfo, primaryWeaponBuyInfoT[PRIMARY_WEAPON_BUY_COUNT]);                   /* 3807F8 */
GLOBAL(BuyInfo, primaryWeaponBuyInfoCT[PRIMARY_WEAPON_BUY_COUNT]);                  /* 380718 */

static inline bool Chance(float percent) { return g_engfuncs.pfnRandomFloat(0, 100.0f) < percent; }
static inline void Command(CCSBot *me, const char *command) { CBot_ClientCommand(me, command, NULL, NULL, NULL); }
static inline void MenuSelect(CCSBot *me, const char *slot) { CBot_ClientCommand(me, "menuselect", slot, NULL, NULL); }

/* 1854A0: BuyState_OnEnter */
void BuyState_OnEnter(BuyState *self, CCSBot *me)
{
    self->m_retries = 0;
    self->m_doneBuying = false;
    CCSBot_EquipBestWeapon(me);
    self->m_buyDefuseKit = false;
    self->m_buyShield = false;
    if (me->m_iTeam == CT && !me->m_bHasPrimary && cv_bot_allow_shield.value > 0 && me->m_iAccount > 2500) {
        int account = me->m_iAccount;
        self->m_buyShield = Chance(account < 4000 ? 33.3f : 10.0f);
    }
    if (cv_bot_allow_grenades.value > 0) self->m_buyGrenade = Chance(33.3f);
    else self->m_buyGrenade = false;
}

/* 185580: BuyState_OnUpdate */
void BuyState_OnUpdate(BuyState *self, CCSBot *me)
{
    CCSBot_UpdateLookAround(me);
    if (!TheNavAreaListBegin || TheNavAreaListEnd == TheNavAreaListBegin) return;       /* wait for the navigation mesh */

    if (self->m_doneBuying) {
        if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) && V_CHalfLifeMultiplay_IsFreezePeriod(g_pGameRules)) return;
        CCSBot_Idle(me);                                    /* (and on, as in the original) */
    }

    /* what may we buy? */
    BuyInfo *info = me->m_iTeam == TERRORIST ? primaryWeaponBuyInfoT : primaryWeaponBuyInfoCT;
    BuyInfo *weapon[PRIMARY_WEAPON_BUY_COUNT];
    int weaponCount = 0;
    bool allowSniper = Chance(50.0f);
    for (int i = 0; i < PRIMARY_WEAPON_BUY_COUNT; i++, info++)
        if ((info->type == SHOTGUN && cv_bot_allow_shotguns.value > 0) || (info->type == SUB_MACHINE_GUN && cv_bot_allow_sub_machine_guns.value > 0) || (info->type == RIFLE && cv_bot_allow_rifles.value > 0) ||
            (info->type == SNIPER_RIFLE && cv_bot_allow_snipers.value > 0 && allowSniper) || (info->type == MACHINE_GUN && cv_bot_allow_machine_guns.value > 0))
            weapon[weaponCount++] = info;

    if (!(gpGlobals->time - me->m_stateTimestamp > 0.5f)) return;
    Command(me, "buy");
    if (cv_bot_allow_pistols.value > 0) MenuSelect(me, "7");
    if (self->m_buyShield) {
        MenuSelect(me, "8");
        MenuSelect(me, "8");
        MenuSelect(me, "10");
    }
    if (self->m_buyGrenade && !me->m_rgpPlayerItems[WEAPON_SLOT_GRENADE]) {
        MenuSelect(me, "8");
        MenuSelect(me, UTIL_IsTeamAllBots(me->m_iTeam) && Chance(35.0f) ? "3" : "4");
        MenuSelect(me, "10");
    }
    if (weaponCount && !self->m_buyShield) {
        Command(me, "buy");
        if (!me->m_bHasPrimary) {
            /* good ones try one of the better weapons first */
            int which, preferredCount = 0;
            if (self->m_retries == 0 && GetDifficultyLevel() >= BOT_HARD)
                for (int i = 0; i < weaponCount; i++)
                    if (weapon[i]->preferred) preferredCount++;
            if (preferredCount) {
                int skip = g_engfuncs.pfnRandomLong(0, preferredCount - 1);
                for (which = 0; which < weaponCount; which++)
                    if (weapon[which]->preferred && skip-- == 0) break;
            } else which = g_engfuncs.pfnRandomLong(0, weaponCount - 1);
            BuyInfo *choice = weapon[which];
            MenuSelect(me, choice->menu);
            MenuSelect(me, choice->slot);
        }
        MenuSelect(me, "10");
        if (me->m_bHasPrimary) {                            /* ammunition */
            Command(me, "buy");
            MenuSelect(me, "6");
        }
    }
    if (self->m_buyDefuseKit) {
        MenuSelect(me, "8");
        MenuSelect(me, "6");
        MenuSelect(me, "10");
    }
    if (!me->m_bHasPrimary && self->m_retries++ <= 5) {
        me->m_stateTimestamp = gpGlobals->time;             /* it did not work: try again */
        return;
    }
    /* armor and helmet */
    Command(me, "buy");
    MenuSelect(me, "8");
    MenuSelect(me, "2");
    MenuSelect(me, "10");
    self->m_doneBuying = true;
}

/* 185CB0: BuyState_OnExit */
void BuyState_OnExit(BuyState *self, CCSBot *me)
{
    CCSBot_ResetStuckMonitor(me);
    CCSBot_EquipBestWeapon(me);
}
