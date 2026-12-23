/* buy_xbox_c2.c - buying by the menu of the Xbox version, which sends the number of an item (decompiled from default.xbe; not in ReGameDLL) */
#include "gamerules_c2.h"
#include <stdarg.h>

/* teams: bit 0 the counter-terrorists, bit 1 the terrorists; the second set is for maps with a VIP */
typedef struct { const char *pszName; int iId, iCost, iTeams, iTeamsVIP, iSlot, iCode; } buyitem_t;
GLOBAL(buyitem_t, g_BuyItems[]);   /* 37ABA8: ends with an empty name */
enum { SLOT_PRIMARY = 1, SLOT_SECONDARY, ITEM_KEVLAR = 45, ITEM_ASSAULTSUIT, ITEM_DEFUSER = 50, KEVLAR_PRICE = 650, HELMET_PRICE = 350, ASSAULTSUIT_PRICE = 1000, BUYITEM_DEFUSER = 6, ARMOR_VESTHELM_ = 2, WEAPON_SHIELDGUN_ = 2 };
byte IsBuyItemAllowed(const buyitem_t *item, int team);
enum { HUD_PRINTCONSOLE_ = 2, HUD_PRINTCENTER_ = 4 };
int _vsnprintf(char *, unsigned, const char *, va_list);
void CBasePlayer_DropPlayerItem(CBasePlayer *self, const char *pszItemName, int bForced);

/* 15AF50: BuyErrorMessage */
void BuyErrorMessage(CBasePlayer *pPlayer, const char *fmt, ...)
{
    char string[2048];
    va_list args;
    va_start(args, fmt);
    _vsnprintf(string, sizeof(string), fmt, args);
    va_end(args);
    string[sizeof(string) - 1] = 0;   /* missing in the original */
    ClientPrint(pPlayer->pev, HUD_PRINTCONSOLE_, string, NULL, NULL);
}

/* 15AFE0: DropWeaponOfSlot (makes room for a new weapon) */
void DropWeaponOfSlot(CBasePlayer *pPlayer, int slot)
{
    if (slot != SLOT_PRIMARY && slot != SLOT_SECONDARY) return;
    CBaseEntity *pItem = pPlayer->m_rgpPlayerItems[slot];
    if (pItem) CBasePlayer_DropPlayerItem(pPlayer, STRING(pItem->pev->classname), TRUE);
}

static void Pay(CBasePlayer *pPlayer, int price) { CBasePlayer_AddAccount(pPlayer, -price, TRUE); }

/* 15B030: BuyArmor */
void BuyArmor(CBasePlayer *pPlayer, const buyitem_t *item)
{
    entvars_t *pev = pPlayer->pev;
    BOOL bFullArmor = pev->armorvalue >= 100, bHelmet = pPlayer->m_iKevlar == ARMOR_VESTHELM_;
    int price;
    if (bFullArmor && bHelmet) {
        ClientPrint(pev, HUD_PRINTCENTER_, "#Already_Have_Kevlar_Helmet", NULL, NULL);
        return;
    }
    if (bFullArmor && item->iCode == ITEM_KEVLAR) {
        ClientPrint(pev, HUD_PRINTCENTER_, "#Already_Have_Kevlar", NULL, NULL);
        return;
    }
    if (item->iCode == ITEM_ASSAULTSUIT) {
        if (bFullArmor && !bHelmet && pPlayer->m_iAccount >= HELMET_PRICE) {
            price = HELMET_PRICE;
            ClientPrint(pev, HUD_PRINTCENTER_, "#Already_Have_Kevlar_Bought_Helmet", NULL, NULL);
        } else if (!bFullArmor && bHelmet && pPlayer->m_iAccount >= KEVLAR_PRICE) {
            price = KEVLAR_PRICE;
            ClientPrint(pev, HUD_PRINTCENTER_, "#Already_Have_Helmet_Bought_Kevlar", NULL, NULL);
        } else if (pPlayer->m_iAccount >= ASSAULTSUIT_PRICE) price = ASSAULTSUIT_PRICE;
        else goto noMoney;
        CBasePlayer_GiveNamedItem(pPlayer, "item_assaultsuit");
    } else {
        if (pPlayer->m_iAccount < KEVLAR_PRICE) goto noMoney;
        price = KEVLAR_PRICE;
        CBasePlayer_GiveNamedItem(pPlayer, bHelmet ? "item_assaultsuit" : "item_kevlar");
    }
    Pay(pPlayer, price);
    return;
noMoney:
    BuyErrorMessage(pPlayer, "You do not have enough\nmoney ($%d)\n to buy a \"%s\" ($%d)!\n", pPlayer->m_iAccount, item->pszName, item->iCost);
}

/* 15B240: BuyListItem */
void BuyListItem(CBasePlayer *pPlayer, const buyitem_t *item)
{
    if (!IsBuyItemAllowed(item, pPlayer->m_iTeam)) {
        BuyErrorMessage(pPlayer, "You are not allowed to\n buy a \"%s\"!\n", item->pszName);
        return;
    }
    BOOL bGun = item->iSlot == SLOT_PRIMARY || item->iSlot == SLOT_SECONDARY;
    if (bGun && !CBasePlayer_CanBuyMoreWeapons(pPlayer)) {
        BuyErrorMessage(pPlayer, "Unable to buy.\nWeapon limit reached.\n");
        return;
    }
    if (!CBasePlayer_CanPlayerBuy(pPlayer, TRUE)) return;
    if (item->iCode == ITEM_KEVLAR || item->iCode == ITEM_ASSAULTSUIT) {
        BuyArmor(pPlayer, item);
        return;
    }
    if (pPlayer->m_iAccount < item->iCost) {
        BuyErrorMessage(pPlayer, "You do not have enough\nmoney ($%d) to\nbuy a \"%s\" ($%d)!\n", pPlayer->m_iAccount, item->pszName, item->iCost);
        return;
    }
    DropWeaponOfSlot(pPlayer, item->iSlot);
    if (item->iId == WEAPON_SHIELDGUN_) DropSecondary(pPlayer);   /* the shield is used with a pistol only */
    else if (item->iSlot == SLOT_SECONDARY && CBasePlayer_HasShieldFn(pPlayer)) DropPrimary(pPlayer);
    CBasePlayer_GiveNamedItem(pPlayer, item->pszName);
    Pay(pPlayer, item->iCost);
    if (bGun) CBasePlayer_CountWeaponPurchase(pPlayer);
}

/* 15B360: XboxUIServer_BuyItemCode */
void XboxUIServer_BuyItemCode(CBasePlayer *player, int code)
{
    const buyitem_t *item = g_BuyItems;
    while (item->pszName && item->iCode != code) item++;
    if (!item->pszName) BuyErrorMessage(player, "XBoxUIServer_BuyItemCode: ERROR: unknown item #%d\n", code);
    else if (code == ITEM_DEFUSER) BuyItem(player, BUYITEM_DEFUSER);
    else BuyListItem(player, item);
}

/* 15B3D0: IsBuyItemAllowed */
byte IsBuyItemAllowed(const buyitem_t *item, int team)
{
    /* meant to be the defuse kit on maps without a bomb, but its id is not its code */
    if (!g_pGameRules->m_bMapHasBombZone && item->iId == ITEM_DEFUSER) return FALSE;
    int mask = team == TERRORIST ? 2 : team == CT ? 1 : 0;
    return ((g_pGameRules->m_iMapHasVIPSafetyZone == 1 ? item->iTeamsVIP : item->iTeams) & mask) != 0;
}
