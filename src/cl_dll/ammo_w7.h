#ifndef AMMO_W7_H
#define AMMO_W7_H
/* ammo_w7.h: client HUD weapon selection types and globals (agent w7; hlsdk cl_dll/ammo.h, parsemsg.cpp) */
#include "mathlib.h"
#include "../dlls/w3_test_redirect.h"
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

/* WeaponsResource gWR (545B08: rgWeapons, then rgSlots at +2980) */
#define gWR ((void *)rgWeapons)
WEAPON *WeaponsResource_GetFirstPos(void *wr, int iSlot);         /* 1AB070 (edi = wr, eax = iSlot) */
WEAPON *WeaponsResource_GetNextActivePos(int iSlot, int iSlotPos); /* 1AB0B0 (edx, ecx) */
int WeaponsResource_HasAmmo(void *wr, WEAPON *p);                  /* 1AAAE0 (edx = wr, ecx = p) */

/* the client engine interface (cl_enginefunc_t entries used here) */
typedef float (*pfnGetCvarFloat_t)(const char *name);
typedef int (*pfnServerCmd_t)(const char *cmd);
typedef void (*pfnPlaySoundByName_t)(const char *sound, float volume);
GLOBAL(pfnGetCvarFloat_t, cl_pfnGetCvarFloat);       /* 543124 */
GLOBAL(pfnServerCmd_t, cl_pfnServerCmd);             /* 543134 */
GLOBAL(pfnPlaySoundByName_t, cl_pfnPlaySoundByName); /* 543140 */
#define CVAR_GET_FLOAT(n) cl_pfnGetCvarFloat(n)
#define ServerCmd(c) cl_pfnServerCmd(c)
#define PlaySound(s, v) cl_pfnPlaySoundByName(s, v)

/* the parts of gHUD used here */
typedef struct CHudMenu { char _x00[0x14]; int m_fMenuDisplayed; /* 14 */ } CHudMenu;
GLOBAL(CHudMenu, gHUD_m_Menu);                   /* 563AB8 */
void CHudMenu_SelectMenuItem(CHudMenu *menu, int menu_item);   /* 1D7E00 (esi = menu, edx = item) */
GLOBAL(unsigned char, gHUD_m_fPlayerDead);       /* 563F8C */
GLOBAL(int, gHUD_m_iHideHUDDisplay);             /* 562464 */
GLOBAL(int, gHUD_m_iKeyBits);                    /* 562460 */
GLOBAL(unsigned int, gHUD_m_iWeaponBits);        /* 563F88 */
#define HIDEHUD_WEAPONS 1
#define HIDEHUD_ALL 4
#define WEAPON_SUIT 31
GLOBAL(int, g_weaponselect);                     /* 552C78 */
GLOBAL(float, g_flWeaponSelectTime);             /* 552C7C: Xbox: how long the selection stays (hud_cyclerestart) */
GLOBAL(float, g_flLastCycleTime);                /* 5BDAA8: Xbox: when the weapon cycle last ran */
/* the Xbox viewport's menu: takes the slot keys first */
typedef struct CXboxMenuPanel { void **vtbl; } CXboxMenuPanel;
typedef struct TeamFortressViewport { char _x000[0xA20]; CXboxMenuPanel *m_pXboxMenu; /* A20 */ } TeamFortressViewport;
GLOBAL(TeamFortressViewport *, gViewPort);       /* 552B7C */
#if defined(DECOMP_TEST) && defined(__i386__)
#define W7_THISCALL __attribute__((thiscall))
#else
#define W7_THISCALL
#endif
typedef struct CHudAmmo { char _x00[0x1C]; WEAPON *m_pWeapon; /* 1C: the weapon in hand */ } CHudAmmo;
#define IN_ATTACK 1
#include "cs_weapons.h"     /* gpGlobals */
#define XboxMenu_SlotInput(m, slot) ((unsigned char (W7_THISCALL *)(void *, int))(m)->vtbl[0x208 / 4])(m, slot)
#endif
