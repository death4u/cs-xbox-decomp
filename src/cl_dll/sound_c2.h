#ifndef SOUND_C2_H
#define SOUND_C2_H
/* sound_c2.h - the engine's sound layer (GoldSrc snd_dma.c, vox.c) on top of the Xbox audio engine (XACT) */
#include "cbase_c2.h"
#include "cvar_c2.h"
#include "cl_entity_c2.h"
enum { MAX_SFX_NAME = 64, MAX_SFX = 512, SND_STOP = 0x20 };
enum { CHAN_AUTO, CHAN_WEAPON, CHAN_VOICE, CHAN_ITEM, CHAN_BODY, CHAN_STREAM };
enum { MAX_DYNAMIC_CHANNELS = 8, NUM_AMBIENTS = 4 };
typedef struct { void *data; } cache_user_t;
typedef struct { char name[MAX_SFX_NAME]; cache_user_t cache; int servercount; } sfx_t;
typedef struct { int length, loopstart, speed, width, stereo; } sfxcache_t;
typedef struct channel_s {
    sfx_t *sfx;             /* the C code of the Xbox version also keeps a plain sound name here */
    int leftvol, rightvol;  /* 0-255 */
    int end, pos, looping;
    int entnum, entchannel;
    vec3_t origin;
    float dist_mult;
    int master_vol;         /* 0-255 */
    int isentence, iword;   /* index into rgrgvoxword, -1: not a sentence */
    int pitch;
} channel_t;
/* one word of a sentence with its parameters: "word(v50 p90 s0 e80 t0)" */
enum { CBSENTENCENAME_MAX = 64, CVOXWORDMAX = 32, CVOXSENTENCES = 16, CVOXFILESENTENCEMAX = 1536 };
typedef struct {
    int volume, pitch, start, end;      /* percent; pitch -1: not given */
    int cbtrim, fKeepCached, samplefrac, timecompress;
    sfx_t *sfx;
} voxword_t;
_Static_assert(sizeof(voxword_t) == 36 && sizeof(channel_t) == 64 && sizeof(sfx_t) == 0x48, "sound structures");
GLOBAL(int, sound_started);                  /* 5526B4 */
GLOBAL(cvar_t, nosound);                     /* 37B0F4 */
GLOBAL(cvar_t, sys_timescale);               /* 377CF4 */
GLOBAL(sfx_t *, known_sfx);                  /* 5DD740 */
GLOBAL(int, num_sfx);                        /* 5DD744 */
GLOBAL(int, cl_servercount);                 /* 74A058 */
GLOBAL(channel_t, channels[]);               /* 5DD760 */
GLOBAL(float, sound_nominal_clip_dist);      /* 37B0F0, 1000 */
GLOBAL(int *, shm);                          /* 5526B0: the old DMA description */
enum { SHM_SPEED = 8 };
sfx_t *S_FindName(const char *name, int *pfInCache);
sfxcache_t *VOX_LoadSound(const char *sentence, channel_t *channel, int positional);
char *VOX_LookupString(const char *name, int *sentenceIndex);
void VOX_MakeSingleWordSentence(channel_t *channel, int pitch);
void VOX_Shutdown(void);
void SND_InitMouth(int entnum, int entchannel);
/* AudioEngine front functions (0C5xxx) */
void *Cache_Check(cache_user_t *c);
void Cache_Free(cache_user_t *c);
void S_Play3D(const char *name, const float *origin, float volume);
void S_Play2D(const char *name, int isMusic);
void S_StopByName(const char *name);
sfxcache_t *S_StartChannel(const channel_t *channel, const char *name);
void Q_memset(void *dest, int value, int count);
void Q_memcpy(void *dest, const void *src, int count);
int Q_atoi(const char *string);
void Con_Printf(const char *format, ...);
void Sys_Error(const char *format, ...);
long RandomLong(long low, long high);
static inline void VectorCopy(const float *a_, float *b_) { /* Vita: may point into packed Xbox structs */ typedef float __attribute__((aligned(1))) vcf_u; const vcf_u *a = a_; vcf_u *b = b_; b[0] = a[0]; b[1] = a[1]; b[2] = a[2]; }
/* Quake's Q_strncpy: no padding with zeros; the caller terminates a full buffer */
static inline void Q_strncpy_(char *dest, const char *src, int count)
{
    while (*src && count-- > 0) *dest++ = *src++;
    if (count > 0) *dest = 0;
}
static inline int Q_strcasecmp_(const char *s1, const char *s2)
{
    int n = 99999, c1, c2;
    do {
        c1 = *(const signed char *)s1++;
        c2 = *(const signed char *)s2++;
        n--;
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z') c1 -= 'a' - 'A';
            if (c2 >= 'a' && c2 <= 'z') c2 -= 'a' - 'A';
            if (c1 != c2) return -1;
        }
    } while (c1 && n);
    return 0;
}
#endif
