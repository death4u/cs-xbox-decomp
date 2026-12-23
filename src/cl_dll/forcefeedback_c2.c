/* forcefeedback_c2.c - Xbox: the rumble motors of the controller.  An effect is a list of motor speeds (in percent) by time for each of
 * the two motors, read from xbox_cs_ForceFeedbackEffects.dat; up to eight effects run at a time and add up. */
#include "voice_c2.h"
#include "gamepad_c2.h"
#define ERROR_IO_PENDING 997
#pragma pack(push, 2)
typedef struct {
    struct { unsigned dwStatus; void *hEvent; byte Reserved[58]; } Header;
    unsigned short wLeftMotorSpeed, wRightMotorSpeed;        /* 42 */
} XINPUT_FEEDBACK;
#pragma pack(pop)
_Static_assert(__builtin_offsetof(XINPUT_FEEDBACK, wLeftMotorSpeed) == 0x42, "XINPUT_FEEDBACK");
GLOBAL(XINPUT_FEEDBACK, g_Feedback);         /* 545A70: the speeds of the motors of the active controller */
GLOBAL(XINPUT_FEEDBACK, g_FeedbackOff);      /* 545AB8: for the others */
GLOBAL(ForceFeedbackSystem *, g_pForceFeedback);     /* 552C70 */
GLOBAL(ProfileOptions, g_ProfileOptions);
GLOBAL(char, com_token[]);
GLOBAL(void *, ForceFeedbackPlayback_vtbl[]); GLOBAL(void *, ForceFeedbackLibrary_vtbl[]); GLOBAL(void *, ForceFeedbackPlayer_vtbl[]); GLOBAL(void *, ForceFeedbackSystem_vtbl[]);
unsigned XInputSetState(void *hDevice, XINPUT_FEEDBACK *pFeedback);
unsigned GetTickCount(void);
long atol(const char *);
char *COM_Parse(char *data);
void ForceFeedbackLibrary_Destruct(ForceFeedbackLibrary *self);
void ForceFeedbackPlayer_StopAll(ForceFeedbackPlayer *self);
void ForceFeedbackSystem_Destruct(ForceFeedbackSystem *self);
void ForceFeedbackSystem_LoadEffects(ForceFeedbackSystem *self, const char *filename);
unsigned short ForceFeedbackPlayback_GetSpeed(ForceFeedbackPlayback *self, ForceFeedbackStep *step, ForceFeedbackStep *next, int time);

static inline void ForceFeedback_FreeSteps(ForceFeedbackStep *step)
{
    while (step) {
        ForceFeedbackStep *next = step->next;
        free(step);
        step = next;
    }
}

/* 1A7570: ForceFeedbackEffect_Delete */
void ForceFeedbackEffect_Delete(ForceFeedbackEffect *effect)
{
    ForceFeedback_FreeSteps(effect->left);
    ForceFeedback_FreeSteps(effect->right);
    free(effect);
}

/* 1A75B0: UTIL_LoadFile - a whole file with a 0 behind it, in memory of malloc */
char *UTIL_LoadFile(const char *filename, int *length)
{
    char *data;
    void *file = V_IFileSystem_Open(g_pFullFileSystem, filename, "rb", NULL);
    int read;
    if (!file) return NULL;
    *length = V_IFileSystem_Size(g_pFullFileSystem, file);
    data = malloc(*length + 1);
    if (!data) return NULL;
    read = V_IFileSystem_Read(g_pFullFileSystem, data, *length, file);
    if (read != *length) *length = read;
    data[read] = 0;
    V_IFileSystem_Close(g_pFullFileSystem, file);
    return data;
}

/* 1A7620: ForceFeedbackPlayback_ScalarDeletingDtor */
void *ForceFeedbackPlayback_ScalarDeletingDtor(ForceFeedbackPlayback *self, int flags)
{
    self->vtbl = ForceFeedbackPlayback_vtbl;
    if (self->m_pEffect) self->m_pEffect = NULL;     /* it belongs to the library */
    if (flags & 1) free(self);
    return self;
}

/* 1A7650: ForceFeedbackPlayback_GetLeftSpeed - dt ms later */
unsigned short ForceFeedbackPlayback_GetLeftSpeed(ForceFeedbackPlayback *self, int dt)
{
    int time = self->m_iTime + dt;
    ForceFeedbackStep *next;
    while ((next = self->m_pLeft ? self->m_pLeft->next : self->m_pEffect->left) && !(time < next->time))
        self->m_pLeft = next;
    return ForceFeedbackPlayback_GetSpeed(self, self->m_pLeft, next, time);
}

/* 1A76A0: ForceFeedbackPlayback_GetRightSpeed */
unsigned short ForceFeedbackPlayback_GetRightSpeed(ForceFeedbackPlayback *self, int dt)
{
    int time = self->m_iTime + dt;
    ForceFeedbackStep *next;
    while ((next = self->m_pRight ? self->m_pRight->next : self->m_pEffect->right) && !(time < next->time))
        self->m_pRight = next;
    return ForceFeedbackPlayback_GetSpeed(self, self->m_pRight, next, time);
}

/* 1A76F0: ForceFeedbackPlayback_GetSpeed - percent to 0..65535, on the way to the next step if that one is a ramp */
unsigned short ForceFeedbackPlayback_GetSpeed(ForceFeedbackPlayback *self, ForceFeedbackStep *step, ForceFeedbackStep *next, int time)
{
    unsigned short speed;
    xreal scaled;
    if (!step) return 0;
    if (!next || !next->ramp)
        speed = step->speed * 655;
    else {
        xreal percent = ((xreal)next->speed - step->speed) / ((xreal)next->time - step->time) * ((xreal)time - step->time) + step->speed;
        if (percent < 0) percent = 0;
        if (percent > 100) percent = 100;
        speed = (int)(percent * 655.35f);
    }
    scaled = (xreal)speed * self->m_flMultiplier;
    if (scaled > 65535) scaled = 65535;
    else if (scaled < 0) scaled = 0;
    return (int)scaled;
}

/* 1A77D0: ForceFeedbackLibrary_ScalarDeletingDtor */
void *ForceFeedbackLibrary_ScalarDeletingDtor(ForceFeedbackLibrary *self, int flags)
{
    ForceFeedbackLibrary_Destruct(self);
    if (flags & 1 && self) free(self);
    return self;
}

/* 1A7800: ForceFeedbackLibrary_Destruct */
void ForceFeedbackLibrary_Destruct(ForceFeedbackLibrary *self)
{
    int i;
    self->vtbl = ForceFeedbackLibrary_vtbl;
    for (i = 0; i < 4; i++)
        if (self->m_pEffects[i]) {
            ForceFeedback_FreeSteps(self->m_pEffects[i]->left);
            ForceFeedback_FreeSteps(self->m_pEffects[i]->right);
            free(self->m_pEffects[i]);
            self->m_pEffects[i] = NULL;
        }
}

/* 1A7870: ForceFeedbackPlayer_ScalarDeletingDtor */
void *ForceFeedbackPlayer_ScalarDeletingDtor(ForceFeedbackPlayer *self, int flags)
{
    self->vtbl = ForceFeedbackPlayer_vtbl;
    ForceFeedbackPlayer_StopAll(self);
    if (flags & 1) free(self);
    return self;
}

/* 1A78A0: ForceFeedbackPlayer_Destruct */
void ForceFeedbackPlayer_Destruct(ForceFeedbackPlayer *self)
{
    self->vtbl = ForceFeedbackPlayer_vtbl;
    ForceFeedbackPlayer_StopAll(self);
}

/* 1A78B0: ForceFeedbackPlayer_StopAll */
void ForceFeedbackPlayer_StopAll(ForceFeedbackPlayer *self)
{
    int i;
    for (i = 0; i < 8; i++)
        if (self->m_pPlaybacks[i]) {
            V_ForceFeedbackPlayback_ScalarDeletingDtor(self->m_pPlaybacks[i], 1);
            self->m_pPlaybacks[i] = NULL;
        }
}

/* 1A78E0: ForceFeedbackPlayer_Add - in place of the weakest one if there are eight */
void ForceFeedbackPlayer_Add(ForceFeedbackPlayer *self, ForceFeedbackPlayback *playback)
{
    int i, weakest = 0;
    float multiplier;
    for (i = 0; i < 8; i++)
        if (!self->m_pPlaybacks[i]) {
            self->m_pPlaybacks[i] = playback;
            return;
        }
    multiplier = self->m_pPlaybacks[0]->m_flMultiplier;
    for (i = 1; i < 8; i++)
        if (multiplier > self->m_pPlaybacks[i]->m_flMultiplier) {
            multiplier = self->m_pPlaybacks[i]->m_flMultiplier;
            weakest = i;
        }
    if (self->m_pPlaybacks[weakest])
        V_ForceFeedbackPlayback_ScalarDeletingDtor(self->m_pPlaybacks[weakest], 1);
    self->m_pPlaybacks[weakest] = playback;
}

/* 1A79E0: ForceFeedbackPlayer_GetLeftSpeed - the sum of all effects; they move on by dt */
unsigned short ForceFeedbackPlayer_GetLeftSpeed(ForceFeedbackPlayer *self, int dt)
{
    unsigned sum = 0;
    int i;
    for (i = 0; i < 8; i++)
        if (self->m_pPlaybacks[i]) {
            sum += ForceFeedbackPlayback_GetLeftSpeed(self->m_pPlaybacks[i], dt);
            self->m_pPlaybacks[i]->m_iTime += dt;
        }
    return sum < 65535 ? sum : 65535;
}

/* 1A7A30: ForceFeedbackPlayer_GetRightSpeed - as for the left one, and the effects move on once more */
unsigned short ForceFeedbackPlayer_GetRightSpeed(ForceFeedbackPlayer *self, int dt)
{
    unsigned sum = 0;
    int i;
    for (i = 0; i < 8; i++)
        if (self->m_pPlaybacks[i]) {
            sum += ForceFeedbackPlayback_GetRightSpeed(self->m_pPlaybacks[i], dt);
            self->m_pPlaybacks[i]->m_iTime += dt;
        }
    return sum < 65535 ? sum : 65535;
}

/* 1A7A80: ForceFeedbackPlayer_RemoveFinished */
void ForceFeedbackPlayer_RemoveFinished(ForceFeedbackPlayer *self)
{
    int i;
    for (i = 0; i < 8; i++) {
        ForceFeedbackPlayback *playback = self->m_pPlaybacks[i];
        if (!playback) continue;
        if (playback->m_pLeft ? playback->m_pLeft->next : playback->m_pEffect->left) continue;
        if (playback->m_pRight ? playback->m_pRight->next : playback->m_pEffect->right) continue;
        V_ForceFeedbackPlayback_ScalarDeletingDtor(playback, 1);
        self->m_pPlaybacks[i] = NULL;
    }
}

/* 1A7AE0: ForceFeedbackSystem_ScalarDeletingDtor */
void *ForceFeedbackSystem_ScalarDeletingDtor(ForceFeedbackSystem *self, int flags)
{
    ForceFeedbackSystem_Destruct(self);
    if (flags & 1 && self) free(self);
    return self;
}

/* 1A7B10: ForceFeedbackSystem_Destruct */
void ForceFeedbackSystem_Destruct(ForceFeedbackSystem *self)
{
    self->vtbl = ForceFeedbackSystem_vtbl;
    ForceFeedbackPlayer_StopAll(&self->m_Player);
    self->m_Player.vtbl = ForceFeedbackPlayer_vtbl;
    ForceFeedbackPlayer_StopAll(&self->m_Player);
    ForceFeedbackLibrary_Destruct(&self->m_Library);
}

/* 1A7BF0: ForceFeedbackSystem_SetMotors - only the controller in use, and only if the player likes it */
void ForceFeedbackSystem_SetMotors(ForceFeedbackSystem *self, unsigned short left, unsigned short right)
{
    int i;
    if (left == g_Feedback.wLeftMotorSpeed && right == g_Feedback.wRightMotorSpeed) return;
    g_Feedback.Header.hEvent = NULL;
    g_Feedback.wLeftMotorSpeed = left;
    g_Feedback.wRightMotorSpeed = right;
    for (i = 0; i < 4; i++)
        if (g_Gamepads[i].hDevice)
            XInputSetState(g_Gamepads[i].hDevice, i == g_iActiveGamepad && self->m_bEnabled ? &g_Feedback : &g_FeedbackOff);
}

/* 1A7B80: ForceFeedbackSystem_Think */
void ForceFeedbackSystem_Think(ForceFeedbackSystem *self)
{
    int now = GetTickCount(), dt = now - self->m_iLastTime;
    unsigned short left, right;
    if (g_Feedback.Header.dwStatus == ERROR_IO_PENDING) {
        Con_Printf("ForceFeedbackSystem::Think - skipping motor speed computation, device busy\n");
        return;
    }
    left = ForceFeedbackPlayer_GetLeftSpeed(&self->m_Player, dt);
    right = ForceFeedbackPlayer_GetRightSpeed(&self->m_Player, dt);
    ForceFeedbackSystem_SetMotors(self, left, right);
    ForceFeedbackPlayer_RemoveFinished(&self->m_Player);
    self->m_iLastTime = now;
}

static inline ForceFeedbackPlayback *ForceFeedbackPlayback_New(void)
{
    ForceFeedbackPlayback *playback = malloc(__builtin_offsetof(ForceFeedbackPlayback, _end));
    if (!playback) return NULL;
    playback->vtbl = ForceFeedbackPlayback_vtbl;
    playback->m_flMultiplier = 1;
    playback->m_iTime = 0;
    playback->m_xC = 0;
    playback->m_pEffect = NULL;
    playback->m_pLeft = playback->m_pRight = NULL;
    return playback;
}

/* 1A7C80: ForceFeedbackSystem_StartEffect */
void ForceFeedbackSystem_StartEffect(ForceFeedbackSystem *self, int type, float multiplier, int force)
{
    ForceFeedbackPlayback *playback;
    unsigned left, right;
    if (self->m_bSuspended && !(byte)force) return;
    Con_Printf("ForceFeedbackSystem::startEffect - starting effect of type %d with multiplier %f\n", type, multiplier);
    playback = ForceFeedbackPlayback_New();
    playback->m_flMultiplier = multiplier;
    playback->m_iTime = 0;
    playback->m_pEffect = self->m_Library.m_pEffects[type];
    ForceFeedbackPlayer_Add(&self->m_Player, playback);
    if (g_Feedback.Header.dwStatus == ERROR_IO_PENDING) {
        Con_Printf("ForceFeedbackSystem::startEffect - skipping start of effect, device is busy\n");
        return;
    }
    left = ForceFeedbackPlayback_GetLeftSpeed(playback, 0);
    right = ForceFeedbackPlayback_GetRightSpeed(playback, 0);
    left += g_Feedback.wLeftMotorSpeed;
    right += g_Feedback.wRightMotorSpeed;
    if (left > 65535) left = 65535;
    if (right > 65535) right = 65535;
    ForceFeedbackSystem_SetMotors(self, left, right);
}

/* keeps the steps in the order of time; the first one stays first */
static inline void ForceFeedback_InsertStep(ForceFeedbackStep **list, ForceFeedbackStep *step)
{
    ForceFeedbackStep *at = *list;
    if (!at) {
        *list = step;
        return;
    }
    while (at->next && at->next->time <= step->time)
        at = at->next;
    step->next = at->next;
    at->next = step;
}

/* 1A7D80: ForceFeedbackSystem_LoadEffects - a number, lines of "rumble"/other, percent, time, "ramp"/other; "end" */
void ForceFeedbackSystem_LoadEffects(ForceFeedbackSystem *self, const char *filename)
{
    int length;
    char *data = UTIL_LoadFile(filename, &length), *p = data;
    if (!data || !length) return;
    do {
        int type;
        ForceFeedbackEffect *effect;
        p = COM_Parse(p);
        type = atol(com_token);
        effect = malloc(sizeof(ForceFeedbackEffect));
        effect->left = effect->right = NULL;
        while ((unsigned)(p - data) < (unsigned)length) {
            ForceFeedbackStep *step;
            int isLeft, isRamp;
            byte speed;
            float time;
            p = COM_Parse(p);
            if (!stricmp(com_token, "end")) break;
            isLeft = !stricmp(com_token, "rumble");
            p = COM_Parse(p);
            speed = atol(com_token);
            p = COM_Parse(p);
            time = atof(com_token);
            p = COM_Parse(p);
            isRamp = !stricmp(com_token, "ramp");
            step = malloc(sizeof(ForceFeedbackStep));
            step->ramp = isRamp;
            step->speed = speed;
            step->time = time;
            step->next = NULL;
            ForceFeedback_InsertStep(isLeft ? &effect->left : &effect->right, step);
        }
        if (self->m_Library.m_pEffects[type]) ForceFeedbackEffect_Delete(self->m_Library.m_pEffects[type]);
        self->m_Library.m_pEffects[type] = effect;
    } while ((unsigned)(p - data) < (unsigned)length);
    free(data);
}

/* 1A7F70: ForceFeedback_Init */
void ForceFeedback_Init(void)
{
    ForceFeedbackSystem *system;
    int i;
    if (g_pForceFeedback) {
        V_ForceFeedbackSystem_ScalarDeletingDtor(g_pForceFeedback, 1);
        g_pForceFeedback = NULL;
    }
    system = malloc(sizeof(ForceFeedbackSystem));
    if (system) {
        system->vtbl = ForceFeedbackSystem_vtbl;
        system->m_Library.vtbl = ForceFeedbackLibrary_vtbl;
        for (i = 0; i < 4; i++) system->m_Library.m_pEffects[i] = NULL;
        system->m_Player.vtbl = ForceFeedbackPlayer_vtbl;
        for (i = 0; i < 8; i++) system->m_Player.m_pPlaybacks[i] = NULL;
        system->m_iLastTime = 0;
        system->m_bSuspended = FALSE;
    }
    g_pForceFeedback = system;
    if (system) {
        ForceFeedbackSystem_LoadEffects(system, "xbox_cs_ForceFeedbackEffects.dat");
        g_FeedbackOff.Header.hEvent = NULL;
        g_FeedbackOff.wLeftMotorSpeed = 0;
        g_FeedbackOff.wRightMotorSpeed = 0;
        system->m_bEnabled = g_ProfileOptions.vibration;
    }
}
