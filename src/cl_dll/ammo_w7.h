#ifndef AMMO_W7_H
#define AMMO_W7_H
/* ammo_w7.h: client HUD weapon selection types and globals (agent w7; hlsdk cl_dll/ammo.h, parsemsg.cpp) */
#include "mathlib.h"
#ifdef XREAL_X87
#pragma GCC optimize("excess-precision=standard")
#endif

/* WEAPON (hlsdk ammo.h; the Xbox build has one more int before iId) */
typedef struct WEAPON {
    char szName[128];           /* 000 */
    int iAmmoType;              /* 080 */
    int iAmmo2Type;             /* 084 */
    int iMax1;                  /* 088 */
    int iMax2;                  /* 08C */
    int iSlot;                  /* 090 */
    int iSlotPos;               /* 094 */
    int iFlags;                 /* 098 */
    int iXbox9C;                /* 09C */
    int iId;                    /* 0A0 */
    int iClip;                  /* 0A4 */
    int iCount;                 /* 0A8 */
    char rest[0x14C - 0xAC];    /* 0AC: sprites and rectangles */
} WEAPON;
_Static_assert(sizeof(WEAPON) == 0x14C, "WEAPON");

#define MAX_WEAPONS 32
#define MAX_WEAPON_SLOTS 5
#define MAX_WEAPON_POSITIONS 22   /* the Xbox build's row length of rgSlots (hlsdk: MAX_WEAPONS) */
GLOBAL(WEAPON, rgWeapons[MAX_WEAPONS]);          /* 545B08 (WeaponsResource::rgWeapons) */
GLOBAL(WEAPON *, rgSlots[MAX_WEAPON_SLOTS][MAX_WEAPON_POSITIONS]); /* 548488 (WeaponsResource::rgSlots) */
GLOBAL(WEAPON *, gpActiveSel);                   /* 548730: the selection in the weapon menu (1: the menu is up with nothing) */
GLOBAL(WEAPON *, gpLastSel);                     /* 548734 */
void WeaponsResource_AddWeapon(WEAPON *wp);      /* 1AAB50 (esi = wp) */

/* parsemsg.cpp: the message reader */
GLOBAL(int, giRead);                             /* 548F3C */
GLOBAL(unsigned char *, gpBuf);                  /* 548F40 */
GLOBAL(int, giBadRead);                          /* 548F44 */
GLOBAL(int, giSize);                             /* 548F48 */
static inline void BEGIN_READ(void *buf, int size) { giRead = 0; giBadRead = 0; giSize = size; gpBuf = (unsigned char *)buf; }
static inline int READ_CHAR(void)
{
    if (giRead + 1 > giSize) { giBadRead = 1; return -1; }
    return (signed char)gpBuf[giRead++];
}
static inline int READ_BYTE(void)
{
    if (giRead + 1 > giSize) { giBadRead = 1; return -1; }
    return gpBuf[giRead++];
}
char *READ_STRING(void);                         /* 1D5E10 */

static inline void Q_memcpy(void *d, const void *s, int n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; }

/* the crosshair colour (an Xbox HUD element: r g b at 4C, the colour's index at 58) */
typedef struct CHudCrosshairColor {
    char _x00[0x4C];
    int r, g, b;                /* 04C */
    int m_iColor;               /* 058 */
} CHudCrosshairColor;
#endif
