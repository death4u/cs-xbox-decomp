/* generated from tests/w3_thunks.py and tests/w7_thunks.py: in the test image the weapons call the ORIGINAL versions
 * of these (through src/test/thunks_w3.c / thunks_w7.c, so tests/w3lib.py stubs see the calls); the Vita build calls the
 * decompiled C. */
#ifdef DECOMP_TEST
#define CBasePlayerWeapon_DefaultDeploy w3o_CBasePlayerWeapon_DefaultDeploy
#define CBasePlayerWeapon_DefaultDeployViewModel w3o_CBasePlayerWeapon_DefaultDeployViewModel
#define CBasePlayerWeapon_FallInit w3o_CBasePlayerWeapon_FallInit
#define CBasePlayerWeapon_DefaultReload w3o_CBasePlayerWeapon_DefaultReload
#define CBasePlayer_SetAnimation w3o_CBasePlayer_SetAnimation
#define FireBullets3Args_Init w3o_FireBullets3Args_Init
#define CBaseEntity_FireBullets3 w3o_CBaseEntity_FireBullets3
#define UTIL_VecToAngles w3o_UTIL_VecToAngles
#define CBasePlayer_GetAutoaimVector w3o_CBasePlayer_GetAutoaimVector
#define PLAYBACK_EVENT_FULL w3o_PLAYBACK_EVENT_FULL
#define CBasePlayerWeapon_KickBack w3o_CBasePlayerWeapon_KickBack
#define CBasePlayer_Radio w3o_CBasePlayer_Radio
#define CGrenade_ShootTimed w3o_CGrenade_ShootTimed
#define CGrenade_ShootSmokeGrenade w3o_CGrenade_ShootSmokeGrenade
#define CGrenade_ShootTimed2 w3o_CGrenade_ShootTimed2
#define EMIT_SOUND_DYN w3o_EMIT_SOUND_DYN
#define UTIL_SharedRandomLong w3o_UTIL_SharedRandomLong
#define CBasePlayer_SetProgressBarTime w3o_CBasePlayer_SetProgressBarTime
#define FStrEq w3o_FStrEq
#define UTIL_SharedRandomFloat w3o_UTIL_SharedRandomFloat
#define CL_TraceLine w3o_CL_TraceLine
#define CGrenade_ShootSatchelCharge w3o_CGrenade_ShootSatchelCharge
#define CBasePlayer_SetBombIcon w3o_CBasePlayer_SetBombIcon
#define CBaseEntity_SUB_Remove w3o_CBaseEntity_SUB_Remove
#define WeaponsResource_AddWeapon w3o_WeaponsResource_AddWeapon
#define WeaponsResource_GetFirstPos w3o_WeaponsResource_GetFirstPos
#define WeaponsResource_GetNextActivePos w3o_WeaponsResource_GetNextActivePos
#define WeaponsResource_HasAmmo w3o_WeaponsResource_HasAmmo
#define CHudMenu_SelectMenuItem w3o_CHudMenu_SelectMenuItem
#define CBasePlayerItem_FallThink w3o_CBasePlayerItem_FallThink   /* C4 Spawn stores its address: the original in tests */
#define TEXTURETYPE_PlaySound w3o_TEXTURETYPE_PlaySound   /* w7 tests stub the originals of these (chat2 decompiled them) */
#define Broadcast w3o_Broadcast
#define UTIL_LogPrintf w3o_UTIL_LogPrintf
#endif
