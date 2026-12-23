#ifndef HUD_C2_H
#define HUD_C2_H
/* hud_c2.h - the HUD of the client DLL: CHud (gHUD), its elements (CHudBase) and the messages of the server (hlsdk cl_dll/hud.h,
 * parsemsg.cpp).  The class layouts are in src/dlls/fields_c23.txt. */
#include "cl_dll_c2.h"
_Static_assert(sizeof(SCREENINFO) == 0x214 && sizeof(client_sprite_t) == 0x98 && sizeof(client_textmessage_t) == 44 && sizeof(overview_t) == 0x16C && sizeof(overviewEntity_t) == 16 && sizeof(hud_player_info_t) == 0x14 && sizeof(extra_player_info_t) == 0x4C, "HUD structures");
#define HUD_ACTIVE 1
#define HUD_INTERMISSION 2
#define MAX_SPRITE_NAME_LENGTH 24
#define MAX_PLAYERS 16                       /* 32 on the PC */
enum { OBS_NONE, OBS_CHASE_LOCKED, OBS_ROAMING = 3, OBS_MAP_FREE = 5, OBS_MAP_CHASE };       /* OBS_CHASE_FREE 2, OBS_IN_EYE 4 */
enum { INSET_OFF, INSET_CHASE_FREE, INSET_IN_EYE, INSET_MAP_FREE, INSET_MAP_CHASE };
#define FCVAR_ARCHIVE 1
#define FCVAR_USERINFO 2
GLOBAL(hud_player_info_t, g_PlayerInfoList[]);       /* 5487B0: by client number, 1..MAX_PLAYERS */
GLOBAL(CounterStrikeViewport *, gViewPort);  /* 552B7C */
GLOBAL(int, g_iScreenWidth);                 /* 553620: the size of the screen; the HUD is laid out for 640 x 480 */
GLOBAL(int, g_iScreenHeight);                /* 553624 */
GLOBAL(int, giRead);                         /* 548F3C: the message that is being read */
GLOBAL(byte *, gpBuf);
GLOBAL(int, giBadRead);
GLOBAL(int, giSize);
char *READ_STRING(void);
/* what the menus show of the statistics; [0] the round, [1] the match */
typedef struct {
    int favouriteWeapon[2], bestWeapon[2], kills[2], teamKills[2], suicides[2], deaths[2], headshots[2];
    double accuracy[2] __attribute__((aligned(4)));
    int damage[2], shots[2], hits[2], survived;
} __attribute__((packed, aligned(4))) PlayerStatsSummary;
_Static_assert(__builtin_offsetof(PlayerStatsSummary, accuracy) == 0x38 && __builtin_offsetof(PlayerStatsSummary, survived) == 0x60, "PlayerStatsSummary");
#ifndef VectorSubtract
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#endif
float VectorNormalize(float *v);
/* parsemsg.cpp, inlined parts: past the end of the message everything reads as -1 */
static inline void BEGIN_READ(void *buf, int size) { giRead = 0; giBadRead = 0; giSize = size; gpBuf = buf; }
static inline int READ_BYTE(void)
{
    if (giRead + 1 > giSize) { giBadRead = 1; return -1; }
    return gpBuf[giRead++];
}
static inline int READ_CHAR(void)
{
    if (giRead + 1 > giSize) { giBadRead = 1; return -1; }
    return (signed char)gpBuf[giRead++];
}
static inline int READ_SHORT(void)
{
    if (giRead + 2 > giSize) { giBadRead = 1; return -1; }
    giRead += 2;
    return (short)(gpBuf[giRead - 2] + (gpBuf[giRead - 1] << 8));
}
static inline int READ_LONG(void)
{
    if (giRead + 4 > giSize) { giBadRead = 1; return -1; }
    giRead += 4;
    return gpBuf[giRead - 4] + (gpBuf[giRead - 3] << 8) + (gpBuf[giRead - 2] << 16) + (gpBuf[giRead - 1] << 24);
}
static inline cvar_t *CVAR_CREATE(const char *name, const char *value, int flags) { return gEngfuncs.pfnRegisterVariable(name, value, flags); }
#define CVAR_GET_FLOAT_CL(name) gEngfuncs.pfnGetCvarFloat(name)
/* the members of model_t (gl_model.h) that the HUD reads */
typedef struct { char name[64]; int needload, type, numframes; byte _x4C[0x180 - 0x4C]; char *entities; } hud_model_t;
/* the sprites of sprites/hud.txt, by the number that GetSpriteIndex gives */
static inline int CHud_GetSprite(const CHud *self, int index) { return index < 0 ? 0 : self->m_rghSprites[index]; }
static inline wrect_t *CHud_GetSpriteRect(const CHud *self, int index) { return &self->m_rgrcRects[index]; }
int CHud_GetSpriteIndex(CHud *self, const char *SpriteName);
/* CHud::AddHudElem: at the end of the list */
static inline void CHud_AddHudElem(CHud *self, CHudBase *phudelem)
{
    HUDLIST *pdl, *ptemp;
    if (!phudelem) return;
    pdl = malloc(sizeof(HUDLIST));
    if (!pdl) return;
    memset(pdl, 0, sizeof(HUDLIST));
    pdl->p = phudelem;
    if (!self->m_pHudList) { self->m_pHudList = pdl; return; }
    for (ptemp = self->m_pHudList; ptemp->pNext; ptemp = ptemp->pNext) ;
    ptemp->pNext = pdl;
}
#endif
