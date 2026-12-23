/* ammo_c2.c - ammunition pick-ups (decompiled from default.xbe; ReGameDLL ammo.cpp) */
#include "weapons_c2.h"

/* 133230: CBasePlayerAmmo_SpawnClip (the Spawn of all kinds but buckshot: they look like a 9mm clip) */
void CBasePlayerAmmo_SpawnClip(CBaseEntity *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_9mmclip.mdl");
    CBasePlayerAmmo_Spawn(self);
}

/* 133910: CBasePlayerAmmo_PrecacheClip */
void CBasePlayerAmmo_PrecacheClip(CBaseEntity *self)
{
    PRECACHE_MODEL("models/w_9mmclip.mdl");
    PRECACHE_SOUND("items/9mmclip1.wav");
}

/* 133320: CBuckShotAmmo_Spawn */
void CBuckShotAmmo_Spawn(CBaseEntity *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_shotbox.mdl");
    CBasePlayerAmmo_Spawn(self);
}

/* 133360: CBuckShotAmmo_Precache */
void CBuckShotAmmo_Precache(CBaseEntity *self)
{
    PRECACHE_MODEL("models/w_shotbox.mdl");
    PRECACHE_SOUND("items/9mmclip1.wav");
}

/* give one clip for the weapon in the player's selected slot */
static inline int GiveClip(CBaseEntity *self, CBaseEntity *other, const char *name, int maxCarry)
{
    if (!V_CBaseEntity_IsPlayer(other)) return FALSE;
    CBasePlayer *player = (CBasePlayer *)other;
    if (player->m_iWeaponSlot < 0 || player->m_iWeaponSlot >= MAX_ITEM_TYPES) return FALSE;
    CBasePlayerItem *weapon = player->m_rgpPlayerItems[player->m_iWeaponSlot];
    if (!weapon) return FALSE;
    int clip = ITEM_INFO(weapon)->iMaxClip;
    if (clip == 0 || V_CBaseEntity_GiveAmmo(other, clip, name, maxCarry) == -1) return FALSE;
    EMIT_SOUND_NORM(ENT(self->pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
    return TRUE;
}

/* 133270: C9MMAmmo_AddAmmo */
int C9MMAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "9mm", 120); }

/* 133390: CBuckShotAmmo_AddAmmo */
int CBuckShotAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "buckshot", 32); }

/* 133440: C556NatoAmmo_AddAmmo */
int C556NatoAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "556Nato", 90); }

/* 1334F0: C556NatoBoxAmmo_AddAmmo */
int C556NatoBoxAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "556NatoBox", 200); }

/* 1335A0: C762NatoAmmo_AddAmmo */
int C762NatoAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "762Nato", 90); }

/* 133650: C45ACPAmmo_AddAmmo */
int C45ACPAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "45acp", 100); }

/* 133700: C50AEAmmo_AddAmmo */
int C50AEAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "50AE", 35); }

/* 1337B0: C338MagnumAmmo_AddAmmo */
int C338MagnumAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "338Magnum", 30); }

/* 133860: C57MMAmmo_AddAmmo */
int C57MMAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "57mm", 100); }

/* 133940: C357SIGAmmo_AddAmmo */
int C357SIGAmmo_AddAmmo(CBaseEntity *self, CBaseEntity *other) { return GiveClip(self, other, "357SIG", 52); }

/* entity factories and GetClassPtr<T> */
GLOBAL(void *, C9MMAmmo_vtbl[]);
GLOBAL(void *, CBuckShotAmmo_vtbl[]);
GLOBAL(void *, C556NatoAmmo_vtbl[]);
GLOBAL(void *, C556NatoBoxAmmo_vtbl[]);
GLOBAL(void *, C762NatoAmmo_vtbl[]);
GLOBAL(void *, C45ACPAmmo_vtbl[]);
GLOBAL(void *, C50AEAmmo_vtbl[]);
GLOBAL(void *, C338MagnumAmmo_vtbl[]);
GLOBAL(void *, C57MMAmmo_vtbl[]);
GLOBAL(void *, C357SIGAmmo_vtbl[]);

/* 1339F0: GetClassPtr_C9MMAmmo */
void *GetClassPtr_C9MMAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C9MMAmmo_vtbl); }

/* 133310: ammo_9mm */
void ammo_9mm(entvars_t *pev) { GetClassPtr_C9MMAmmo(pev); }

/* 133A40: GetClassPtr_CBuckShotAmmo */
void *GetClassPtr_CBuckShotAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, CBuckShotAmmo_vtbl); }

/* 133430: ammo_buckshot */
void ammo_buckshot(entvars_t *pev) { GetClassPtr_CBuckShotAmmo(pev); }

/* 133A90: GetClassPtr_C556NatoAmmo */
void *GetClassPtr_C556NatoAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C556NatoAmmo_vtbl); }

/* 1334E0: ammo_556nato */
void ammo_556nato(entvars_t *pev) { GetClassPtr_C556NatoAmmo(pev); }

/* 133AE0: GetClassPtr_C556NatoBoxAmmo */
void *GetClassPtr_C556NatoBoxAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C556NatoBoxAmmo_vtbl); }

/* 133590: ammo_556natobox */
void ammo_556natobox(entvars_t *pev) { GetClassPtr_C556NatoBoxAmmo(pev); }

/* 133B30: GetClassPtr_C762NatoAmmo */
void *GetClassPtr_C762NatoAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C762NatoAmmo_vtbl); }

/* 133640: ammo_762nato */
void ammo_762nato(entvars_t *pev) { GetClassPtr_C762NatoAmmo(pev); }

/* 133B80: GetClassPtr_C45ACPAmmo */
void *GetClassPtr_C45ACPAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C45ACPAmmo_vtbl); }

/* 1336F0: ammo_45acp */
void ammo_45acp(entvars_t *pev) { GetClassPtr_C45ACPAmmo(pev); }

/* 133BD0: GetClassPtr_C50AEAmmo */
void *GetClassPtr_C50AEAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C50AEAmmo_vtbl); }

/* 1337A0: ammo_50ae */
void ammo_50ae(entvars_t *pev) { GetClassPtr_C50AEAmmo(pev); }

/* 133C20: GetClassPtr_C338MagnumAmmo */
void *GetClassPtr_C338MagnumAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C338MagnumAmmo_vtbl); }

/* 133850: ammo_338magnum */
void ammo_338magnum(entvars_t *pev) { GetClassPtr_C338MagnumAmmo(pev); }

/* 133C70: GetClassPtr_C57MMAmmo */
void *GetClassPtr_C57MMAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C57MMAmmo_vtbl); }

/* 133900: ammo_57mm */
void ammo_57mm(entvars_t *pev) { GetClassPtr_C57MMAmmo(pev); }

/* 133CC0: GetClassPtr_C357SIGAmmo */
void *GetClassPtr_C357SIGAmmo(entvars_t *pev) { return GetClassPtr(pev, 0x94, C357SIGAmmo_vtbl); }

/* 1339E0: ammo_357sig */
void ammo_357sig(entvars_t *pev) { GetClassPtr_C357SIGAmmo(pev); }
