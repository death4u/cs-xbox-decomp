#ifndef VOICE_C2_H
#define VOICE_C2_H
/* voice_c2.h - voice chat of the engine (GoldSrc voice.cpp) */
#include "sound_c2.h"
enum { VOICE_NUM_CHANNELS = 5, VOICE_OUTPUT_SAMPLE_RATE = 11025, AUTOGAIN_BLOCK = 128, MAX_WAVEFILEDATA_LEN = 1024 * 1024 };
enum { VOICE_CHANNEL_ERROR = -1, VOICE_CHANNEL_IN_TWEAK_MODE = -2, TWEAKMODE_CHANNELINDEX = -100, TWEAKMODE_ENTITYINDEX = -500 };
enum { CHAN_NETWORKVOICE_BASE = 7 };
typedef struct { int m_nCount, m_nRead, m_nWrite, m_nSize; char m_Data[22060]; } CCircularBuffer;
typedef struct {
    int m_BlockSize;                /* samples between two gain changes */
    float m_MaxGain, m_AvgToMaxVal; /* 0: use the average, 1: use the maximum */
    int m_CurBlockOffset, m_CurTotal, m_CurMax;
    float m_Scale, m_CurrentGain, m_NextGain;
    int m_FixedCurrentGain, m_GainMultiplier;     /* 7 bit fixed point */
} CAutoGain;
typedef struct {
    int m_iEntity;                  /* -1: free */
    CCircularBuffer m_Buffer;       /* 11025 Hz */
    double m_LastFraction;
    short m_LastSample;
    byte m_bStarved;
    float m_TimePad;                /* wait before the sound starts */
    IVoiceCodec *m_pVoiceCodec;
    CAutoGain m_AutoGain;
    int m_x5680[2];
} CVoiceChannel;
_Static_assert(sizeof(CVoiceChannel) == 0x5688 && __builtin_offsetof(CVoiceChannel, m_LastFraction) == 0x5640, "CVoiceChannel");
typedef struct { unsigned short wFormatTag, nChannels; unsigned nSamplesPerSec, nAvgBytesPerSec; unsigned short nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX;
GLOBAL(CVoiceChannel, g_VoiceChannels[VOICE_NUM_CHANNELS]);      /* 3855B8 */
GLOBAL(WAVEFORMATEX, g_VoiceSampleFormat);   /* 37B130: 8000 Hz, 16 bit, mono */
GLOBAL(IVoiceRecord *, g_pVoiceRecord);      /* 5526E8 */
GLOBAL(IVoiceCodec *, g_pEncodeCodec);       /* 5526EC */
GLOBAL(IMixerControls *, g_pMixerControls);  /* 5526BC */
GLOBAL(byte, g_bInTweakMode);                /* 5526B8 */
GLOBAL(byte, g_bVoiceInitialized);           /* 5526B9 */
GLOBAL(double, g_UpsampleTime);              /* 5526D8: the voice_profile counters, seconds */
GLOBAL(double, g_GainTime);                  /* 5526D0 */
GLOBAL(double, g_DecompressTime);            /* 5526C8 */
GLOBAL(double, g_CompressTime);              /* 5526C0 */
GLOBAL(int, g_bLocalPlayerTalkingAck);       /* 5526E0 */
GLOBAL(float, g_LocalPlayerTalkingTimeout);  /* 5526E4 */
GLOBAL(int, g_bVoiceRecording);              /* 5526F0 */
GLOBAL(char *, g_pUncompressedFileData);     /* 5526F4: debug copies of the sound as wave files */
GLOBAL(int, g_nUncompressedDataBytes);       /* 5526F8 */
GLOBAL(const char *, g_pUncompressedDataFilename);   /* 5526FC */
GLOBAL(char *, g_pDecompressedFileData);     /* 552700 */
GLOBAL(int, g_nDecompressedDataBytes);       /* 552704 */
GLOBAL(const char *, g_pDecompressedDataFilename);   /* 552708 */
GLOBAL(char *, g_pMicInputFileData);         /* 55270C: a wave file instead of the microphone */
GLOBAL(int, g_nMicInputFileBytes);           /* 552710 */
GLOBAL(int, g_CurMicInputFileByte);          /* 552714 */
GLOBAL(double, g_MicStartTime);              /* 527280 */
GLOBAL(int, g_nVoiceFadeSamples);            /* 37B220 */
GLOBAL(float, g_VoiceFadeMul);               /* 37B224 */
GLOBAL(float, g_SND_VoiceOverdrive);         /* 55271C: factor for the volume of the other sounds */
GLOBAL(float, g_VoiceOverdriveDuration);     /* 552720 */
GLOBAL(byte, g_bVoiceOverdriveOn);           /* 552724 */
GLOBAL(cvar_t, voice_enable);                /* 37B1F8 */
GLOBAL(cvar_t, voice_loopback);              /* 37B194 */
GLOBAL(cvar_t, voice_maxgain);               /* 37B16C */
GLOBAL(cvar_t, voice_avggain);               /* 37B158 */
GLOBAL(cvar_t, voice_scale);                 /* 37B180 */
GLOBAL(cvar_t, voice_fadeouttime);           /* 37B1A8 */
GLOBAL(cvar_t, voice_profile);               /* 37B1BC */
GLOBAL(cvar_t, voice_showchannels);          /* 37B1D0 */
GLOBAL(cvar_t, voice_showincoming);          /* 37B1E4 */
GLOBAL(cvar_t, voice_dsound);                /* 37B144 */
GLOBAL(cvar_t, voice_forcemicrecord);        /* 37B20C */
GLOBAL(cvar_t, voice_overdrive);             /* 37B250 */
GLOBAL(cvar_t, voice_overdrivefadetime);     /* 37B264 */
typedef void (*pfnHudVoiceStatus_t)(int entindex, int bTalking);
GLOBAL(pfnHudVoiceStatus_t, g_pfnHudVoiceStatus);      /* 7D6D34: the client DLL's HUD_VoiceStatus */
GLOBAL(IFileSystem *, g_pFullFileSystem);    /* 438C28 */
GLOBAL(int, cl_viewentity);                  /* 778A64 */
extern vec3_t vec3_origin;
void CAutoGain_Reset(CAutoGain *self, int blockSize, float maxGain, float avgToMaxVal, float scale);
void CAutoGain_ProcessSamples(CAutoGain *self, short *pSamples, int nSamples);
void CVoiceChannel_Init(CVoiceChannel *self, int nEntity);
void CCircularBuffer_Write(CCircularBuffer *self, const void *pData, int nBytes);
int Voice_RecordStart(const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile);
int Voice_RecordStop(void);
int Voice_GetCompressedData(char *pchDest, int nCount, int bFinal);
int Voice_AddIncomingData(int nChannel, const char *pchData, int nCount);
int Voice_AssignChannel(int nEntity);
void Voice_EndAllChannels(void);
double UpsampleIntoBuffer(const short *pSrc, int nSrcSamples, CCircularBuffer *pBuffer, double startFraction, double rate);
void VoiceSE_Idle(float frametime);
void VoiceSE_StartChannel(int iChannel);
byte ReadWaveFile(const char *pFilename, char **pData, int *nDataBytes, int *wBitsPerSample, int *nChannels, int *nSamplesPerSec);
byte WriteWaveFile(const char *pFilename, const void *pData, int nBytes, int wBitsPerSample, int nChannels, int nSamplesPerSec);
double Sys_FloatTime(void);
double floor(double);
void Cvar_RegisterVariable(cvar_t *variable);
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional);
static inline void ClientDLL_VoiceStatus(int entindex, int bTalking) { if (g_pfnHudVoiceStatus) g_pfnHudVoiceStatus(entindex, bTalking); }
static inline int minimum(int a, int b) { return a < b ? a : b; }
#endif
