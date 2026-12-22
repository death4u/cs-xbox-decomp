/* sound_ambient_c2.c - ambient_generic, env_sound and speaker (decompiled from default.xbe; ReGameDLL sound.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CAmbientGeneric_vtbl[]);                  /* 351AF8 */
GLOBAL(void *, CEnvSound_vtbl[]);                        /* 3518F8 */
GLOBAL(void *, CSpeaker_vtbl[]);                         /* 3519F8 */
GLOBAL(TYPEDESCRIPTION, CAmbientGeneric_m_SaveData[4]);  /* 37F718 */
GLOBAL(TYPEDESCRIPTION, CEnvSound_m_SaveData[2]);        /* 37F758 */
GLOBAL(TYPEDESCRIPTION, CSpeaker_m_SaveData[1]);         /* 37F778 */
enum { CDPVPRESETMAX = 27 };
GLOBAL(const dynpitchvol_t, rgdpvpreset[CDPVPRESETMAX]); /* 37EC88 */
GLOBAL(float, CTalkMonster_g_talkWaitTime);              /* 552B0C */
enum { SF_AMBIENT_SOUND_EVERYWHERE = 1, SF_AMBIENT_SOUND_SMALLRADIUS = 2, SF_AMBIENT_SOUND_MEDIUMRADIUS = 4, SF_AMBIENT_SOUND_LARGERADIUS = 8, SF_AMBIENT_SOUND_START_SILENT = 16,
    SF_AMBIENT_SOUND_NOT_LOOPING = 32, SPEAKER_START_SILENT = 1 };
enum { SND_STOP = 1 << 5, SND_CHANGE_VOL = 1 << 6, SND_CHANGE_PITCH = 1 << 7, SND_SPAWNING = 1 << 8 };
enum { LFO_OFF, LFO_SQUARE, LFO_TRIANGLE, LFO_RANDOM };
enum { SVC_ROOMTYPE = 37, PITCH_NORM = 100 };
#define ATTN_NONE 0.0f
#define ATTN_STATIC 1.25f
#define ATTN_NORM 0.8f
#define ATTN_IDLE 2.0f
CAmbientGeneric *GetClassPtr_CAmbientGeneric(entvars_t *pev);
CEnvSound *GetClassPtr_CEnvSound(entvars_t *pev);
CSpeaker *GetClassPtr_CSpeaker(entvars_t *pev);

static inline int iabs(int x) { return x < 0 ? -x : x; }
/* the parts all four Save functions share */
static int SaveBase(void *selfp, CSave *save)
{
    CBaseEntity *self = selfp;
    return CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, 87) && CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5);
}

/* 150B40: ambient_generic */
void ambient_generic(entvars_t *pev) { GetClassPtr_CAmbientGeneric(pev); }

/* 150B50: CAmbientGeneric_Save */
int CAmbientGeneric_Save(CAmbientGeneric *self, CSave *save) { return SaveBase(self, save) ? CSave_WriteFields(save, "CAmbientGeneric", self, CAmbientGeneric_m_SaveData, 4) : FALSE; }

/* 150BB0: CAmbientGeneric_Restore */
int CAmbientGeneric_Restore(CAmbientGeneric *self, CRestore *restore)
{
    return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CAmbientGeneric", self, CAmbientGeneric_m_SaveData, 4) : FALSE;
}

static void SetAttenuation(CAmbientGeneric *self)
{
    int flags = self->pev->spawnflags;
    if (flags & SF_AMBIENT_SOUND_EVERYWHERE) self->m_flAttenuation = ATTN_NONE;
    else if (flags & SF_AMBIENT_SOUND_SMALLRADIUS) self->m_flAttenuation = ATTN_IDLE;
    else if (flags & SF_AMBIENT_SOUND_MEDIUMRADIUS) self->m_flAttenuation = ATTN_STATIC;
    else if (flags & SF_AMBIENT_SOUND_LARGERADIUS) self->m_flAttenuation = ATTN_NORM;
    else self->m_flAttenuation = ATTN_STATIC;   /* if the designer didn't set a sound attenuation, default to one */
}

/* starts, changes or stops the entity's sound; volume in percent */
static void EmitAmbient(CAmbientGeneric *self, int vol, float attenuation, int flags, int pitch)
{
    entvars_t *pev = self->pev;
    UTIL_EmitAmbientSound(ENT(pev), pev->origin, STRING(pev->message), vol * 0.01, attenuation, flags, pitch);
}

static void EmptyAmbient(CAmbientGeneric *self)
{
    entvars_t *pev = self->pev;
    g_engfuncs.pfnAlertMessage(AT_ERROR, "EMPTY AMBIENT AT: %f, %f, %f\n", pev->origin[0], pev->origin[1], pev->origin[2]);
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_pfnThink = CBaseEntity_SUB_Remove;
}

/* 150BE0: CAmbientGeneric_Spawn */
void CAmbientGeneric_Spawn(CAmbientGeneric *self)
{
    entvars_t *pev = self->pev;
    SetAttenuation(self);
    if (!pev->message || strlen_(STRING(pev->message)) < 1) {
        EmptyAmbient(self);
        return;
    }
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;
    /* set up think function for dynamic modification of ambient sound's pitch or volume.  Don't start thinking yet */
    self->m_pfnThink = CAmbientGeneric_RampThink;
    pev->nextthink = 0;
    /* allow on/off switching via the 'use' function */
    self->m_pfnUse = CAmbientGeneric_ToggleUse;
    self->m_fActive = FALSE;
    self->m_fLooping = (pev->spawnflags & SF_AMBIENT_SOUND_NOT_LOOPING) == 0;
    V_CBaseEntity_Precache(self);
}

/* 150CF0: CAmbientGeneric_Restart (a new round starts) */
void CAmbientGeneric_Restart(CAmbientGeneric *self)
{
    entvars_t *pev = self->pev;
    SetAttenuation(self);
    if (!pev->message || strlen_(STRING(pev->message)) < 1) {
        EmptyAmbient(self);
        return;
    }
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;
    self->m_pfnThink = CAmbientGeneric_RampThink;
    pev->nextthink = 0;
    self->m_pfnUse = CAmbientGeneric_ToggleUse;
    self->m_fActive = FALSE;
    CAmbientGeneric_InitModulationParms(self);
    pev->nextthink = gpGlobals->time + 0.1;
    if (pev->spawnflags & SF_AMBIENT_SOUND_NOT_LOOPING) {
        self->m_fLooping = FALSE;
        return;
    }
    self->m_fLooping = TRUE;
    self->m_fActive = TRUE;
    EmitAmbient(self, self->m_dpv.vol, self->m_flAttenuation, 0, self->m_dpv.pitch);
}

/* 150E70: CAmbientGeneric_Precache */
void CAmbientGeneric_Precache(CAmbientGeneric *self)
{
    entvars_t *pev = self->pev;
    const char *szSoundFile = STRING(pev->message);
    if (pev->message && strlen_(szSoundFile) > 1 && *szSoundFile != '!' && !g_fClientSide) g_engfuncs.pfnPrecacheSound(szSoundFile);
    /* init all dynamic modulation parms */
    CAmbientGeneric_InitModulationParms(self);
    /* start the sound ASAP */
    if (!(pev->spawnflags & SF_AMBIENT_SOUND_START_SILENT) && self->m_fLooping) self->m_fActive = TRUE;
    if (self->m_fActive) {
        EmitAmbient(self, self->m_dpv.vol, self->m_flAttenuation, SND_SPAWNING, self->m_dpv.pitch);
        pev->nextthink = gpGlobals->time + 0.1;
    }
}

/* 150F50: CAmbientGeneric_RampThink (think at 5hz if we are dynamically modifying pitch or volume of the playing sound.  This function will ramp pitch and/or
 * volume up or down, modify pitch/volume with lfo if active) */
void CAmbientGeneric_RampThink(CAmbientGeneric *self)
{
    dynpitchvol_t *dpv = &self->m_dpv;
    int pitch = dpv->pitch, vol = dpv->vol, flags = 0;
    BOOL fChanged = FALSE;   /* FALSE if pitch and vol remain unchanged this round */
    int prev;
    if (!dpv->spinup && !dpv->spindown && !dpv->fadein && !dpv->fadeout && !dpv->lfotype) return;   /* no ramps or lfo, stop thinking */
    /* pitch envelope */
    if (dpv->spinup || dpv->spindown) {
        prev = dpv->pitchfrac >> 8;
        if (dpv->spinup > 0) dpv->pitchfrac += dpv->spinup;
        else if (dpv->spindown > 0) dpv->pitchfrac -= dpv->spindown;
        pitch = dpv->pitchfrac >> 8;
        if (pitch > dpv->pitchrun) {
            pitch = dpv->pitchrun;
            dpv->spinup = 0;   /* done with ramp up */
        }
        if (pitch < dpv->pitchstart) {
            dpv->spindown = 0;   /* done with ramp down */
            EmitAmbient(self, 0, 0, SND_STOP, 0);   /* shut sound off */
            return;   /* without setting nextthink */
        }
        if (pitch > 255) pitch = 255;
        if (pitch < 1) pitch = 1;
        dpv->pitch = pitch;
        fChanged |= prev != pitch;
        flags |= SND_CHANGE_PITCH;
    }
    /* amplitude envelope */
    if (dpv->fadein || dpv->fadeout) {
        prev = dpv->volfrac >> 8;
        if (dpv->fadein > 0) dpv->volfrac += dpv->fadein;
        else if (dpv->fadeout > 0) dpv->volfrac -= dpv->fadeout;
        vol = dpv->volfrac >> 8;
        if (vol > dpv->volrun) {
            vol = dpv->volrun;
            dpv->fadein = 0;   /* done with ramp up */
        }
        if (vol < dpv->volstart) {
            dpv->fadeout = 0;   /* done with ramp down */
            EmitAmbient(self, 0, 0, SND_STOP, 0);
            return;
        }
        if (vol > 100) vol = 100;
        if (vol < 1) vol = 1;
        dpv->vol = vol;
        fChanged |= prev != vol;
        flags |= SND_CHANGE_VOL;
    }
    /* update pitch/vol envelope with lfo */
    if (dpv->lfotype) {
        if (dpv->lfofrac > 0x6FFFFFFF) dpv->lfofrac = 0;
        /* update lfo, lfofrac/255 makes a triangle wave 0-255 */
        dpv->lfofrac += dpv->lforate;
        int pos = dpv->lfofrac >> 8;
        if (dpv->lfofrac < 0) {
            dpv->lfofrac = 0;
            dpv->lforate = iabs(dpv->lforate);
            pos = 0;
        } else if (pos > 255) {
            pos = 255;
            dpv->lfofrac = 255 << 8;
            dpv->lforate = -iabs(dpv->lforate);
        }
        switch (dpv->lfotype) {
        case LFO_SQUARE: dpv->lfomult = pos < 128 ? 255 : 0; break;
        case LFO_RANDOM:
            if (pos == 255) dpv->lfomult = g_engfuncs.pfnRandomLong(0, 255);
            break;
        case LFO_TRIANGLE:
        default: dpv->lfomult = pos; break;
        }
        if (dpv->lfomodpitch) {
            prev = pitch;
            /* pitch 0-255 */
            pitch += ((dpv->lfomult - 128) * dpv->lfomodpitch) / 100;
            if (pitch > 255) pitch = 255;
            if (pitch < 1) pitch = 1;
            fChanged |= prev != pitch;
            flags |= SND_CHANGE_PITCH;
        }
        if (dpv->lfomodvol) {
            prev = vol;
            /* vol 0-100 */
            vol += ((dpv->lfomult - 128) * dpv->lfomodvol) / 100;
            if (vol > 100) vol = 100;
            if (vol < 0) vol = 0;
            fChanged |= prev != vol;
            flags |= SND_CHANGE_VOL;
        }
    }
    /* send update to playing sound only if we actually changed pitch or volume in this routine */
    if (flags && fChanged) {
        if (pitch == PITCH_NORM) pitch = PITCH_NORM + 1;   /* don't send 'no pitch'! */
        EmitAmbient(self, vol, self->m_flAttenuation, flags, pitch);
    }
    /* update ramps at 5hz */
    self->pev->nextthink = gpGlobals->time + 0.2;
}

/* a ramp time of 1 to 100 as the step per think, in 1/256 */
static inline int RampStep(int time) { return time > 0 ? (101 - time) * 64 : time; }

/* 151350: CAmbientGeneric_InitModulationParms (init all ramp params in preparation to play a new sound) */
void CAmbientGeneric_InitModulationParms(CAmbientGeneric *self)
{
    dynpitchvol_t *dpv = &self->m_dpv;
    /* 0 - 100 */
    dpv->volrun = self->pev->health * 10;
    if (dpv->volrun > 100) dpv->volrun = 100;
    if (dpv->volrun < 0) dpv->volrun = 0;
    /* get presets */
    if (dpv->preset != 0 && dpv->preset <= CDPVPRESETMAX) {
        /* load preset values */
        *dpv = rgdpvpreset[dpv->preset - 1];
        /* fixup preset values, just like fixups in KeyValue routine */
        dpv->spindown = RampStep(dpv->spindown);
        dpv->spinup = RampStep(dpv->spinup);
        dpv->volstart *= 10;
        dpv->volrun *= 10;
        dpv->fadein = RampStep(dpv->fadein);
        dpv->fadeout = RampStep(dpv->fadeout);
        dpv->lforate <<= 8;
        dpv->fadeinsav = dpv->fadein;
        dpv->fadeoutsav = dpv->fadeout;
        dpv->spinupsav = dpv->spinup;
        dpv->spindownsav = dpv->spindown;
    }
    dpv->fadein = dpv->fadeinsav;
    dpv->fadeout = 0;
    dpv->vol = dpv->fadein ? dpv->volstart : dpv->volrun;
    dpv->spinup = dpv->spinupsav;
    dpv->spindown = 0;
    dpv->pitch = dpv->spinup ? dpv->pitchstart : dpv->pitchrun;
    if (dpv->pitch == 0) dpv->pitch = PITCH_NORM;
    dpv->pitchfrac = dpv->pitch << 8;
    dpv->volfrac = dpv->vol << 8;
    dpv->lfofrac = 0;
    dpv->lforate = iabs(dpv->lforate);
    dpv->cspincount = 1;
    if (dpv->cspinup) {
        int pitchinc = (255 - dpv->pitchstart) / dpv->cspinup;
        dpv->pitchrun = dpv->pitchstart + pitchinc;
        if (dpv->pitchrun > 255) dpv->pitchrun = 255;
    }
    /* if there is a pitch modulation, start at a pitch other than 'no pitch' */
    if ((dpv->spinupsav || dpv->spindownsav || (dpv->lfotype && dpv->lfomodpitch)) && dpv->pitch == PITCH_NORM) dpv->pitch = PITCH_NORM + 1;
}

/* 1515A0: CAmbientGeneric_ToggleUse (turns an ambient sound on or off.  If the ambient is a looping sound, mark sound as active (m_fActive) if it's playing,
 * innactive if not.  If the sound is not a looping sound, never mark it as active) */
void CAmbientGeneric_ToggleUse(CAmbientGeneric *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    dynpitchvol_t *dpv = &self->m_dpv;
    entvars_t *pev = self->pev;
    if (useType != USE_TOGGLE && ((self->m_fActive && useType == USE_ON) || (!self->m_fActive && useType == USE_OFF))) return;
    /* directly change pitch if arg passed.  Only works if sound is already playing */
    if (useType == USE_SET && self->m_fActive) {   /* momentary buttons will pass down a float in here */
        float fraction = value;
        if (fraction > 1.0) fraction = 1.0f;
        if (fraction < 0.0) fraction = 0.01f;
        dpv->pitch = (xreal)fraction * 255;
        EmitAmbient(self, 0, 0, SND_CHANGE_PITCH, dpv->pitch);
        return;
    }
    /* toggle */
    if (self->m_fActive) {   /* turn sound off */
        if (dpv->cspinup) {
            /* don't actually shut off.  Each toggle causes incremental spinup to max pitch */
            if (dpv->cspincount > dpv->cspinup) return;
            dpv->cspincount++;
            int pitchinc = (255 - dpv->pitchstart) / dpv->cspinup;
            dpv->spinup = dpv->spinupsav;
            dpv->spindown = 0;
            dpv->pitchrun = dpv->pitchstart + pitchinc * dpv->cspincount;
            if (dpv->pitchrun > 255) dpv->pitchrun = 255;
            pev->nextthink = gpGlobals->time + 0.1;
        } else {
            self->m_fActive = FALSE;
            /* HACKHACK - this makes the code in Precache() work properly after a save/restore */
            pev->spawnflags |= SF_AMBIENT_SOUND_START_SILENT;
            if (dpv->spindownsav || dpv->fadeoutsav) {
                /* spin it down (or fade it) before shutoff if spindown is set */
                dpv->spindown = dpv->spindownsav;
                dpv->spinup = 0;
                dpv->fadeout = dpv->fadeoutsav;
                dpv->fadein = 0;
                pev->nextthink = gpGlobals->time + 0.1;
            } else
                EmitAmbient(self, 0, 0, SND_STOP, 0);
        }
        return;
    }
    /* turn sound on.  Only toggle if this is a looping sound.  If not looping, each trigger will cause the sound to play.  If the sound is still playing from
     * a previous trigger press, it will be shut off and then restarted */
    if (self->m_fLooping) self->m_fActive = TRUE;
    else EmitAmbient(self, 0, 0, SND_STOP, 0);   /* shut sound off now - may be interrupting a long non-looping sound */
    /* init all ramp params for startup */
    CAmbientGeneric_InitModulationParms(self);
    EmitAmbient(self, dpv->vol, self->m_flAttenuation, 0, dpv->pitch);
    pev->nextthink = gpGlobals->time + 0.1;
}

static int ClampLong(const char *value, int low, int high)
{
    int x = atol(value);
    if (x > high) x = high;
    if (x < low) x = low;
    return x;
}

/* 1517F0: CAmbientGeneric_KeyValue (load key/value pairs passed from the map file.  Note that these params are initialized when the entity is allocated) */
void CAmbientGeneric_KeyValue(CAmbientGeneric *self, KeyValueData *pkvd)
{
    dynpitchvol_t *dpv = &self->m_dpv;
    const char *key = pkvd->szKeyName, *value = pkvd->szValue;
    if (FStrEq(key, "preset")) dpv->preset = atol(value);
    else if (FStrEq(key, "pitch")) dpv->pitchrun = ClampLong(value, 0, 255);
    else if (FStrEq(key, "pitchstart")) dpv->pitchstart = ClampLong(value, 0, 255);
    else if (FStrEq(key, "spinup")) dpv->spinupsav = dpv->spinup = RampStep(ClampLong(value, 0, 100));
    else if (FStrEq(key, "spindown")) dpv->spindownsav = dpv->spindown = RampStep(ClampLong(value, 0, 100));
    else if (FStrEq(key, "volstart")) dpv->volstart = ClampLong(value, 0, 10) * 10;   /* 0 - 100 */
    else if (FStrEq(key, "fadein")) dpv->fadeinsav = dpv->fadein = RampStep(ClampLong(value, 0, 100));
    else if (FStrEq(key, "fadeout")) dpv->fadeoutsav = dpv->fadeout = RampStep(ClampLong(value, 0, 100));
    else if (FStrEq(key, "lfotype")) {
        dpv->lfotype = atol(value);
        if (dpv->lfotype > 4) dpv->lfotype = LFO_TRIANGLE;
    } else if (FStrEq(key, "lforate")) dpv->lforate = ClampLong(value, 0, 1000) << 8;
    else if (FStrEq(key, "lfomodpitch")) dpv->lfomodpitch = ClampLong(value, 0, 100);
    else if (FStrEq(key, "lfomodvol")) dpv->lfomodvol = ClampLong(value, 0, 100);
    else if (FStrEq(key, "cspinup")) dpv->cspinup = ClampLong(value, 0, 100);
    else {
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 151CE0: env_sound */
void env_sound(entvars_t *pev) { GetClassPtr_CEnvSound(pev); }

/* 151CF0: CEnvSound_Save */
int CEnvSound_Save(CEnvSound *self, CSave *save) { return SaveBase(self, save) ? CSave_WriteFields(save, "CEnvSound", self, CEnvSound_m_SaveData, 2) : FALSE; }

/* 151D50: CEnvSound_Restore */
int CEnvSound_Restore(CEnvSound *self, CRestore *restore) { return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CEnvSound", self, CEnvSound_m_SaveData, 2) : FALSE; }

/* 151D80: CEnvSound_KeyValue */
void CEnvSound_KeyValue(CEnvSound *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "radius")) {
        self->m_flRadius = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    }
    if (FStrEq(pkvd->szKeyName, "roomtype")) {
        self->m_flRoomtype = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    }
}

/* 151DF0: FEnvSoundInRange (returns TRUE if the given sound entity (pev) is in range and can see the given player entity (pevTarget)) */
BOOL FEnvSoundInRange(entvars_t *pev, entvars_t *pevTarget, float *pflRange)
{
    CEnvSound *pSound = GetClassPtr_CEnvSound(pev);
    float vecSpot1[3], vecSpot2[3], vecRange[3];
    TraceResult tr;
    for (int i = 0; i < 3; i++) {
        vecSpot1[i] = (xreal)pev->view_ofs[i] + pev->origin[i];
        vecSpot2[i] = (xreal)pevTarget->origin[i] + pevTarget->view_ofs[i];
    }
    UTIL_TraceLine(vecSpot1, vecSpot2, TRUE, ENT(pev), &tr);
    /* check if line crosses water boundary, or is blocked */
    if ((tr.fInOpen && tr.fInWater) || tr.flFraction != 1) return FALSE;
    /* calc range from sound entity to player */
    for (int i = 0; i < 3; i++) vecRange[i] = (xreal)tr.vecEndPos[i] - vecSpot1[i];
    xreal flRange = sqrt((xreal)vecRange[2] * vecRange[2] + (xreal)vecRange[1] * vecRange[1] + (xreal)vecRange[0] * vecRange[0]);
    if (flRange > pSound->m_flRadius) return FALSE;
    if (pflRange) *pflRange = flRange;
    return TRUE;
}

/* 151F40: CEnvSound_Think (A client that is visible and in range of a sound entity will have its room_type set by that sound entity.  If two or more sound
 * entities are contending for a client, then the nearest sound entity to the client will set the client's room_type.  A client's room_type will remain set
 * to its prior value until a new in-range, visible sound entity resets a new room_type) */
void CEnvSound_Think(CEnvSound *self)
{
    /* get pointer to client if visible; FindClientInPVS will cycle through visible clients on consecutive calls */
    edict_t *pentPlayer = g_engfuncs.pfnFindClientInPVS(ENT(self->pev));
    float flRange;
    if (FNullEnt(pentPlayer)) goto env_sound_Think_slow;   /* no player in pvs of sound entity, slow it down */
    CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(VARS(pentPlayer));
    /* check to see if this is the sound entity that is currently affecting this player */
    if (!FNullEnt(pPlayer->m_pentSndLast) && pPlayer->m_pentSndLast == ENT(self->pev)) {
        /* this is the entity currently affecting player, check for validity */
        if (pPlayer->m_flSndRoomtype != 0 && pPlayer->m_flSndRange != 0) {
            /* we're looking at a valid sound entity affecting player, make sure it's still valid, update range */
            if (FEnvSoundInRange(self->pev, VARS(pentPlayer), &flRange)) {
                pPlayer->m_flSndRange = flRange;
                goto env_sound_Think_fast;
            }
            /* current sound entity affecting player is no longer valid, flag this state by clearing room_type and range.  NOTE: we do not actually change the
             * player's room_type.  NOTE: remember to clear roomtype and range on respawn! */
            pPlayer->m_flSndRange = 0;
            pPlayer->m_flSndRoomtype = 0;
        }
        goto env_sound_Think_slow;   /* entity is affecting player but is out of range, wait passively for another entity to usurp this one */
    }
    /* if we got this far, we're looking at an entity that is contending for current player sound.  The closest entity to player wins */
    if (FEnvSoundInRange(self->pev, VARS(pentPlayer), &flRange) && (flRange < pPlayer->m_flSndRange || pPlayer->m_flSndRange == 0)) {
        /* new entity is closer to player, so it wins */
        pPlayer->m_pentSndLast = ENT(self->pev);
        pPlayer->m_flSndRoomtype = self->m_flRoomtype;
        pPlayer->m_flSndRange = flRange;
        /* send room_type command to player's server.  This should be a rare event - once per change of room_type only! */
        MESSAGE_BEGIN(MSG_ONE, SVC_ROOMTYPE, NULL, pentPlayer);
        WRITE_SHORT((short)(int)self->m_flRoomtype);   /* sequence number */
        MESSAGE_END();
    }
    /* player already has a closer sound entity affecting it: no change */
env_sound_Think_fast:
    self->pev->nextthink = gpGlobals->time + 0.25;
    return;
env_sound_Think_slow:
    self->pev->nextthink = gpGlobals->time + 0.75;
}

/* 1520E0: CEnvSound_Spawn (env_sound - spawn a sound entity that will set player roomtype when player moves in range and sight) */
void CEnvSound_Spawn(CEnvSound *self) { self->pev->nextthink = g_engfuncs.pfnRandomFloat(0, 0.5f) + gpGlobals->time;   /* spread think times */ }

/* 1532C0: speaker */
void speaker(entvars_t *pev) { GetClassPtr_CSpeaker(pev); }

/* 1532D0: CSpeaker_Save */
int CSpeaker_Save(CSpeaker *self, CSave *save) { return SaveBase(self, save) ? CSave_WriteFields(save, "CSpeaker", self, CSpeaker_m_SaveData, 1) : FALSE; }

/* 153330: CSpeaker_Restore */
int CSpeaker_Restore(CSpeaker *self, CRestore *restore) { return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CSpeaker", self, CSpeaker_m_SaveData, 1) : FALSE; }

/* 153360: CSpeaker_Spawn (ambient sound with a sentence group that is played at random times: announcements) */
void CSpeaker_Spawn(CSpeaker *self)
{
    entvars_t *pev = self->pev;
    if (!self->m_preset && (!pev->message || strlen_(STRING(pev->message)) < 1)) {
        g_engfuncs.pfnAlertMessage(AT_ERROR, "SPEAKER with no Level/Sentence! at: %f, %f, %f\n", pev->origin[0], pev->origin[1], pev->origin[2]);
        self->pev->nextthink = gpGlobals->time + 0.1;
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        return;
    }
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;
    self->m_pfnThink = CSpeaker_SpeakerThink;
    pev->nextthink = 0;
    /* allow on/off switching via the 'use' function */
    self->m_pfnUse = CSpeaker_ToggleUse;
    V_CBaseEntity_Precache(self);
}

/* 153420: CSpeaker_Precache */
void CSpeaker_Precache(CSpeaker *self)
{
    /* set first announcement time for random n second */
    if (!(self->pev->spawnflags & SPEAKER_START_SILENT)) self->pev->nextthink = g_engfuncs.pfnRandomFloat(5, 15) + gpGlobals->time;
}

/* 153460: CSpeaker_SpeakerThink */
void CSpeaker_SpeakerThink(CSpeaker *self)
{
    static const char *const presets[] = { "C1A0_", "C1A1_", "C1A2_", "C1A3_", "C1A4_", "C2A1_", "C2A2_", "C2A3_", "C2A4_", "C2A5_", "C3A1_", "C3A2_" };
    float flvolume = self->pev->health * 0.1, flattenuation = 0.3f;
    /* wait for the talking characters to finish first */
    if (gpGlobals->time <= CTalkMonster_g_talkWaitTime) {
        self->pev->nextthink = g_engfuncs.pfnRandomFloat(5, 10) + CTalkMonster_g_talkWaitTime;
        return;
    }
    const char *szSoundFile = "";   /* a preset out of range: uninitialized in the original */
    if (!self->m_preset) szSoundFile = STRING(self->pev->message);   /* go lookup in message for sentence group or sentence */
    else if ((unsigned)(self->m_preset - 1) < 12) szSoundFile = presets[self->m_preset - 1];
    if (szSoundFile[0] == '!') {
        /* play single sentence, one shot */
        UTIL_EmitAmbientSound(ENT(self->pev), self->pev->origin, szSoundFile, flvolume, flattenuation, 0, PITCH_NORM);
        /* shut off and reset */
        self->pev->nextthink = 0;
        return;
    }
    /* make random announcement from sentence group */
    if (SENTENCEG_PlayRndSz(ENT(self->pev), szSoundFile, flvolume, flattenuation, 0, PITCH_NORM) < 0)
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Level Design Error!\nSPEAKER has bad sentence group name: %s\n", szSoundFile);
    /* set next announcement time for random 5 to 10 minute delay (15 seconds to 2 minutes here) */
    self->pev->nextthink = g_engfuncs.pfnRandomFloat(15, 135) + gpGlobals->time;
    CTalkMonster_g_talkWaitTime = (xreal)gpGlobals->time + 5;   /* time delay until it's ok to speak: used so that two NPCs don't talk at once */
}

/* 153640: CSpeaker_ToggleUse (if an announcement is pending, cancel it.  If no announcement is pending, start one) */
void CSpeaker_ToggleUse(CSpeaker *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    BOOL fActive = self->pev->nextthink > 0.0;
    /* fActive is TRUE only if an announcement is pending */
    if (useType != USE_TOGGLE) {
        /* ignore if we're just turning something on that's already on, or turning something off that's already off */
        if ((fActive && useType == USE_ON) || (!fActive && useType == USE_OFF)) return;
        if (useType == USE_ON) {   /* turn on announcements */
            self->pev->nextthink = gpGlobals->time + 0.1;
            return;
        }
        if (useType == USE_OFF) {   /* turn off announcements */
            self->pev->nextthink = 0;
            return;
        }
    }
    /* toggle announcements */
    self->pev->nextthink = fActive ? 0 : gpGlobals->time + 0.1;
}

/* 1536C0: CSpeaker_KeyValue */
void CSpeaker_KeyValue(CSpeaker *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "preset")) {
        self->m_preset = atol(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
}

/* 153710: GetClassPtr_CAmbientGeneric */
CAmbientGeneric *GetClassPtr_CAmbientGeneric(entvars_t *pev) { return GetClassPtr(pev, 0x104, CAmbientGeneric_vtbl); }

/* 153760: GetClassPtr_CEnvSound */
CEnvSound *GetClassPtr_CEnvSound(entvars_t *pev) { return GetClassPtr(pev, 0x9C, CEnvSound_vtbl); }

/* 1537B0: GetClassPtr_CSpeaker */
CSpeaker *GetClassPtr_CSpeaker(entvars_t *pev) { return GetClassPtr(pev, 0x98, CSpeaker_vtbl); }
