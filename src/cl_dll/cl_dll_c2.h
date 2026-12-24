#ifndef CL_DLL_C2_H
#define CL_DLL_C2_H
/* cl_dll_c2.h: common header of the client DLL part of the Xbox build (0x18C000-0x1A0000): engine interfaces and entities */
#include "weapons_c2.h"
#include "netstate_c2.h"
typedef struct { int down[2]; int state; } kbutton_t;       /* key numbers holding the button down; bit 0 down, 1 impulse down, 2 impulse up */
typedef unsigned char bool_t;
typedef struct kblist_s { struct kblist_s *next; kbutton_t *pkey; char name[32]; } kblist_t;
typedef struct { float secondsPerTick; int _x4; int64_a4 start, elapsed; int running; } stopwatch_t;   /* CStopwatch */
typedef struct { byte mouthopen, sndcount; int sndavg; } mouth_t;
typedef struct { float animtime; vec3_t origin, angles; } position_history_t;
typedef struct {
    float prevanimtime, sequencetime;
    byte prevseqblending[2];
    vec3_t prevorigin, prevangles;
    int prevsequence;
    float prevframe;
    byte prevcontroller[4], prevblending[2];
} latchedvars_t;
#define HISTORY_MAX 32                       /* 64 on the PC */
#define HISTORY_MASK (HISTORY_MAX - 1)
typedef struct model_s model_t;
typedef struct cl_entity_s {
    int index, player;
    entity_state_t baseline, prevstate, curstate;    /* 008, 103, 1FE */
    int current_position;                    /* 2FC */
    position_history_t ph[HISTORY_MAX];      /* 300 */
    mouth_t mouth;                           /* 680 */
    latchedvars_t latched;                   /* 688 */
    float lastmove;                          /* 6BC */
    vec3_t origin, angles;                   /* 6C0 */
    vec3_t attachment[4];                    /* 6D8 */
    int trivial_accept;                      /* 708 */
    model_t *model;                          /* 70C */
    void *efrag, *topnode;                   /* 710 */
    float syncbase;                          /* 718 */
    int visframe;                            /* 71C */
    struct { unsigned r, g, b, a; } cvFloorColor;   /* 720 */
    int xbox[7];                             /* 730: used by the renderer only */
} cl_entity_t;
_Static_assert(__builtin_offsetof(cl_entity_t, curstate) == 0x1FE && __builtin_offsetof(cl_entity_t, ph) == 0x300 && __builtin_offsetof(cl_entity_t, latched) == 0x688 && __builtin_offsetof(cl_entity_t, origin) == 0x6C0 && __builtin_offsetof(cl_entity_t, model) == 0x70C && sizeof(cl_entity_t) == 0x74C, "cl_entity_t");
typedef struct { vec3_t normal; float dist; } pmplane_t;
typedef struct pmtrace_s {
    int allsolid, startsolid, inopen, inwater;
    float fraction;                          /* 10 */
    vec3_t endpos;                           /* 14 */
    pmplane_t plane;                         /* 20 */
    int ent;                                 /* 30 */
    vec3_t deltavelocity;
    int hitgroup;                            /* 40 */
} pmtrace_t;
typedef struct tempent_s {
    int flags;
    float die, frameMax, x, y, z, fadeSpeed, bounceFactor;    /* 04 */
    int hitSound;                            /* 20 */
    void (*hitcallback)(struct tempent_s *ent, pmtrace_t *ptr);
    void (*callback)(struct tempent_s *ent, float frametime, float currenttime);
    struct tempent_s *next;                  /* 2C */
    int priority;
    short clientIndex;                       /* 34 */
    vec3_t tentOffset;                       /* 38 */
    cl_entity_t entity;                      /* 44 */
} TEMPENTITY;
typedef struct { vec3_t origin; float radius; byte r, g, b; float die, decay, minlight; int key, dark; } dlight_t;
typedef struct {
    byte _pad[0x50];
    int info; byte _pad54[0xC];              /* 50 */
    int solid, skin, rendermode;             /* 60 */
    float frame; int sequence; byte controller[4], blending[2]; short _x7A;  /* 6C */
    int movetype, takedamage, blooddecal, team, classnumber;     /* 7C */
    byte _pad90[0x44];
} physent_t;
_Static_assert(sizeof(physent_t) == 0xD4 && __builtin_offsetof(physent_t, movetype) == 0x7C, "physent_t");
typedef struct { byte _pad[0x240]; int numphysent; physent_t physents[1]; } playermove_t;    /* only what the camera reads */
typedef struct { int (*IsRecording)(void), (*IsPlayingback)(void), (*IsTimeDemo)(void); void (*WriteBuffer)(int size, byte *buffer); } demo_api_t;
typedef struct efx_api_s {
    void *R_AllocParticle, *R_BlobExplosion;
    void (*R_Blood)(float *org, float *dir, int pcolor, int speed);
    void (*R_BloodSprite)(float *org, int colorindex, int modelIndex, int modelIndex2, float size);
    void (*R_BloodStream)(float *org, float *dir, int pcolor, int speed);
    void *R_BreakModel, *R_Bubbles;
    void (*R_BubbleTrail)(float *start, float *end, float height, int modelIndex, int count, float speed);
    void (*R_BulletImpactParticles)(float *pos);
    void *R_EntityParticles;
    void (*R_Explosion)(float *pos, int model, float scale, float framerate, int flags);
    void *R_FizzEffect, *R_FireField, *R_FlickerParticles, *R_FunnelSprite, *R_Implosion, *R_LargeFunnel, *R_LavaSplash, *R_MultiGunshot;
    void (*R_MuzzleFlash)(float *pos1, int type);                               /* 4C */
    void *R_ParticleBox, *R_ParticleBurst, *R_ParticleExplosion, *R_ParticleExplosion2, *R_ParticleLine, *R_PlayerSprites, *R_Projectile;
    void (*R_RicochetSound)(float *pos);
    void *R_RicochetSprite, *R_RocketFlare;
    void (*R_RocketTrail)(float *start, float *end, int type);                  /* 78 */
    void *R_RunParticleEffect, *R_ShowLine;
    void (*R_SparkEffect)(float *pos, int count, int velocityMin, int velocityMax);   /* 84 */
    void *R_SparkShower, *R_SparkStreaks, *R_Spray, *R_Sprite_Explode, *R_Sprite_Smoke, *R_Sprite_Spray;
    void (*R_Sprite_Trail)(int type, float *start, float *end, int modelIndex, int count, float life, float size, float amplitude, int renderamt, float speed);     /* A0 */
    void *R_Sprite_WallPuff, *R_StreakSplash;
    void (*R_TracerEffect)(float *start, float *end);                           /* AC */
    void *R_UserTracerParticle, *R_TracerParticles, *R_TeleportSplash, *R_TempSphereModel;
    TEMPENTITY *(*R_TempModel)(float *pos, float *dir, float *angles, float life, int modelIndex, int soundtype);
    TEMPENTITY *(*R_DefaultSprite)(float *pos, int spriteIndex, float framerate);
    TEMPENTITY *(*R_TempSprite)(float *pos, float *dir, float scale, int modelIndex, int rendermode, int renderfx, float a, float life, int flags);
    int (*Draw_DecalIndex)(int id);
    int (*Draw_DecalIndexFromName)(char *name);
    void (*R_DecalShoot)(int textureIndex, int entity, int modelIndex, float *position, int flags);
    void *R_AttachTentToPlayer, *R_KillAttachedTents, *R_BeamCirclePoints;
    void *(*R_BeamEntPoint)(int startEnt, float *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b);    /* E4 */
    void *R_BeamEnts, *R_BeamFollow;
    void (*R_BeamKill)(int deadEntity);
    void *R_BeamLightning;
    void *(*R_BeamPoints)(float *start, float *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b);   /* F8 */
    void *R_BeamRing;
    dlight_t *(*CL_AllocDlight)(int key);                                       /* 100 */
    dlight_t *(*CL_AllocElight)(int key);
    TEMPENTITY *(*CL_TempEntAlloc)(float *org, model_t *model);
    TEMPENTITY *(*CL_TempEntAllocNoModel)(float *org);
    TEMPENTITY *(*CL_TempEntAllocHigh)(float *org, model_t *model);
    TEMPENTITY *(*CL_TentEntAllocCustom)(float *origin, model_t *model, int high, void (*callback)(TEMPENTITY *ent, float frametime, float currenttime));
    void *R_GetPackedColor, *R_LookupColor;
    void (*R_DecalRemoveAll)(int textureIndex);                                 /* 120 */
    void *R_FireCustomDecal;
} efx_api_t;
typedef struct event_api_s {
    int version;
    void (*EV_PlaySound)(int ent, float *origin, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch);
    void (*EV_StopSound)(int ent, int channel, const char *sample);
    int (*EV_FindModelIndex)(const char *pmodel);
    int (*EV_IsLocal)(int playernum);
    int (*EV_LocalPlayerDucking)(void);
    void (*EV_LocalPlayerViewheight)(float *);
    void (*EV_LocalPlayerBounds)(int hull, float *mins, float *maxs);
    int (*EV_IndexFromTrace)(pmtrace_t *pTrace);
    physent_t *(*EV_GetPhysent)(int idx);                                       /* 24 */
    void (*EV_SetUpPlayerPrediction)(int dopred, int bIncludeLocalClient);
    void (*EV_PushPMStates)(void);
    void (*EV_PopPMStates)(void);
    void (*EV_SetSolidPlayers)(int playernum);                                  /* 34 */
    void (*EV_SetTraceHull)(int hull);
    void (*EV_PlayerTrace)(float *start, float *end, int traceFlags, int ignore_pe, pmtrace_t *tr);
    void (*EV_WeaponAnimation)(int sequence, int body);
    unsigned short (*EV_PrecacheEvent)(int type, const char *psz);
    void (*EV_PlaybackEvent)(int flags, const edict_t *pInvoker, int eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
    const char *(*EV_TraceTexture)(int ground, float *vstart, float *vend);
    void (*EV_StopAllSounds)(int entnum, int entchannel);
    void (*EV_KillEvents)(int entnum, const char *eventname);
} event_api_t;
typedef struct triangleapi_s {
    int version;
    void (*RenderMode)(int mode);
    void (*Begin)(int primitiveCode);
    void (*End)(void);
    void (*Color4f)(float r, float g, float b, float a);
    void (*Color4ub)(int r, int g, int b, int a);
    void (*TexCoord2f)(float u, float v);
    void (*Vertex3fv)(float *worldPnt);
    void (*Vertex3f)(float x, float y, float z);
    void (*Brightness)(float brightness);
    void (*CullFace)(int style);
    int (*SpriteTexture)(model_t *pSpriteModel, int frame);
    int (*WorldToScreen)(float *world, float *screen);
    void (*Fog)(float *flFogColor, float flStart, float flEnd, int bOn);
    void (*ScreenToWorld)(float *screen, float *world);
    void (*GetMatrix)(int pname, float *matrix);
    int (*BoxInPVS)(float *mins, float *maxs);
    void (*LightAtPoint)(float *pos, float *value);
    void (*Color4fRendermode)(float r, float g, float b, float a, int rendermode);
    void (*FogParams)(float flDensity, int iFogSkybox);
} triangleapi_t;
/* the engine functions of the client (the members after pNetAPI are not known to be used here) */
typedef struct cl_enginefuncs_s {
    int (*pfnSPR_Load)(const char *szPicName);
    int (*pfnSPR_Frames)(int hPic);
    int (*pfnSPR_Height)(int hPic, int frame);
    int (*pfnSPR_Width)(int hPic, int frame);
    void (*pfnSPR_Set)(int hPic, int r, int g, int b);
    void (*pfnSPR_Draw)(int frame, int x, int y, const void *prc);
    void (*pfnSPR_DrawHoles)(int frame, int x, int y, const void *prc);
    void (*pfnSPR_DrawAdditive)(int frame, int x, int y, const void *prc);
    void (*pfnSPR_EnableScissor)(int x, int y, int width, int height);
    void (*pfnSPR_DisableScissor)(void);
    void *(*pfnSPR_GetList)(char *psz, int *piCount);
    void (*pfnFillRGBA)(int x, int y, int width, int height, int r, int g, int b, int a);
    int (*pfnGetScreenInfo)(void *pscrinfo);
    void *pfnSetCrosshair;
    cvar_t *(*pfnRegisterVariable)(const char *szName, const char *szValue, int flags);     /* 543120 */
    float (*pfnGetCvarFloat)(const char *szName);
    char *(*pfnGetCvarString)(const char *szName);
    int (*pfnAddCommand)(const char *cmd_name, void (*function)(void));
    int (*pfnHookUserMsg)(const char *szMsgName, void *pfn);
    int (*pfnServerCmd)(const char *szCmdString);
    int (*pfnClientCmd)(const char *szCmdString);
    void (*pfnGetPlayerInfo)(int ent_num, void *pinfo);
    void (*pfnPlaySoundByName)(const char *szSound, float volume);
    void (*pfnPlaySoundByIndex)(int iSound, float volume);
    void (*pfnAngleVectors)(const float *vecAngles, float *forward, float *right, float *up);
    void *(*pfnTextMessageGet)(const char *pName);
    int (*pfnDrawCharacter)(int x, int y, int number, int r, int g, int b);
    int (*pfnDrawConsoleString)(int x, int y, char *string);
    void (*pfnDrawSetTextColor)(float r, float g, float b);
    void (*pfnDrawConsoleStringLen)(const char *string, int *length, int *height);
    void (*pfnConsolePrint)(const char *string);
    void (*pfnCenterPrint)(const char *string);
    int (*GetWindowCenterX)(void);
    int (*GetWindowCenterY)(void);
    void (*GetViewAngles)(float *);
    void (*SetViewAngles)(float *);
    int (*GetMaxClients)(void);
    void (*Cvar_SetValue)(const char *cvar, float value);
    int (*Cmd_Argc)(void);
    char *(*Cmd_Argv)(int arg);
    void (*Con_Printf)(const char *fmt, ...);
    void (*Con_DPrintf)(const char *fmt, ...);
    void (*Con_NPrintf)(int pos, const char *fmt, ...);
    void *Con_NXPrintf;
    const char *(*PhysInfo_ValueForKey)(const char *key);
    const char *(*ServerInfo_ValueForKey)(const char *key);
    float (*GetClientMaxspeed)(void);
    int (*CheckParm)(const char *parm, char **ppnext);
    void (*Key_Event)(int key, int down);
    void (*GetMousePosition)(int *mx, int *my);
    int (*IsNoClipping)(void);
    cl_entity_t *(*GetLocalPlayer)(void);
    cl_entity_t *(*GetViewModel)(void);
    cl_entity_t *(*GetEntityByIndex)(int idx);
#ifdef DECOMP_TEST
    float (*GetClientTime)(void);
#else
    double (*GetClientTime)(void);                /* the engine's C returns double (x87 st0 on the Xbox): d0 on the Vita, not s0 */
#endif
    void (*V_CalcShake)(void);
    void (*V_ApplyShake)(float *origin, float *angles, float factor);
    int (*PM_PointContents)(float *point, int *truecontents);
    int (*PM_WaterEntity)(float *p);
    pmtrace_t *(*PM_TraceLine)(float *start, float *end, int flags, int usehull, int ignore_pe);
    model_t *(*CL_LoadModel)(const char *modelname, int *index);
    int (*CL_CreateVisibleEntity)(int type, cl_entity_t *ent);
    const model_t *(*GetSpritePointer)(int hSprite);
    void (*pfnPlaySoundByNameAtLocation)(const char *szSound, float volume, float *origin);
    unsigned short (*pfnPrecacheEvent)(int type, const char *psz);
    void (*pfnPlaybackEvent)(int flags, const edict_t *pInvoker, int eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
    void (*pfnWeaponAnim)(int iAnim, int body);
    float (*pfnRandomFloat)(float flLow, float flHigh);
    int (*pfnRandomLong)(int lLow, int lHigh);
    void (*pfnHookEvent)(const char *name, void *pfnEvent);
    int (*Con_IsVisible)(void);
    const char *(*pfnGetGameDirectory)(void);
    cvar_t *(*pfnGetCvarPointer)(const char *szName);
    const char *(*Key_LookupBinding)(const char *pBinding);
    const char *(*pfnGetLevelName)(void);
    void (*pfnGetScreenFade)(void *fade);
    void (*pfnSetScreenFade)(void *fade);
    void *(*VGui_GetPanel)(void);
    void (*VGui_ViewportPaintBackground)(int *extents);
    byte *(*COM_LoadFile)(const char *path, int usehunk, int *pLength);
    char *(*COM_ParseFile)(char *data, char *token);
    void (*COM_FreeFile)(void *buffer);
    triangleapi_t *pTriAPI;
    efx_api_t *pEfxAPI;                      /* 543234 */
    event_api_t *pEventAPI;                  /* 543238 */
    demo_api_t *pDemoAPI;                    /* 54323C */
    void *pNetAPI, *pVoiceTweak;
    int (*IsSpectateOnly)(void);             /* 543248 */
    void *LoadMapSprite, *COM_AddAppDirectoryToSearchPath, *COM_ExpandFilename, *PlayerInfo_ValueForKey, *PlayerInfo_SetValueForKey;
    int (*GetPlayerUniqueID)(int iPlayer, char playerID[16]);        /* 543260 */
    void *GetTrackerIDForPlayer, *GetPlayerForTrackerID;
    int (*pfnServerCmdUnreliable)(char *szCmdString);                /* 54326C */
    void *rest[22];
} cl_enginefunc_t;
_Static_assert(__builtin_offsetof(cl_enginefunc_t, pfnRegisterVariable) == 0x38 && __builtin_offsetof(cl_enginefunc_t, GetMaxClients) == 0x90 && __builtin_offsetof(cl_enginefunc_t, pEfxAPI) == 0x14C && __builtin_offsetof(cl_enginefunc_t, IsSpectateOnly) == 0x160 && __builtin_offsetof(efx_api_t, CL_AllocDlight) == 0x100, "cl_enginefunc_t");
typedef struct { short lerp_msec; byte msec; vec3_t viewangles; float forwardmove, sidemove, upmove; byte lightlevel; unsigned short buttons; byte impulse, weaponselect; int impact_index; vec3_t impact_position; } usercmd_t;
_Static_assert(__builtin_offsetof(usercmd_t, buttons) == 0x1E && __builtin_offsetof(usercmd_t, weaponselect) == 0x21, "usercmd_t");
typedef struct { entity_state_t playerstate; byte _pad; clientdata_t client; weapon_data_t weapondata[32]; } local_state_t;
_Static_assert(__builtin_offsetof(local_state_t, client) == 0xFC && __builtin_offsetof(local_state_t, weapondata) == 0x2CC, "local_state_t");
GLOBAL(cl_enginefunc_t, gEngfuncs);          /* 5430E8 */
GLOBAL(globalvars_t *, g_pClientGlobals);    /* 552B94 */
GLOBAL(int, g_iUser1);                       /* 548748: observer mode of the local player */
GLOBAL(int, g_iUser2);                       /* 548744: first observer target */
GLOBAL(int, g_iUser3);                       /* 548738 */
GLOBAL(int, g_iTeamNumber);                  /* 548740 */
GLOBAL(CHud, gHUD);                          /* 5623D0 */
GLOBAL(extra_player_info_t, g_PlayerExtraInfo[]);   /* 57E978 */
long double sinl(long double); long double cosl(long double); long double sqrtl(long double); long double atan2l(long double, long double); long double fmodl(long double, long double);
/* input.cpp */
void KeyDown(kbutton_t *b); void KeyUp(kbutton_t *b);
float CL_KeyState(kbutton_t *key);
#define DotProduct(a, b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#endif
