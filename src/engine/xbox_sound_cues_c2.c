/* xbox_sound_cues_c2.c - playing sounds by their name in the engine ("weapons/ak47-1.wav") through the sound banks of the Xbox audio engine
 * (XACT); in the banks they are called "weapons\ak47-1" */
#include "../ui/ingame_c2.h"
typedef struct { vec3_t origin; vec3_t up; vec3_t front; } Listener;
typedef struct { char m_x0[0x10]; void *xactBank; } SoundBank;
struct SoundSystem_s {
    char m_x0[8];
    UIStopwatch ringTime;                       /* 08: since the last explosion or flash bang */
    float ringVolume;                           /* 28 */
    char m_x2C[8];
    struct { int allocator; SoundBank **begin, **end, **capacity; } banks;      /* 34 */
    char m_x44[4];
    void *ringCue;                              /* 48: "tinnitus-ring", while it plays */
    char m_x4C[4];
    int ringStart, ringLength;                  /* 50 */
    byte ringRestart;                           /* 58 */
    char m_x59[0x2F4 - 0x59];
    byte listenerMoved, listenerTurned;         /* 2F4 */
    Listener listener;                          /* 2F8 */
};
_Static_assert(__builtin_offsetof(SoundSystem, banks) == 0x34 && __builtin_offsetof(SoundSystem, listener) == 0x2F8, "SoundSystem");
/* XACT and the parts of the game linked with it (0x103800-0x107900): external */
int XACTSoundBank_GetSoundCueIndexFromFriendlyName(void *bank, const char *name, int *index);
void SoundSystem_StartRinging(SoundSystem *self);
int SoundSystem_PlayCue(int index, SoundSystem *self, void *bank, int flags, byte isMusic);
int SoundSystem_PlayCue3D(const float *origin, SoundSystem *self, int index, void *bank, float volume, int *result);
int SoundSystem_StopCue(SoundSystem *self, int index, void *bank);

/* 0C59A0: S_SetListener */
void S_SetListener(const float *up, const float *origin, const float *front)
{
    Listener *listener = &g_SoundSystem->listener;
    /* the coordinates of DirectSound are left-handed */
    g_SoundSystem->listenerTurned = TRUE;
    listener->up[0] = up[0];
    listener->up[1] = up[1];
    listener->up[2] = up[2];
    listener->front[0] = front[0];
    listener->front[1] = front[1];
    listener->front[2] = -front[2];
    g_SoundSystem->listenerMoved = TRUE;
    listener->origin[0] = origin[0];
    listener->origin[1] = origin[1];
    listener->origin[2] = origin[2];
}

static int StartsWith(const char *text, const char *start) { while (*start && *text == *start) text++, start++; return !*start; }
static unsigned BankCount(void) { return g_SoundSystem->banks.begin ? g_SoundSystem->banks.end - g_SoundSystem->banks.begin : 0; }
/* name in the engine -> name in the banks: no extension, backslashes */
static void GetCueName(char *cue, const char *name)
{
    char *p;
    strcpy_(cue, name);
    p = strrchr(cue, '.');
    if (p) *p = 0;
    for (p = cue; *p; p++) if (*p == '/') *p = '\\';
}

/* 0C5A00: S_Play2D - in every bank that has it */
void S_Play2D(const char *name, int isMusic)
{
    char cue[256];
    unsigned i;
    int index;
    if (!name || !BankCount()) return;
    GetCueName(cue, name);
    for (i = 0; i < BankCount(); i++)
        if (XACTSoundBank_GetSoundCueIndexFromFriendlyName(g_SoundSystem->banks.begin[i]->xactBank, cue, &index) >= 0)
            SoundSystem_PlayCue(index, g_SoundSystem, g_SoundSystem->banks.begin[i]->xactBank, 0, isMusic != 0);
}

/* 0C5B30: S_Play3D - an explosion ("weapons/debris1.wav") or a flash bang close by makes the ears ring */
void S_Play3D(const char *name, const float *origin, float volume)
{
    enum { RING_DISTANCE = 2000 };
    char cue[260];
    unsigned i;
    int index;
    xreal exact;
    float distance;
    xreal dx, dy, dz;
    if (!name) return;
    dx = origin[0] - (xreal)g_SoundSystem->listener.origin[0];
    dy = origin[1] - (xreal)g_SoundSystem->listener.origin[1];
    dz = origin[2] - (xreal)g_SoundSystem->listener.origin[2];
    distance = exact = __builtin_sqrtl(dx * dx + dy * dy + dz * dz);
    if (exact < RING_DISTANCE) {
        int debris = StartsWith(name + 8, "debris");
        if (debris || StartsWith(name + 8, "flash")) {
            CStopwatch_Start(&g_SoundSystem->ringTime);
            g_SoundSystem->ringVolume = debris ? (1.0f - (xreal)distance * 0.0005f) * 0.9 : 1.0f - (xreal)distance * 0.0005f;
            if (!g_SoundSystem->ringCue) {
                g_SoundSystem->ringRestart = FALSE;
                SoundSystem_StartRinging(g_SoundSystem);
            } else {
                g_SoundSystem->ringStart = g_SoundSystem->ringLength;
                g_SoundSystem->ringRestart = TRUE;
            }
        }
    }
    if (!BankCount()) return;
    GetCueName(cue, name);
    for (i = 0; i < BankCount(); i++)
        if (XACTSoundBank_GetSoundCueIndexFromFriendlyName(g_SoundSystem->banks.begin[i]->xactBank, cue, &index) >= 0) {
            SoundSystem_PlayCue3D(origin, g_SoundSystem, index, g_SoundSystem->banks.begin[i]->xactBank, volume, &index);
            return;
        }
}

/* 0C5D50: S_StopByName */
void S_StopByName(const char *name)
{
    char cue[260];
    unsigned i;
    int index;
    if (!name || !BankCount()) return;
    GetCueName(cue, name);
    for (i = 0; i < BankCount(); i++)
        if (XACTSoundBank_GetSoundCueIndexFromFriendlyName(g_SoundSystem->banks.begin[i]->xactBank, cue, &index) >= 0) {
            SoundSystem_StopCue(g_SoundSystem, index, g_SoundSystem->banks.begin[i]->xactBank);
            return;
        }
}
