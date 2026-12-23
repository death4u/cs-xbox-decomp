/* soundent_c2.c - the entity that keeps the list of sounds that monsters can hear (decompiled from default.xbe; ReGameDLL soundent.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CSoundEnt_vtbl[]);     /* 351700 */
GLOBAL(CSoundEnt *, pSoundEnt);       /* 53811C */
enum { MAX_WORLD_SOUNDS = 64, SOUNDLIST_EMPTY = -1, SOUND_NEVER_EXPIRE = -1, SOUNDLISTTYPE_FREE = 1, SOUNDLISTTYPE_ACTIVE };
CSoundEnt *GetClassPtr_CSoundEnt(entvars_t *pev);

/* 1506C0: soundent */
void soundent(entvars_t *pev) { GetClassPtr_CSoundEnt(pev); }

/* 1506D0: CSoundEnt_Spawn */
void CSoundEnt_Spawn(CSoundEnt *self)
{
    self->pev->solid = SOLID_NOT;
    CSoundEnt_Initialize(self);
    self->pev->nextthink = gpGlobals->time + 1;
}

/* the number of sounds in one of the two lists */
static int ISoundsInList(const CSoundEnt *self, int iListType)
{
    int i = 0;
    for (int iThisSound = iListType == SOUNDLISTTYPE_FREE ? self->m_iFreeSound : self->m_iActiveSound; iThisSound != SOUNDLIST_EMPTY; iThisSound = self->m_SoundPool[iThisSound].m_iNext) i++;
    return i;
}

/* 150700: CSoundEnt_Think (at interval, the entire active sound list is checked for sounds that have ExpireTimes less than or equal to the current world
 * time, and these sounds are deallocated) */
void CSoundEnt_Think(CSoundEnt *self)
{
    int iPreviousSound = SOUNDLIST_EMPTY, iSound = self->m_iActiveSound;
    self->pev->nextthink = gpGlobals->time + 0.3;   /* how often to check the sound list */
    while (iSound != SOUNDLIST_EMPTY) {
        const CSound *pSound = &self->m_SoundPool[iSound];
        int iNext = pSound->m_iNext;
        /* move this sound back into the free list */
        if (pSound->m_flExpireTime <= gpGlobals->time && pSound->m_flExpireTime != SOUND_NEVER_EXPIRE) CSoundEnt_FreeSound(iSound, iPreviousSound);
        else iPreviousSound = iSound;
        iSound = iNext;
    }
    if (self->m_fShowReport) {
        int active = ISoundsInList(self, SOUNDLISTTYPE_ACTIVE);
        g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "Soundlist: %d / %d  (%d)\n", active, ISoundsInList(self, SOUNDLISTTYPE_FREE), active - self->m_cLastActiveSounds);
        self->m_cLastActiveSounds = active;
    }
}

/* 150840: CSoundEnt_FreeSound (clears the passed active sound and moves it to the top of the free list.  TAKE CARE to only call this function for sounds in
 * the Active list!!) */
void CSoundEnt_FreeSound(int iSound, int iPrevious)
{
    if (!pSoundEnt) return;   /* no sound ent! */
    /* iSound is not the head of the active list, so must fix the index for the Previous sound */
    if (iPrevious != SOUNDLIST_EMPTY) pSoundEnt->m_SoundPool[iPrevious].m_iNext = pSoundEnt->m_SoundPool[iSound].m_iNext;
    else pSoundEnt->m_iActiveSound = pSoundEnt->m_SoundPool[iSound].m_iNext;   /* the sound we're freeing IS the head of the active list */
    /* make iSound the head of the Free list */
    pSoundEnt->m_SoundPool[iSound].m_iNext = pSoundEnt->m_iFreeSound;
    pSoundEnt->m_iFreeSound = iSound;
}

/* 1508A0: CSoundEnt_IAllocSound (moves a sound from the Free list to the Active list and returns its index) */
int CSoundEnt_IAllocSound(CSoundEnt *self)
{
    int iNewSound = self->m_iFreeSound;
    if (iNewSound == SOUNDLIST_EMPTY) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Free Sound List is full!\n");
        return SOUNDLIST_EMPTY;
    }
    self->m_iFreeSound = self->m_SoundPool[iNewSound].m_iNext;
    self->m_SoundPool[iNewSound].m_iNext = self->m_iActiveSound;
    self->m_iActiveSound = iNewSound;
    return iNewSound;
}

/* 1508F0: CSoundEnt_InsertSound (allocates a free sound and fills it with sound info) */
void CSoundEnt_InsertSound(int iType, const float *vecOrigin, int iVolume, float flDuration)
{
    if (!pSoundEnt) return;   /* no sound ent! */
    int iThisSound = CSoundEnt_IAllocSound(pSoundEnt);
    if (iThisSound == SOUNDLIST_EMPTY) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Could not AllocSound() for InsertSound() (DLL)\n");
        return;
    }
    CSound *sound = &pSoundEnt->m_SoundPool[iThisSound];
    SetVec(sound->m_vecOrigin, vecOrigin);
    sound->m_iType = iType;
    sound->m_iVolume = iVolume;
    sound->m_flExpireTime = (xreal)gpGlobals->time + flDuration;
}

/* 150960: CSoundEnt_Initialize (clears all sounds and moves them into the free sound list) */
void CSoundEnt_Initialize(CSoundEnt *self)
{
    int i;
    self->m_iFreeSound = 0;
    self->m_iActiveSound = SOUNDLIST_EMPTY;
    for (i = 0; i < MAX_WORLD_SOUNDS; i++) {   /* clear all sounds, and link them into the free sound list */
        CSound *sound = &self->m_SoundPool[i];
        SetVec(sound->m_vecOrigin, g_vecZero);
        sound->m_iType = 0;
        sound->m_iVolume = 0;
        sound->m_flExpireTime = 0;
        sound->m_iNextAudible = 0;
        sound->m_iNext = i + 1;
    }
    self->m_SoundPool[i - 1].m_iNext = SOUNDLIST_EMPTY;   /* terminate the list here */
    /* now reserve enough sounds for each client */
    for (i = 0; i < gpGlobals->maxClients; i++) {
        int iSound = CSoundEnt_IAllocSound(pSoundEnt);
        if (iSound == SOUNDLIST_EMPTY) {
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Could not AllocSound() for Client Reserve! (DLL)\n");
            return;
        }
        pSoundEnt->m_SoundPool[iSound].m_flExpireTime = SOUND_NEVER_EXPIRE;
    }
    self->m_fShowReport = g_engfuncs.pfnCVarGetFloat("displaysoundlist") == 1;
}

/* 150AA0: CSoundEnt_SoundPointerForIndex (returns a pointer to the instance of CSound at the index's position in the sound pool) */
CSound *CSoundEnt_SoundPointerForIndex(int iIndex)
{
    if (!pSoundEnt) return NULL;
    if (iIndex > MAX_WORLD_SOUNDS - 1) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "SoundPointerForIndex() - Index too large!\n");
        return NULL;
    }
    if (iIndex < 0) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "SoundPointerForIndex() - Index < 0!\n");
        return NULL;
    }
    return &pSoundEnt->m_SoundPool[iIndex];
}

/* 150AF0: GetClassPtr_CSoundEnt */
CSoundEnt *GetClassPtr_CSoundEnt(entvars_t *pev) { return GetClassPtr(pev, 0x8A4, CSoundEnt_vtbl); }
