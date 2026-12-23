/* cbase_enums_c2.h: engine and entity constants (const.h, in_buttons.h, cbase.h of the HLSDK) shared by player_c2.h, basedll_c22.h
 * and weapons_c2.h.  Not together with util_c2.h, which still has its own copies. */
#ifndef CBASE_ENUMS_C2_H
#define CBASE_ENUMS_C2_H
enum { at_notice, at_console, at_aiconsole, at_warning, at_error, at_logged };
enum { MOVETYPE_NONE, MOVETYPE_WALK = 3, MOVETYPE_STEP, MOVETYPE_FLY, MOVETYPE_TOSS, MOVETYPE_PUSH, MOVETYPE_NOCLIP, MOVETYPE_FLYMISSILE,
       MOVETYPE_BOUNCE, MOVETYPE_BOUNCEMISSILE, MOVETYPE_FOLLOW, MOVETYPE_PUSHSTEP };
enum { SOLID_NOT, SOLID_TRIGGER, SOLID_BBOX, SOLID_SLIDEBOX, SOLID_BSP };
enum { DEAD_NO, DEAD_DYING, DEAD_DEAD, DEAD_RESPAWNABLE, DEAD_DISCARDBODY };
enum { USE_OFF, USE_ON, USE_SET, USE_TOGGLE };
enum { CHAN_AUTO, CHAN_WEAPON, CHAN_VOICE, CHAN_ITEM, CHAN_BODY, CHAN_STREAM, CHAN_STATIC };
enum { FL_CONVEYOR = 1 << 2, FL_CLIENT = 1 << 3, FL_INWATER = 1 << 4, FL_ONGROUND = 1 << 9, FL_WATERJUMP = 1 << 11, FL_FROZEN = 1 << 12,
       FL_FAKECLIENT = 1 << 13, FL_DUCKING = 1 << 14, FL_CUSTOMENTITY = 1 << 20, FL_ONTRAIN = 1 << 24, FL_SPECTATOR = 1 << 26,
       FL_KILLME = 1 << 30, FL_DORMANT = 1 << 31 };
enum { EF_DIMLIGHT = 8, EF_NOINTERP = 32, EF_NODRAW = 128 };
enum { IN_ATTACK = 1 << 0, IN_JUMP = 1 << 1, IN_DUCK = 1 << 2, IN_FORWARD = 1 << 3, IN_BACK = 1 << 4, IN_USE = 1 << 5, IN_MOVELEFT = 1 << 9,
       IN_MOVERIGHT = 1 << 10, IN_ATTACK2 = 1 << 11, IN_RELOAD = 1 << 13, IN_SCORE = 1 << 15 };
enum { FCAP_MUST_SPAWN = 4, FCAP_IMPULSE_USE = 8, FCAP_CONTINUOUS_USE = 0x10, FCAP_ONOFF_USE = 0x20, FCAP_DIRECTIONAL_USE = 0x40,
       FCAP_DONT_SAVE = 1 << 31 };
enum { PRIMARY_WEAPON_SLOT = 1, PISTOL_SLOT, KNIFE_SLOT, GRENADE_SLOT, C4_SLOT };     /* CBasePlayer::m_rgpPlayerItems */
#endif
