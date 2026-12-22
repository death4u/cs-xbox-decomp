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
