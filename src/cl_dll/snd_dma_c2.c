/* snd_dma_c2.c - S_*: the start of sounds (decompiled from default.xbe; GoldSrc snd_dma.c).  On the Xbox XACT mixes and plays: what is
 * left here is the list of known sounds and the sentences of the VOX system.  VOX_LoadSound always returns 0, so the channel code
 * behind it is a remnant of the PC version. */
#include "sound_c2.h"

/* 100CF0: S_FindName */
sfx_t *S_FindName(const char *name, int *pfInCache)
{
    sfx_t *sfx = NULL;
    int i;
    if (!name) Sys_Error("S_FindName: NULL\n");
    if (strlen_(name) >= MAX_SFX_NAME) Sys_Error("Sound name too long: %s", name);
    for (i = 0; i < num_sfx; i++) {
        if (Q_strcasecmp_(known_sfx[i].name, name) == 0) {
            if (pfInCache) *pfInCache = Cache_Check(&known_sfx[i].cache) != NULL;
            if (known_sfx[i].servercount > 0) known_sfx[i].servercount = cl_servercount;
            return &known_sfx[i];
        }
        /* a slot of an earlier level can be used again */
        if (!sfx && known_sfx[i].servercount > 0 && known_sfx[i].servercount != cl_servercount) sfx = &known_sfx[i];
    }
    if (!sfx) {
        if (num_sfx == MAX_SFX) Sys_Error("S_FindName: out of sfx_t");
        sfx = &known_sfx[i];
        num_sfx++;
    } else if (Cache_Check(&sfx->cache)) Cache_Free(&sfx->cache);
    Q_strncpy_(sfx->name, name, MAX_SFX_NAME - 1);
    sfx->name[MAX_SFX_NAME - 1] = 0;
    if (pfInCache) *pfInCache = FALSE;
    sfx->servercount = cl_servercount;
    return sfx;
}

/* 100EE0: S_PrecacheSound */
sfx_t *S_PrecacheSound(const char *name)
{
    if (!sound_started || nosound.value != 0) return NULL;
    return S_FindName(name, NULL);
}

/* 1013A0: SND_InitMouth */
void SND_InitMouth(int entnum, int entchannel)
{
    if ((entchannel == CHAN_VOICE || entchannel == CHAN_STREAM) && entnum > 0 && entnum < cl_max_edicts) {
        cl_entity_t *entity = &cl_entities[entnum];
        entity->mouth.mouthopen = 0;
        entity->mouth.sndavg = 0;
        entity->mouth.sndcount = 0;
    }
}

/* 100F10: S_StartDynamicSound */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional)
{
    channel_t channel;
    int fsentence = FALSE, vol, i;
    sfxcache_t *started;
    if (!sound_started || !name || nosound.value != 0) return;
    if (name[0] == '*') entchannel = CHAN_STREAM;
    if (entchannel == CHAN_STREAM && pitch != 100) pitch = 100;
    vol = (int)(volume * 255);
    if (vol > 255) vol = 255;
    if (pitch == 0) pitch = 100;
    pitch = (int)((sys_timescale.value + 1.0f) * pitch * 0.5f);
    if (name[0] == '!') fsentence = TRUE;
    Q_memset(&channel, 0, sizeof(channel));
    VectorCopy(origin, channel.origin);
    channel.dist_mult = attenuation / sound_nominal_clip_dist;
    channel.master_vol = vol;
    channel.entnum = entnum;
    channel.entchannel = entchannel;
    channel.pitch = pitch;
    channel.isentence = -1;
    channel.leftvol = channel.rightvol = vol;
    if (vol == 0 && entchannel != CHAN_STREAM) {
        Con_Printf("S_StartDynamicSound - Discarding sound %s\n", name);
        return;
    }
    if (fsentence) {
        char sentence[CBSENTENCENAME_MAX];
        Q_strncpy_(sentence, name + 1, CBSENTENCENAME_MAX - 1);
        sentence[CBSENTENCENAME_MAX - 1] = 0;
        started = VOX_LoadSound(sentence, &channel, positional);
    } else {
        started = S_StartChannel(&channel, name);
        channel.sfx = (sfx_t *)name;
    }
    if (!started) return;
    channel.pos = 0;
    if (!fsentence && pitch != 100) VOX_MakeSingleWordSentence(&channel, pitch);
    SND_InitMouth(entnum, entchannel);
    /* two of the same sound in one frame: the PC version delays one of them by up to a tenth of a second */
    for (i = NUM_AMBIENTS; i < NUM_AMBIENTS + MAX_DYNAMIC_CHANNELS; i++) {
        if (&channels[i] != &channel && channels[i].sfx == (const void *)name && channels[i].pos == 0) {
            RandomLong(0, (int)(shm[SHM_SPEED] * 0.1));
            return;
        }
    }
}

/* 1011C0: S_StartStaticSound */
void S_StartStaticSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int flags, int pitch)
{
    char sentence[CBSENTENCENAME_MAX];
    sfxcache_t *data;
    int vol;
    if (!name) return;
    if (name[0] == '*') entchannel = CHAN_STREAM;
    if (entchannel == CHAN_STREAM && pitch != 100) pitch = 100;
    vol = (int)(volume * 255);
    if (vol > 255) vol = 255;
    if (flags & SND_STOP) {
        S_StopByName(name);
        return;
    }
    if (pitch == 0) pitch = 100;
    pitch = (int)((sys_timescale.value + 1.0f) * pitch * 0.5f);
    if (name[0] != '!') {
        VectorCopy(origin, channels[0].origin);
        S_Play3D(name, channels[0].origin, channels[0].master_vol);
        channels[0].isentence = -1;
        channels[0].sfx = NULL;
        return;
    }
    Q_strncpy_(sentence, name + 1, CBSENTENCENAME_MAX - 1);
    sentence[CBSENTENCENAME_MAX - 1] = 0;
    data = VOX_LoadSound(sentence, &channels[0], TRUE);
    if (!data) {
        channels[0].sfx = NULL;
        return;
    }
    VectorCopy(origin, channels[0].origin);
    channels[0].pos = 0;
    channels[0].dist_mult = attenuation / sound_nominal_clip_dist;
    channels[0].end = data->length;
    channels[0].master_vol = vol;
    channels[0].pitch = pitch;
    channels[0].entnum = entnum;
    channels[0].entchannel = entchannel;
}
