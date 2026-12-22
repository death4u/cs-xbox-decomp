/* ammo_w7.c - client HUD weapon selection (hlsdk cl_dll/ammo.cpp; decompiled from default.xbe by agent w7).
 * The Xbox build's client code lives in the same image as the game DLL. */
#include "ammo_w7.h"

/* 1ABF30: CHudAmmo_MsgFunc_WeaponList: a weapon's description from the server (pbuf in ecx, iSize in edx).
 * The Xbox build names the grenade, the C4 and the knife itself and keeps the description in rgWeapons
 * (uninitialised fields included) before WeaponsResource::AddWeapon. */
int CHudAmmo_MsgFunc_WeaponList(const char *pszName, int iSize, void *pbuf)
{
    WEAPON Weapon;
    BEGIN_READ(pbuf, iSize);
    const char *s = READ_STRING();
    char *d = Weapon.szName;
    while ((*d++ = *s++)) ;
    Weapon.iAmmoType = READ_CHAR();
    Weapon.iMax1 = READ_BYTE();
    if (Weapon.iMax1 == 255) Weapon.iMax1 = -1;
    Weapon.iAmmo2Type = READ_CHAR();
    Weapon.iMax2 = READ_BYTE();
    if (Weapon.iMax2 == 255) Weapon.iMax2 = -1;
    Weapon.iSlot = READ_CHAR();
    Weapon.iSlotPos = READ_CHAR();
    Weapon.iId = READ_CHAR();
    Weapon.iFlags = READ_BYTE();
    Weapon.iClip = 0;
    if (Weapon.iId == 4) Q_memcpy(Weapon.szName, "weapon_hegrenade", 17);
    else if (Weapon.iId == 6) Q_memcpy(Weapon.szName, "weapon_c4", 10);
    else if (Weapon.iId == 29) Q_memcpy(Weapon.szName, "weapon_knife", 13);
    rgWeapons[Weapon.iId] = Weapon;
    WeaponsResource_AddWeapon(&rgWeapons[Weapon.iId]);
    (void)pszName;
    return 1;
}

/* 1AC3F0: CHudCrosshair_NextColor (this in eax): the next of the five crosshair colours */
void CHudCrosshair_NextColor(CHudCrosshairColor *this)
{
    if (++this->m_iColor > 4) this->m_iColor = 0;
    switch (this->m_iColor) {
    case 1: this->r = 250; this->g = 50; this->b = 50; break;
    case 2: this->r = 50; this->g = 50; this->b = 250; break;
    case 3: this->r = 250; this->g = 250; this->b = 50; break;
    case 4: this->r = 50; this->g = 250; this->b = 250; break;
    default: this->r = 50; this->g = 250; this->b = 50; break;
    }
}

/* the Xbox viewport's menu, then the HUD menu take the slot keys; then the HUD must show weapons */
static inline int W7_SlotInputBlocked(int iSlot)
{
    if (gViewPort && gViewPort->m_pXboxMenu && XboxMenu_SlotInput(gViewPort->m_pXboxMenu, iSlot)) return 1;
    if (gHUD_m_Menu.m_fMenuDisplayed) {
        CHudMenu_SelectMenuItem(&gHUD_m_Menu, iSlot + 1);
        return 1;
    }
    if (iSlot > MAX_WEAPON_SLOTS) return 1;
    if (gHUD_m_fPlayerDead) return 1;
    if (gHUD_m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL)) return 1;
    if (!(gHUD_m_iWeaponBits & (1u << WEAPON_SUIT))) return 1;
    if (!(gHUD_m_iWeaponBits & ~(1u << WEAPON_SUIT))) return 1;
    return 0;
}

/* 1AC1A0: CHudAmmo_SlotInput (iSlot in eax): a slot key; with hud_fastswitch a slot holding one weapon selects it
 * (the Xbox build still opens the selection on it) */
void CHudAmmo_SlotInput(int iSlot)
{
    if (W7_SlotInputBlocked(iSlot)) return;
    int fastSwitch = CVAR_GET_FLOAT("hud_fastswitch") != 0;
    WEAPON *p;
    if (gpActiveSel && gpActiveSel != (WEAPON *)1 && iSlot == gpActiveSel->iSlot) {
        PlaySound("common/wpn_moveselect.wav", 1);
        p = 0;
        if (gpActiveSel && gpActiveSel != (WEAPON *)1) p = WeaponsResource_GetNextActivePos(gpActiveSel->iSlot, gpActiveSel->iSlotPos);
        if (!p) p = WeaponsResource_GetFirstPos(gWR, iSlot);
    } else {
        PlaySound("common/wpn_hudon.wav", 1);
        p = WeaponsResource_GetFirstPos(gWR, iSlot);
        if (p && fastSwitch) {
            if (!WeaponsResource_GetNextActivePos(p->iSlot, p->iSlotPos)) {
                /* only one weapon in the slot: switch to it at once */
                ServerCmd(p->szName);
                g_weaponselect = p->iId;
                g_flWeaponSelectTime = 1.0f;
            }
        }
    }
    if (!p) gpActiveSel = fastSwitch ? 0 : (WEAPON *)1;
    else gpActiveSel = p;
}

/* 1AC320: CHudAmmo_SlotInputPos (iSlot in eax): select the weapon at (iSlot, iPos) directly (Xbox) */
void CHudAmmo_SlotInputPos(int iSlot, int iPos)
{
    if (W7_SlotInputBlocked(iSlot)) return;
    PlaySound("common/wpn_hudon.wav", 1);
    WEAPON *p = rgSlots[iSlot][iPos];
    if (!p) {
        gpActiveSel = 0;
        return;
    }
    ServerCmd(p->szName);
    g_weaponselect = p->iId;
    gpActiveSel = p;
    g_flWeaponSelectTime = CVAR_GET_FLOAT("hud_cyclerestart");
}

static inline int W7_NameIs(const char *a, const char *b, int n)
{
    while (n--) if (*a++ != *b++) return 0;
    return 1;
}

/* 1AC490: CHudAmmo_NextWeapon (Xbox; cdecl): select the next weapon after the current selection, skipping the
 * grenades and the weapon in hand; hud_cyclerestart (s) keeps the place between presses, hud_cyclewrap goes round
 * once more from the first slot, hud_cycleempty includes weapons without ammo.  Not while the C4 is being armed. */
void CHudAmmo_NextWeapon(CHudAmmo *this)
{
    gHUD_m_Menu.m_fMenuDisplayed = 0;
    if ((gHUD_m_iKeyBits & IN_ATTACK) && gpActiveSel && gpActiveSel != (WEAPON *)1 && W7_NameIs(gpActiveSel->szName, "weapon_c4", 10))
        return;
    if ((gHUD_m_iKeyBits & IN_ATTACK) && this->m_pWeapon && W7_NameIs(this->m_pWeapon->szName, "weapon_c4", 10))
        return;
    if (gHUD_m_fPlayerDead || (gHUD_m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL))) return;
    if (!gpActiveSel || gpActiveSel == (WEAPON *)1) gpActiveSel = this->m_pWeapon;
    int pos = 0, slot = 0;
    float flRestart = CVAR_GET_FLOAT("hud_cyclerestart");
    int iWrap = CVAR_GET_FLOAT("hud_cyclewrap") != 0;
    unsigned char bEmpty = CVAR_GET_FLOAT("hud_cycleempty") != 0;
    if (flRestart > 0 && g_flLastCycleTime + flRestart >= gpGlobals->time && gpActiveSel && gpActiveSel != (WEAPON *)1) {
        pos = gpActiveSel->iSlotPos + 1;
        slot = gpActiveSel->iSlot;
    }
    g_flLastCycleTime = gpGlobals->time;
    for (int loop = 0; loop <= iWrap; loop++) {
        for (; slot < MAX_WEAPON_SLOTS; slot++) {
            for (; pos < 21; pos++) {
                WEAPON *wsp = rgSlots[slot][pos];
                if (wsp && !W7_NameIs(wsp->szName, "weapon_flashbang", 17) && !W7_NameIs(wsp->szName, "weapon_hegrenade", 17)
                    && !W7_NameIs(wsp->szName, "weapon_smokegrenade", 20) && wsp != this->m_pWeapon
                    && (bEmpty || WeaponsResource_HasAmmo(gWR, wsp))) {
                    CHudAmmo_SlotInputPos(slot, pos);
                    return;
                }
            }
            pos = 0;
        }
        slot = 0;
    }
    gpActiveSel = 0;
}
