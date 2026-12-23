/* netstate_c2.h: the structures the engine sends to the clients (Xbox layout: packed, without the fields the game does not use) */
#ifndef NETSTATE_C2_H
#define NETSTATE_C2_H
#include "cbase_c2.h"
#pragma pack(push, 1)
typedef struct {
    int eflags;                      /* 00 */
    byte entityType, sequence, solid, renderamt, movetype, owner;   /* 04 */
    short number;                    /* 0A */
    int modelindex;                  /* 0C */
    short colormap, skin, effects, aiment;   /* 10 */
    byte pad18[8];
    float frame, scale;              /* 20 */
    int rendermode, renderfx;        /* 28 */
    float animtime, framerate;       /* 30 */
    int body;                        /* 38 */
    float friction, gravity;         /* 3C */
    float origin[3], angles[3];      /* 44 */
    byte rendercolor[3], controller[4], blending[4];   /* 5C */
    float velocity[3];               /* 67 */
    float mins[3], maxs[3];          /* 73 */
    int spectator, usehull;          /* 8B */
    int iStepLeft;                   /* 93 */
    byte team;                       /* 97 */
    byte playerclass, gaitsequence, pad9A;   /* 98 */
    short health, weaponmodel;       /* 9B */
    short oldbuttons, onground;      /* 9F */
    float flFallVelocity;            /* A3 */
    float fov;                       /* A7 */
    float basevelocity[3];           /* AB */
    int iuser1, iuser2, iuser3, iuser4;   /* B7 */
    float fuser1;                    /* C7 */
    float vuser1[3];                 /* CB */
    byte padD7[36];
} entity_state_t;
typedef struct {
    float origin[3], velocity[3];    /* 00 */
    int viewmodel;                   /* 18 */
    float punchangle[3];             /* 1C */
    int flags, waterlevel, watertype;   /* 28 */
    float view_ofs[3], health;       /* 34 */
    int bInDuck, weapons, flTimeStepSound, flDuckTime, flSwimTime, waterjumptime;   /* 44 */
    float maxspeed, fov;             /* 5C */
    int weaponanim, m_iId, ammo_shells, ammo_nails, ammo_cells, ammo_rockets;   /* 64 */
    float m_flNextAttack;            /* 7C */
    int tfstate, pushmsec, deadflag;   /* 80 */
    char physinfo[256];              /* 8C */
    int iuser1, iuser2, iuser3, iuser4;   /* 18C */
    float fuser1, vuser1[3], vuser2[3], vuser3[3], vuser4[3];   /* 19C */
} clientdata_t;
typedef struct {
    int m_iId, m_iClip;              /* 00 */
    float m_flNextPrimaryAttack, m_flNextSecondaryAttack, m_flTimeWeaponIdle;   /* 08 */
    int m_fInReload, m_fInSpecialReload;   /* 14 */
    float m_flNextReload, m_flPumpTime, m_fReloadTime, m_fAimedDamage, m_fNextAimBonus;   /* 1C */
    int m_fInZoom, m_iWeaponState, iuser1;   /* 30 */
    float fuser2, fuser3;            /* 3C */
} weapon_data_t;
typedef struct { byte pad0[0x44]; int resource_type; byte pad48[0x4C]; int nUserData2; } customization_t;
#pragma pack(pop)
_Static_assert(sizeof(entity_state_t) == 0xFB && __builtin_offsetof(entity_state_t, vuser1) == 0xCB && __builtin_offsetof(entity_state_t, mins) == 0x73, "entity_state_t");
_Static_assert(__builtin_offsetof(clientdata_t, vuser4) == 0x1C4 && __builtin_offsetof(clientdata_t, physinfo) == 0x8C && sizeof(weapon_data_t) == 0x44, "clientdata_t");
enum { t_sound, t_skin, t_model, t_decal };
enum { ENTITY_NORMAL = 1, ENTITY_BEAM = 2 };
enum { EFLAG_SLERP = 1 };
enum { GROUP_OP_AND, GROUP_OP_NAND };
enum { FL_SKIPLOCALHOST = 1 << 8, FL_DUCKING = 1 << 14, FL_CUSTOMENTITY = 1 << 29 };
#endif
