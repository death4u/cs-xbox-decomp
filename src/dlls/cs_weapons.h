#ifndef CS_WEAPONS_H
#define CS_WEAPONS_H
/* cs_weapons.h: game DLL types used by the weapon code (agent w3).  Layouts are the Xbox build's, worked out from the
 * field offsets the code uses; unknown fields are padding (_xNNN = offset).  Candidates for a shared dlls header. */
#include "w3_test_redirect.h"
#include "mathlib.h"
#ifdef XREAL_X87
/* x87 test build: round float-typed results to float where the C says so (as the original's stores do) */
#pragma GCC optimize("excess-precision=standard")
#endif

#if defined(DECOMP_TEST) && defined(__i386__)
#define THISCALL __attribute__((thiscall))
#else
#define THISCALL
#endif
/* VCALL(obj, offset, type): the virtual function at byte offset `offset` of obj's vtable (original thiscall) */
#define VFN(obj, off, ret, ...) ((ret (THISCALL *)(void *, ##__VA_ARGS__))(*(void ***)(obj))[(off) / 4])
#define PADTO(cur, to) char _x##cur[(to) - (cur)]
#define CHECKOFF(T, f, o) _Static_assert(__builtin_offsetof(T, f) == (o), #T "." #f)

typedef struct entvars_s {
    int classname;
    int globalname;
    vec3_t origin;
    vec3_t oldorigin;
    vec3_t velocity;
    vec3_t basevelocity;
    vec3_t clbasevelocity;
    vec3_t movedir;
    vec3_t angles;
    vec3_t avelocity;
    vec3_t punchangle;
    vec3_t v_angle;
    vec3_t endpos;
    vec3_t startpos;
    float impacttime;
    float starttime;
    int fixangle;
    float idealpitch;
    float pitch_speed;
    float ideal_yaw;
    float yaw_speed;
    int modelindex;
    int model;
    int viewmodel;
    int weaponmodel;
    vec3_t absmin;
    vec3_t absmax;
    vec3_t mins;
    vec3_t maxs;
    vec3_t size;
    float ltime;
    float nextthink;
    int movetype;
    int solid;
    int skin;
    int body;
    int effects;
    float gravity;
    float friction;
    int light_level;
    int sequence;
    int gaitsequence;
    float frame;
    float animtime;
    float framerate;
    unsigned char controller[4];
    unsigned char blending[2];
    float scale;
    int rendermode;
    float renderamt;
    vec3_t rendercolor;
    int renderfx;
    float health;
    float frags;
    int weapons;
    float takedamage;
    int deadflag;
    vec3_t view_ofs;
    int button;
    int impulse;
    struct edict_s *chain;
    struct edict_s *dmg_inflictor;
    struct edict_s *enemy;
    struct edict_s *aiment;
    struct edict_s *owner;
    struct edict_s *groundentity;
    int spawnflags;
    int flags;
    int colormap;
    int team;
    float max_health;
    float teleport_time;
    float armortype;
    float armorvalue;
    int waterlevel;
    int watertype;
    int target;
    int targetname;
    int netname;
    int message;
    float dmg_take;
    float dmg_save;
    float dmg;
    float dmgtime;
    int noise;
    int noise1;
    int noise2;
    int noise3;
    float speed;
    float air_finished;
    float pain_finished;
    float radsuit_finished;
    struct edict_s *pContainingEntity;
    int playerclass;
    float maxspeed;
    float fov;
    int weaponanim;
    int pushmsec;
    int bInDuck;
    int flTimeStepSound;
    int flSwimTime;
    int flDuckTime;
    int iStepLeft;
    float flFallVelocity;
    int gamestate;
    int oldbuttons;
    int groupinfo;
    int iuser1;
    int iuser2;
    int iuser3;
    int iuser4;
    float fuser1;
    float fuser2;
    float fuser3;
    float fuser4;
    vec3_t vuser1;
    vec3_t vuser2;
    vec3_t vuser3;
    vec3_t vuser4;
    struct edict_s *euser1;
    struct edict_s *euser2;
    struct edict_s *euser3;
    struct edict_s *euser4;
} entvars_t;
CHECKOFF(entvars_t, flags, 0x1A4); CHECKOFF(entvars_t, fov, 0x214); CHECKOFF(entvars_t, effects, 0x118);

typedef struct edict_s {
    int free;                   /* 000 */
    PADTO(0x04, 0x7C);
    void *pvPrivateData;        /* 07C */
    entvars_t v;                /* 080 */
} edict_t;

/* CBaseEntity's data (the fields of every entity class) */
#define CBASEENTITY_FIELDS \
    void **vtbl;                /* 000 */ \
    entvars_t *pev;             /* 004 */ \
    void *m_pGoalEnt, *m_pLink; /* 008 */ \
    void *m_pfnThink, *m_pfnTouch, *m_pfnUse, *m_pfnBlocked; /* 010 */ \
    int *current_ammo;          /* 020 */ \
    float currentammo;          /* 024 */ \
    int maxammo_buckshot, ammo_buckshot, maxammo_9mm, ammo_9mm, maxammo_556nato, ammo_556nato, \
        maxammo_556natobox, ammo_556natobox, maxammo_762nato, ammo_762nato, maxammo_45acp, ammo_45acp, \
        maxammo_50ae, ammo_50ae, maxammo_338mag, ammo_338mag, maxammo_57mm, ammo_57mm, maxammo_357sig, ammo_357sig; \
    float m_flStartThrow, m_flReleaseThrow; /* 078 */ \
    int m_iSwing;               /* 080 */ \
    int has_disconnected;       /* 084 */

typedef struct CBaseEntity { CBASEENTITY_FIELDS } CBaseEntity;

typedef struct CBasePlayer {
    CBASEENTITY_FIELDS
    PADTO(0x088, 0x158);
    float m_flNextAttack;       /* 158 */
    PADTO(0x15C, 0x190);
    int random_seed;            /* 190 */
    PADTO(0x194, 0x1CC);
    int m_iLastZoom;            /* 1CC */
    unsigned char m_bResumeZoom; /* 1D0 */
    float m_flEjectBrass;       /* 1D4 */
    PADTO(0x1D8, 0x1E0);
    int m_iTeam;                /* 1E0 */
    PADTO(0x1E4, 0x31D);
    unsigned char m_bHasC4;     /* 31D */
    PADTO(0x31E, 0x3DC);
    int m_signals_state;        /* 3DC: CUnifiedSignals state (2: in a bomb zone) */
    struct edict_s *m_pentCurBombTarget; /* 3E0 */
    PADTO(0x3E4, 0x3EC);
    int m_iWeaponVolume;        /* 3EC */
    PADTO(0x3F0, 0x3F4);
    int m_iWeaponFlash;         /* 3F4 */
    PADTO(0x3F8, 0x5D8);
    int m_iXbox5D8;             /* 5D8: flags; 0x40 cleared when the shield gun is deployed */
    PADTO(0x5DC, 0x5E0);
    int m_iFOV;                 /* 5E0 */
    PADTO(0x5E4, 0x620);
    int m_rgAmmo[32];           /* 620 */
    PADTO(0x6A0, 0x868);
    char m_szAnimExtention[32]; /* 868 */
    PADTO(0x888, 0x8B2);
    unsigned char m_bShieldDrawn; /* 8B2: set by the shield gun's SecondaryAttack */
} CBasePlayer;
CHECKOFF(CBasePlayer, ammo_556nato, 0x3C); CHECKOFF(CBasePlayer, m_iFOV, 0x5E0);

/* CBasePlayerItem + CBasePlayerWeapon */
typedef struct CBasePlayerWeapon {
    CBASEENTITY_FIELDS
    PADTO(0x088, 0x0B0);
    CBasePlayer *m_pPlayer;     /* 0B0 */
    void *m_pNext;              /* 0B4 */
    int m_iId;                  /* 0B8 */
    int m_iPlayEmptySound;      /* 0BC */
    int m_fFireOnEmpty;         /* 0C0 */
    float m_flNextPrimaryAttack;    /* 0C4 */
    float m_flNextSecondaryAttack;  /* 0C8 */
    float m_flTimeWeaponIdle;   /* 0CC */
    int m_iPrimaryAmmoType;     /* 0D0 */
    int m_iSecondaryAmmoType;   /* 0D4 */
    int m_iClip;                /* 0D8 */
    int m_iClientClip;          /* 0DC */
    int m_iClientWeaponState;   /* 0E0 */
    int m_fInReload;            /* 0E4 */
    int m_fInSpecialReload;     /* 0E8 */
    int m_iDefaultAmmo;         /* 0EC */
    int m_iShellId;             /* 0F0 */
    float m_fMaxSpeed;          /* 0F4 */
    float m_flXboxF8, m_flXboxFC, m_flXbox100, m_flXbox104, m_flXbox108, m_flXbox10C;  /* 0F8: Xbox only (set by the scout's Spawn) */
    unsigned char m_bDelayFire; /* 110 */
    int m_iDirection;           /* 114 */
    int m_bSecondarySilencerOn; /* 118 */
    float m_flAccuracy;         /* 11C */
    float m_flLastFire;         /* 120 */
    int m_iShotsFired;          /* 124 */
    float m_vVecAiming[3];      /* 128 */
    int model_name;             /* 134 */
    float m_flGlock18Shoot;     /* 138 */
    int m_iGlock18ShotsFired;   /* 13C */
    float m_flFamasShoot;       /* 140 */
    int m_iFamasShotsFired;     /* 144 */
    float m_fBurstSpread;       /* 148 */
    int m_iWeaponState;         /* 14C */
    float m_flNextReload;       /* 150 */
    float m_flDecreaseShotsFired; /* 154 */
    float m_flXbox158;          /* 158: zeroed by the glock's Spawn */
    unsigned short m_usFireGlock18; /* 15C */
    unsigned short m_usFireFamas;   /* 15E */
} CBasePlayerWeapon;
CHECKOFF(CBasePlayerWeapon, m_iDefaultAmmo, 0xEC); CHECKOFF(CBasePlayerWeapon, m_iShotsFired, 0x124);

/* ItemInfo (GetItemInfo's out structure) */
typedef struct ItemInfo {
    int iSlot, iPosition;       /* 00 */
    const char *pszAmmo1;       /* 08 */
    int iMaxAmmo1;              /* 0C */
    const char *pszAmmo2;       /* 10 */
    int iMaxAmmo2;              /* 14 */
    const char *pszName;        /* 18 */
    int iMaxClip, iId, iFlags, iWeight; /* 1C */
} ItemInfo;

/* globals */
typedef struct globalvars_s { float time, frametime, force_retouch; int mapname, startspot; float deathmatch, coop, teamplay, serverflags, found_secrets;
    float v_forward[3], v_up[3], v_right[3]; /* 28 */
    int trace_allsolid, trace_startsolid; float trace_fraction, trace_endpos[3], trace_plane_normal[3], trace_plane_dist;
    struct edict_s *trace_ent; float trace_inopen, trace_inwater; int trace_hitgroup, trace_flags;
    int msg_entity, cdAudioTrack, maxClients;   /* 88 */ } globalvars_t;
GLOBAL(globalvars_t *, gpGlobals);      /* 527CE8 */
GLOBAL(const char *, g_pStringBase);    /* 3791EC: STRING(x) = g_pStringBase + x */
GLOBAL(int, g_bClientWeapons);          /* 7D6D4C: nonzero when the weapon code runs as client prediction */

/* g_engfuncs (527AA0): the engine interface, in hlsdk eiface.h order; call through the macros below */
typedef struct enginefuncs_s {
    void *pfnPrecacheModel, *pfnPrecacheSound, *pfnSetModel, *pfnModelIndex;
    void *pfnModelFrames, *pfnSetSize, *pfnChangeLevel, *pfnGetSpawnParms;
    void *pfnSaveSpawnParms, *pfnVecToYaw, *pfnVecToAngles, *pfnMoveToOrigin;
    void *pfnChangeYaw, *pfnChangePitch, *pfnFindEntityByString, *pfnGetEntityIllum;
    void *pfnFindEntityInSphere, *pfnFindClientInPVS, *pfnEntitiesInPVS, *pfnMakeVectors;
    void *pfnAngleVectors, *pfnCreateEntity, *pfnRemoveEntity, *pfnCreateNamedEntity;
    void *pfnMakeStatic, *pfnEntIsOnFloor, *pfnDropToFloor, *pfnWalkMove;
    void *pfnSetOrigin, *pfnEmitSound, *pfnEmitAmbientSound, *pfnTraceLine;
    void *pfnTraceToss, *pfnTraceMonsterHull, *pfnTraceHull, *pfnTraceModel;
    void *pfnTraceTexture, *pfnTraceSphere, *pfnGetAimVector, *pfnServerCommand;
    void *pfnServerExecute, *pfnClientCommand, *pfnParticleEffect, *pfnLightStyle;
    void *pfnDecalIndex, *pfnPointContents, *pfnMessageBegin, *pfnMessageEnd;
    void *pfnWriteByte, *pfnWriteChar, *pfnWriteShort, *pfnWriteLong;
    void *pfnWriteAngle, *pfnWriteCoord, *pfnWriteString, *pfnWriteEntity;
    void *pfnCVarRegister, *pfnCVarGetFloat, *pfnCVarGetString, *pfnCVarSetFloat;
    void *pfnCVarSetString, *pfnAlertMessage, *pfnEngineFprintf, *pfnPvAllocEntPrivateData;
    void *pfnPvEntPrivateData, *pfnFreeEntPrivateData, *pfnSzFromIndex, *pfnAllocString;
    void *pfnGetVarsOfEnt, *pfnPEntityOfEntOffset, *pfnEntOffsetOfPEntity, *pfnIndexOfEdict;
    void *pfnPEntityOfEntIndex, *pfnFindEntityByVars, *pfnGetModelPtr, *pfnRegUserMsg;
    void *pfnAnimationAutomove, *pfnGetBonePosition, *pfnFunctionFromName, *pfnNameForFunction;
    void *pfnClientPrintf, *pfnServerPrint, *pfnCmd_Args, *pfnCmd_Argv;
    void *pfnCmd_Argc, *pfnGetAttachment, *pfnCRC32_Init, *pfnCRC32_ProcessBuffer;
    void *pfnCRC32_ProcessByte, *pfnCRC32_Final, *pfnRandomLong, *pfnRandomFloat;
    void *pfnSetView, *pfnTime, *pfnCrosshairAngle, *pfnLoadFileForMe;
    void *pfnFreeFile, *pfnEndSection, *pfnCompareFileTime, *pfnGetGameDir;
    void *pfnCvar_RegisterVariable, *pfnFadeClientVolume, *pfnSetClientMaxspeed, *pfnCreateFakeClient;
    void *pfnRunPlayerMove, *pfnNumberOfEntities, *pfnGetInfoKeyBuffer, *pfnInfoKeyValue;
    void *pfnSetKeyValue, *pfnSetClientKeyValue, *pfnIsMapValid, *pfnStaticDecal;
    void *pfnPrecacheGeneric, *pfnGetPlayerUserId, *pfnBuildSoundMsg, *pfnIsDedicatedServer;
    void *pfnCVarGetPointer, *pfnGetPlayerWONId, *pfnInfo_RemoveKey, *pfnGetPhysicsKeyValue;
    void *pfnSetPhysicsKeyValue, *pfnGetPhysicsInfoString, *pfnPrecacheEvent, *pfnPlaybackEvent;
    void *pfnSetFatPVS, *pfnSetFatPAS, *pfnCheckVisibility, *pfnDeltaSetField;
    void *pfnDeltaUnsetField, *pfnDeltaAddEncoder, *conditionalencode, *pfnGetCurrentPlayer;
    void *pfnCanSkipPlayer, *pfnDeltaFindField, *pfnDeltaSetFieldByIndex, *pfnDeltaUnsetFieldByIndex;
    void *pfnSetGroupMask, *pfnCreateInstancedBaseline, *pfnCvar_DirectSet, *pfnForceUnmodified;
    void *pfnGetPlayerStats, *pfnAddServerCommand, *function, *pfnVoice_GetClientListening;
    void *pfnVoice_SetClientListening, *pfnGetPlayerAuthId, *pfnKeyNameForBinding, *pfnSequenceGet;
    void *pfnSequencePickSentence, *pfnGetFileSize, *pfnGetApproxWavePlayLen, *pfnIsCareerMatch;
    void *pfnGetLocalizedStringLength, *pfnRegisterTutorMessageShown, *pfnGetTimesTutorMessageShown, *ProcessTutorMessageDecayBuffer;
    void *ConstructTutorMessageDecayBuffer, *ResetTutorMessageDecayData, *pfnQueryClientCvarValue, *pfnQueryClientCvarValue2;
    void *pfnCheckParm, *pfnPEntityOfEntIndexAllEntities;
} enginefuncs_t;
GLOBAL(enginefuncs_t, g_engfuncs);          /* 527AA0 */
#define ENGFN(f, ret, ...) ((ret (*)(__VA_ARGS__))g_engfuncs.f)
#define PRECACHE_MODEL_E(s) ENGFN(pfnPrecacheModel, int, const char *)(s)
#define PRECACHE_SOUND_E(s) ENGFN(pfnPrecacheSound, int, const char *)(s)
#define SET_MODEL_E(e, m) ENGFN(pfnSetModel, void, struct edict_s *, const char *)(e, m)
#define CREATE_ENTITY() ENGFN(pfnCreateEntity, struct edict_s *, void)()
#define MESSAGE_BEGIN(dest, type, origin, ed) ENGFN(pfnMessageBegin, void, int, int, const float *, edict_t *)(dest, type, origin, ed)
#define MESSAGE_END() ENGFN(pfnMessageEnd, void, void)()
#define WRITE_BYTE(b) ENGFN(pfnWriteByte, void, int)(b)
#define WRITE_STRING(s) ENGFN(pfnWriteString, void, const char *)(s)
#define ALLOC_PRIVATE(e, n) ENGFN(pfnPvAllocEntPrivateData, void *, struct edict_s *, int)(e, n)
#define PRECACHE_EVENT_E(t, s) ENGFN(pfnPrecacheEvent, unsigned short, int, const char *)(t, s)
/* the Xbox game runs the server and client weapon code from one DLL: g_bClientWeapons selects the client side */
#define PRECACHE_MODEL(s) (g_bClientWeapons ? 0 : PRECACHE_MODEL_E(s))
#define PRECACHE_SOUND(s) (g_bClientWeapons ? 0 : PRECACHE_SOUND_E(s))
#define SET_MODEL(e, m) do { if (!g_bClientWeapons) SET_MODEL_E(e, m); } while (0)
#define PRECACHE_EVENT(t, s) (g_bClientWeapons ? CL_PrecacheEvent(t, s) : PRECACHE_EVENT_E(t, s))
unsigned short CL_PrecacheEvent(int type, const char *name);   /* 01D4D0 */
#define STRING(s) (g_pStringBase + (s))
#define MAKE_STRING(p) ((int)((const char *)(p) - g_pStringBase))

/* weapon virtuals (vtable byte offsets) */
#define Precache(w) VFN(w, 0x008, void)(w)
#define UseDecrement(w) VFN(w, 0x1AC, int)(w)
#define PlayEmptySound(w) VFN(w, 0x170, int)(w)
#define SecondaryAttack(w) VFN(w, 0x194, void)(w)
#define Kill(e) VFN(e, 0x144, void)(e)
#define ResetEmptySound(w) VFN(w, 0x178, void)(w)
#define SendWeaponAnim(w, anim, skiplocal) VFN(w, 0x180, void, int, int)(w, anim, skiplocal)
#define RetireWeapon(w) VFN(w, 0x1A0, void)(w)
#define RemovePlayerItem(p, item) VFN(p, 0x6C, int, void *)(p, item)

/* not decompiled yet (original functions; see tests/w3_thunks.py for their conventions) */
int CBasePlayerWeapon_DefaultDeploy(CBasePlayerWeapon *w, const char *szViewModel, const char *szWeaponModel, int iAnim, const char *szAnimExt, int skiplocal);
int CBasePlayerWeapon_DefaultDeployViewModel(CBasePlayerWeapon *w, const char *szViewModel, int iAnim, int skiplocal);
int CBasePlayerWeapon_DefaultReload(CBasePlayerWeapon *w, int iClipSize, int iAnim, float fDelay);
void CBasePlayer_SetAnimation(CBasePlayer *p, int playerAnim);
void CBasePlayerWeapon_FallInit(CBasePlayerWeapon *w);   /* 1372B0 (esi = w) */
void CBasePlayer_Radio(CBasePlayer *p, const char *msg_id, const char *msg_verbose, int pitch);    /* 117250 */
void *CGrenade_ShootTimed(entvars_t *pevOwner, float sx, float sy, float sz, float vx, float vy, float vz, float time); /* 15DB90 */
void EMIT_SOUND_DYN(const char *sample, edict_t *e, int channel, float volume, float attenuation, int flags, int pitch); /* 152960 */
#define EMIT_SOUND(e, chan, sample, vol, att) EMIT_SOUND_DYN(sample, e, chan, vol, att, 0, PITCH_NORM)
#define PITCH_NORM 100
#define CHAN_WEAPON 1
#define CHAN_ITEM 3
#define ResetMaxSpeed(p) VFN(p, 0x128, void)(p)
#define ATTN_NORM 0.8f
#define RANDOM_FLOAT(lo, hi) ENGFN(pfnRandomFloat, float, float, float)(lo, hi)
#define RANDOM_LONG(lo, hi) ENGFN(pfnRandomLong, int, int, int)(lo, hi)
GLOBAL(int, gmsgTextMsg);                   /* 5529EC */
#define MSG_ONE 1
#define HUD_PRINTCENTER 4
/* ClientPrint(pev, HUD_PRINTCENTER, msg) as inlined in the weapons (server side only) */
#define W_CenterPrint(w, msg) do { if (!g_bClientWeapons) { \
        MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, 0, (w)->m_pPlayer->pev->pContainingEntity); \
        WRITE_BYTE(HUD_PRINTCENTER); WRITE_STRING(msg); MESSAGE_END(); } } while (0)
/* the client side's local player (prediction) */
GLOBAL(CBasePlayer *, g_pClientPlayer);     /* 3808E8 */

/* the client side's globals and engine interface (the Xbox DLL holds both sides) */
GLOBAL(globalvars_t *, g_pClientGlobals);   /* 552B94 */
GLOBAL(void (*cl_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up), ); /* 543148 */
GLOBAL(float, g_vecZero[3]);                /* 552EC8 */
typedef struct cvar_s { const char *name; const char *string; int flags; float value; struct cvar_s *next; } cvar_t;
GLOBAL(cvar_t, sv_bulletassist);            /* 37C6DC (Xbox aim assist) */
#define AUTOAIM_5DEGREES 0.08726646259971647

/* UTIL_MakeVectors as inlined in the weapons: the client side's globals when predicting */
#define UTIL_MakeVectors(ang) cl_pfnAngleVectors(ang, (g_bClientWeapons ? g_pClientGlobals : gpGlobals)->v_forward, \
    (g_bClientWeapons ? g_pClientGlobals : gpGlobals)->v_right, (g_bClientWeapons ? g_pClientGlobals : gpGlobals)->v_up)

/* FireBullets3's arguments: the Xbox build passes them in a structure filled by FireBullets3Args_Init */
typedef struct FireBullets3Args {
    float vecSrc[3];            /* 00 */
    float vecDirShooting[3];    /* 0C */
    entvars_t *pevAttacker;     /* 18 */
    float flSpread;             /* 1C */
    float flDistance;           /* 20: 8192 */
    float flRangeModifier;      /* 24 */
    int iPenetration;           /* 28 */
    int iBulletType;            /* 2C */
    int iDamage;                /* 30 */
    int shared_rand;            /* 34 */
    float vecDirOut[3];         /* 38: FireBullets3's result */
    float vecSpreadRand[3];     /* 44: RANDOM_FLOAT(-spread, spread) x3 */
} FireBullets3Args;
FireBullets3Args *FireBullets3Args_Init(FireBullets3Args *a, float sx, float sy, float sz, float dx, float dy, float dz,
                                        float flSpread, float flDamage, float flBulletType);  /* 136740 */
void CBaseEntity_FireBullets3(int iFlag, CBasePlayer *p, FireBullets3Args *a);              /* 156310 */
#ifndef DECOMP_TEST
#define UTIL_VecToAngles VectorAngles   /* 1BA790 is the client's VectorAngles(forward, angles); the C UTIL_VecToAngles (14AC10) takes (result, vec) */
#endif
void UTIL_VecToAngles(const float *v, float *angles);                                       /* 1BA790 */
void CBasePlayer_GetAutoaimVector(CBasePlayer *p, float *out, float flDelta);               /* 122950 */
void CBasePlayer_GetGunPosition(CBasePlayer *p, float *out);  /* player vtable 0x154 (returns the Vector by hidden pointer) */
#define GetGunPosition(p, out) VFN(p, 0x154, void, float *)(p, out)
void PLAYBACK_EVENT_FULL(int flags, edict_t *invoker, unsigned int eventindex, float delay, const float *origin,
                         const float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2); /* 18E0F0 */
void CBasePlayerWeapon_KickBack(CBasePlayerWeapon *w, float up_base, float lateral_base, float up_modifier,
                                float lateral_modifier, float up_max, float lateral_max, int direction_change); /* 137C30 */
float UTIL_SharedRandomFloat(unsigned int seed, float low, float high);                     /* 14AB30 */
int UTIL_SharedRandomLong(unsigned int seed, int low, int high);                            /* 14AAD0 */
#define FEV_NOTHOST 1
#define EF_MUZZLEFLASH 2
#define FL_ONGROUND 0x200
#define FL_DUCKING 0x4000
enum { PLAYER_IDLE, PLAYER_WALK, PLAYER_JUMP, PLAYER_SUPERJUMP, PLAYER_DIE, PLAYER_ATTACK1, PLAYER_ATTACK2, PLAYER_FLINCH,
       PLAYER_LARGE_FLINCH, PLAYER_RELOAD, PLAYER_HOLDBOMB };
#define NORMAL_GUN_VOLUME 1000
#define LOUD_GUN_VOLUME 1000
#define BIG_EXPLOSION_VOLUME 2048
#define QUIET_GUN_VOLUME 200
#define BRIGHT_GUN_FLASH 512
#define NORMAL_GUN_FLASH 256
#define DIM_GUN_FLASH 128

/* The shot as every XXXFire function of the Xbox build does it (inlined there): aim along v_angle + punchangle,
 * FireBullets3 with the weapon's numbers, then the weapon's client event with the shot's angles (pitch negated),
 * the spread offsets and the punch angle (x100). */
static inline void W_FireBullets(CBasePlayerWeapon *w, int cShots, float flSpread, float flDamage, float flBulletType,
                                 int iPenetration, float flRangeModifier, float flDistance, FireBullets3Args *args, float *evangles)
{
    float angles[3], vecAiming[3], vecSrc[3];
    entvars_t *pev = w->m_pPlayer->pev;
    angles[0] = pev->v_angle[0] + pev->punchangle[0];
    angles[1] = pev->punchangle[1] + pev->v_angle[1];
    angles[2] = pev->punchangle[2] + pev->v_angle[2];
    UTIL_MakeVectors(angles);
    vecAiming[0] = gpGlobals->v_forward[0]; vecAiming[1] = gpGlobals->v_forward[1]; vecAiming[2] = gpGlobals->v_forward[2];
    GetGunPosition(w->m_pPlayer, vecSrc);
    FireBullets3Args_Init(args, vecSrc[0], vecSrc[1], vecSrc[2], vecAiming[0], vecAiming[1], vecAiming[2], flSpread, flDamage, flBulletType);
    args->iPenetration = iPenetration;
    args->flRangeModifier = flRangeModifier;
    args->pevAttacker = w->m_pPlayer->pev;
    args->shared_rand = w->m_pPlayer->random_seed;
    if (flDistance != 0.0f) args->flDistance = flDistance;
    CBaseEntity_FireBullets3(cShots, w->m_pPlayer, args);
    UTIL_VecToAngles(args->vecDirOut, angles);
    evangles[0] = angles[0] * -1.0f; evangles[1] = angles[1]; evangles[2] = angles[2];
}
/* the weapon's client event (origin zero, the shot's angles) */
#define W_Event(w, ev, evangles, fp1, fp2, ip1, ip2, b1, b2) \
    PLAYBACK_EVENT_FULL(g_bClientWeapons ? 0 : FEV_NOTHOST, (w)->m_pPlayer->pev->pContainingEntity, ev, 0.0f, g_vecZero, evangles, \
                        fp1, fp2, ip1, ip2, b1, b2)
static inline void W_ShootBulletEx(CBasePlayerWeapon *w, float flSpread, float flDamage, float flBulletType, int iPenetration,
                                   float flRangeModifier, unsigned short usFireEvent, int bparam1, int bparam2, double fscale,
                                   float flDistance, int cShots, int iparamsPitchOnly)
{
    FireBullets3Args args;
    float evangles[3];
    W_FireBullets(w, cShots, flSpread, flDamage, flBulletType, iPenetration, flRangeModifier, flDistance, &args, evangles);
    entvars_t *pev = w->m_pPlayer->pev;
    int ipx = (int)(pev->punchangle[0] * 100.0f);
    int ipy = iparamsPitchOnly ? ipx : (int)(pev->punchangle[1] * 100.0f);
    W_Event(w, usFireEvent, evangles, (float)(args.vecSpreadRand[0] * fscale), (float)(args.vecSpreadRand[1] * fscale), ipx, ipy,
            bparam1, bparam2);
}
#define W_ShootBullet(w, spread, dmg, type, pen, range, ev, b1) W_ShootBulletEx(w, spread, dmg, type, pen, range, ev, b1, 0, 1.0, 0.0f, 1, 0)
#define W_ShootBulletPellets(w, n, spread, dmg, type, pen, range, ev, dist) W_ShootBulletEx(w, spread, dmg, type, pen, range, ev, 0, 0, 1.0, dist, n, 0)
/* the start of every XXXFire: count the shot, aim assist */
static inline void W_FireStart(CBasePlayerWeapon *w)
{
    float autoaim[3];
    w->m_iShotsFired++;
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
}
/* out of ammo: click (once per trigger pull) */
static inline int W_ClipEmpty(CBasePlayerWeapon *w, float flDelay)
{
    if (w->m_iClip > 0) return 0;
    if (w->m_fFireOnEmpty) {
        PlayEmptySound(w);
        w->m_flNextPrimaryAttack = flDelay;
    }
    return 1;
}
/* a shot leaves: one round less, muzzle flash, the player's shoot animation */
static inline void W_ShotEffects(CBasePlayerWeapon *w)
{
    w->m_iClip--;
    w->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
}
/* the snipers' accuracy: recovers with the time since the last shot */
static inline void W_SniperAccuracy(CBasePlayerWeapon *w, double scale, double base, double max)
{
    if (w->m_flLastFire == 0.0f) { w->m_flLastFire = gpGlobals->time; return; }
    xreal acc = ((xreal)gpGlobals->time - w->m_flLastFire) * scale + base;
    w->m_flAccuracy = (float)acc;
    if (acc > max) w->m_flAccuracy = (float)max;
    w->m_flLastFire = gpGlobals->time;
}
/* punchangle.x -= rand(seed+4) + punchangle.x * 0.25; punchangle.y += rand(seed+5) */
static inline void W_SniperPunch(CBasePlayerWeapon *w, float xlo, float xhi, float ylo, float yhi)
{
    entvars_t *pev = w->m_pPlayer->pev;
    float r = UTIL_SharedRandomFloat(w->m_pPlayer->random_seed + 4, xlo, xhi);
    pev->punchangle[0] = (float)((xreal)pev->punchangle[0] - ((xreal)r + (xreal)pev->punchangle[0] * 0.25f));
    pev = w->m_pPlayer->pev;
    r = UTIL_SharedRandomFloat(w->m_pPlayer->random_seed + 5, ylo, yhi);
    pev->punchangle[1] = (float)((xreal)r + pev->punchangle[1]);
}
static inline void Q_strcpy(char *d, const char *s) { while ((*d++ = *s++)) ; }
#define WPNSTATE_USP_SILENCED 1
#define WPNSTATE_GLOCK18_BURST_MODE 2
#define WPNSTATE_M4A1_SILENCED 4
#define WPNSTATE_ELITE_LEFT 8
#define WPNSTATE_FAMAS_BURST_MODE 16
#define WPNSTATE_SHIELD_DRAWN 32
static inline xreal Length2D(const float *v) { return sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1]); }

/* LINK_ENTITY_TO_CLASS: the entity factory of a class (pev in eax in the original) */
#define LINK_ENTITY_TO_CLASS_BODY(T, vtable) \
    if (!pev) { edict_t *e = CREATE_ENTITY(); if (e) pev = &e->v; } \
    edict_t *ed = pev->pContainingEntity; \
    if (ed && ed->pvPrivateData) return ed->pvPrivateData; \
    CBaseEntity *obj = ALLOC_PRIVATE(ed, sizeof(T)); \
    if (!obj) return 0; /* the original stores pev through the null pointer here */ \
    obj->vtbl = (void **)(vtable); obj->pev = pev; \
    return obj;
#endif
