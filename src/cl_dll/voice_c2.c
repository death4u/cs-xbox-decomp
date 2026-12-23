/* voice_c2.c - Voice_*: recording, mixing and debugging of the voice chat (decompiled from default.xbe; GoldSrc voice.cpp) */
#include "voice_c2.h"
#include "xmath_c2.h"

/* 101D40: CVoiceChannel_Init */
void CVoiceChannel_Init(CVoiceChannel *self, int nEntity)
{
    self->m_iEntity = nEntity;
    self->m_Buffer.m_nCount = self->m_Buffer.m_nRead = self->m_Buffer.m_nWrite = 0;
    self->m_bStarved = FALSE;
    self->m_LastFraction = 0.999;
    self->m_LastSample = 0;
    self->m_TimePad = 0.2f;
    self->m_AutoGain.m_BlockSize = AUTOGAIN_BLOCK;
    self->m_AutoGain.m_MaxGain = voice_maxgain.value;
    self->m_AutoGain.m_AvgToMaxVal = voice_avggain.value;
    self->m_AutoGain.m_CurBlockOffset = 0;
    self->m_AutoGain.m_CurTotal = 0;
    self->m_AutoGain.m_CurMax = 0;
    self->m_AutoGain.m_Scale = voice_scale.value;
    self->m_AutoGain.m_CurrentGain = 1;
    self->m_AutoGain.m_NextGain = 1;
    self->m_AutoGain.m_FixedCurrentGain = 128;
    self->m_AutoGain.m_GainMultiplier = 0;
}

/* 101DE0: Voice_RegisterCvars */
void Voice_RegisterCvars(void)
{
    Cvar_RegisterVariable(&voice_loopback);
    Cvar_RegisterVariable(&voice_maxgain);
    Cvar_RegisterVariable(&voice_avggain);
    Cvar_RegisterVariable(&voice_scale);
    Cvar_RegisterVariable(&voice_fadeouttime);
    Cvar_RegisterVariable(&voice_profile);
    Cvar_RegisterVariable(&voice_showchannels);
    Cvar_RegisterVariable(&voice_showincoming);
    Cvar_RegisterVariable(&voice_enable);
    Cvar_RegisterVariable(&voice_dsound);
    Cvar_RegisterVariable(&voice_forcemicrecord);
    Cvar_RegisterVariable(&voice_overdrive);
    Cvar_RegisterVariable(&voice_overdrivefadetime);
}

static inline void Voice_EndChannel(CVoiceChannel *pChannel)
{
    if (pChannel->m_iEntity >= 0) ClientDLL_VoiceStatus(pChannel->m_iEntity, FALSE);
    pChannel->m_iEntity = -1;
}

/* 101E70: Voice_EndAllChannels */
void Voice_EndAllChannels(void)
{
    int i;
    for (i = 0; i < VOICE_NUM_CHANNELS; i++) Voice_EndChannel(&g_VoiceChannels[i]);
}

/* 101EB0: Voice_Deinit */
void Voice_Deinit(void)
{
    int i;
    if (!g_bVoiceInitialized) return;
    Voice_EndAllChannels();
    Voice_RecordStop();
    for (i = 0; i < VOICE_NUM_CHANNELS; i++) {
        if (g_VoiceChannels[i].m_pVoiceCodec) {
            V_IVoiceCodec_Release(g_VoiceChannels[i].m_pVoiceCodec);
            g_VoiceChannels[i].m_pVoiceCodec = NULL;
        }
    }
    if (g_pEncodeCodec) {
        V_IVoiceCodec_Release(g_pEncodeCodec);
        g_pEncodeCodec = NULL;
    }
    if (g_pVoiceRecord) {
        V_IVoiceRecord_Release(g_pVoiceRecord);
        g_pVoiceRecord = NULL;
    }
    if (g_pMixerControls) V_IMixerControls_Release(g_pMixerControls);
    g_bVoiceInitialized = FALSE;
}

/* 101F40: Voice_LocalPlayerTalkingAck - the server sent our own voice back */
void Voice_LocalPlayerTalkingAck(void)
{
    if (!g_bLocalPlayerTalkingAck) ClientDLL_VoiceStatus(-2, TRUE);
    g_bLocalPlayerTalkingAck = TRUE;
    g_LocalPlayerTalkingTimeout = 0;
}

/* 101F70: Voice_UpdateVoiceTweakMode - in the settings menu the player hears himself */
void Voice_UpdateVoiceTweakMode(void)
{
    char uchVoiceData[4096];
    int nDataLength;
    if (!g_bInTweakMode || !g_pVoiceRecord) return;
    nDataLength = Voice_GetCompressedData(uchVoiceData, sizeof(uchVoiceData), FALSE);
    Voice_AddIncomingData(TWEAKMODE_CHANNELINDEX, uchVoiceData, nDataLength);
}

/* 101FD0: Voice_Idle */
void Voice_Idle(float frametime)
{
    int i, nActive = 0;
    if (voice_enable.value == 0) {
        Voice_Deinit();
        return;
    }
    if (g_bLocalPlayerTalkingAck) {
        xreal timeout = (xreal)g_LocalPlayerTalkingTimeout + frametime;
        g_LocalPlayerTalkingTimeout = timeout;
        if (timeout > 0.2f) {
            g_bLocalPlayerTalkingAck = FALSE;
            ClientDLL_VoiceStatus(-2, FALSE);
        }
    }
    g_nVoiceFadeSamples = (int)(voice_fadeouttime.value * VOICE_OUTPUT_SAMPLE_RATE);
    if (g_nVoiceFadeSamples <= 2) g_nVoiceFadeSamples = 2;
    g_VoiceFadeMul = 1.0f / (g_nVoiceFadeSamples - 1);
    if (g_pVoiceRecord) V_IVoiceRecord_Idle(g_pVoiceRecord);
    Voice_UpdateVoiceTweakMode();
    for (i = 0; i < VOICE_NUM_CHANNELS; i++) {
        CVoiceChannel *pChannel = &g_VoiceChannels[i];
        if (pChannel->m_iEntity == -1) continue;
        if (pChannel->m_bStarved) Voice_EndChannel(pChannel);
        else {
            float oldpad = pChannel->m_TimePad;
            pChannel->m_TimePad -= frametime;
            if (oldpad > 0 && pChannel->m_TimePad <= 0) {
                VoiceSE_StartChannel(i);
                ClientDLL_VoiceStatus(pChannel->m_iEntity, TRUE);
            }
            nActive++;
        }
    }
    if (!nActive) g_bVoiceOverdriveOn = FALSE;
    VoiceSE_Idle(frametime);
    if (voice_showchannels.value >= 1) {
        for (i = 0; i < VOICE_NUM_CHANNELS; i++) {
            CVoiceChannel *pChannel = &g_VoiceChannels[i];
            if (pChannel->m_iEntity != -1) Con_Printf("Voice - chan %d, ent %d, bufsize: %d\n", i, pChannel->m_iEntity, pChannel->m_Buffer.m_nCount);
        }
    }
    if (voice_profile.value != 0) {
        Con_Printf("Voice - compress: %7.2fu, decompress: %7.2fu, gain: %7.2fu, upsample: %7.2fu, total: %7.2fu\n",
            g_CompressTime * 1000000.0, g_DecompressTime * 1000000.0, g_GainTime * 1000000.0, g_UpsampleTime * 1000000.0,
            (g_UpsampleTime + g_GainTime + g_DecompressTime + g_CompressTime) * 1000000.0);
        g_CompressTime = g_DecompressTime = g_GainTime = g_UpsampleTime = 0;
    }
}

/* 102250: Voice_RecordStart */
int Voice_RecordStart(const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile)
{
    if (!g_pEncodeCodec) return FALSE;
    Voice_RecordStop();
    V_IVoiceCodec_ResetState(g_pEncodeCodec);
    if (pMicInputFile) {
        int bitsPerSample, nChannels, nSamplesPerSec;
        ReadWaveFile(pMicInputFile, &g_pMicInputFileData, &g_nMicInputFileBytes, &bitsPerSample, &nChannels, &nSamplesPerSec);
        g_CurMicInputFileByte = 0;
        g_MicStartTime = Sys_FloatTime();
    }
    if (pUncompressedFile) {
        g_pUncompressedFileData = malloc(MAX_WAVEFILEDATA_LEN);
        g_nUncompressedDataBytes = 0;
        g_pUncompressedDataFilename = pUncompressedFile;
    }
    if (pDecompressedFile) {
        g_pDecompressedFileData = malloc(MAX_WAVEFILEDATA_LEN);
        g_nDecompressedDataBytes = 0;
        g_pDecompressedDataFilename = pDecompressedFile;
    }
    g_bVoiceRecording = FALSE;
    if (g_pVoiceRecord) {
        g_bVoiceRecording = (byte)V_IVoiceRecord_RecordStart(g_pVoiceRecord);
        if (g_bVoiceRecording) ClientDLL_VoiceStatus(-1, TRUE);
    }
    return g_bVoiceRecording;
}

/* 102350: Voice_RecordStop - writes the debug wave files */
int Voice_RecordStop(void)
{
    if (g_pMicInputFileData) {
        free(g_pMicInputFileData);
        g_pMicInputFileData = NULL;
    }
    if (g_pUncompressedFileData) {
        WriteWaveFile(g_pUncompressedDataFilename, g_pUncompressedFileData, g_nUncompressedDataBytes, g_VoiceSampleFormat.wBitsPerSample, g_VoiceSampleFormat.nChannels, g_VoiceSampleFormat.nSamplesPerSec);
        if (g_pUncompressedFileData) free(g_pUncompressedFileData);
        g_pUncompressedFileData = NULL;
    }
    if (g_pDecompressedFileData) {
        WriteWaveFile(g_pDecompressedDataFilename, g_pDecompressedFileData, g_nDecompressedDataBytes, g_VoiceSampleFormat.wBitsPerSample, g_VoiceSampleFormat.nChannels, g_VoiceSampleFormat.nSamplesPerSec);
        if (g_pDecompressedFileData) free(g_pDecompressedFileData);
        g_pDecompressedFileData = NULL;
    }
    if (g_pVoiceRecord) V_IVoiceRecord_RecordStop(g_pVoiceRecord);
    if (g_bVoiceRecording) ClientDLL_VoiceStatus(-1, FALSE);
    g_bVoiceRecording = FALSE;
    return TRUE;
}

/* 102440: Voice_GetCompressedData */
int Voice_GetCompressedData(char *pchDest, int nCount, int bFinal)
{
    short tempData[8192];
    xreal startTime = 0;
    int gotten, nCompressed;
    if (!g_pVoiceRecord || !g_pEncodeCodec) return 0;
    gotten = V_IVoiceRecord_GetRecordedData(g_pVoiceRecord, tempData, minimum(nCount / 2, 8192));
    if (g_pMicInputFileData) {       /* a file instead, at the speed of the microphone */
        xreal curtime = Sys_FloatTime();
        int nShouldGet = (int)((curtime - g_MicStartTime) * g_VoiceSampleFormat.nSamplesPerSec);
        gotten = minimum(nShouldGet, (g_nMicInputFileBytes - g_CurMicInputFileByte) / 2);
        if ((unsigned)gotten > 8192) gotten = 8192;
        g_MicStartTime = curtime;
        memcpy(tempData, &g_pMicInputFileData[g_CurMicInputFileByte], gotten * 2);
        g_CurMicInputFileByte += gotten * 2;
    }
    if (voice_profile.value != 0) startTime = (double)Sys_FloatTime();
    nCompressed = V_IVoiceCodec_Compress(g_pEncodeCodec, tempData, gotten, pchDest, nCount, bFinal != 0);
    if (voice_profile.value != 0) g_CompressTime = Sys_FloatTime() - (double)startTime + g_CompressTime;
    if (g_pUncompressedFileData) {
        int nToWrite = minimum(gotten * 2, MAX_WAVEFILEDATA_LEN - g_nUncompressedDataBytes);
        memcpy(&g_pUncompressedFileData[g_nUncompressedDataBytes], tempData, nToWrite);
        g_nUncompressedDataBytes += nToWrite;
    }
    return nCompressed;
}

/* 102620: Voice_AssignChannel - the channel of a talking player, a new one if he has none */
int Voice_AssignChannel(int nEntity)
{
    int i;
    if (g_bInTweakMode) return VOICE_CHANNEL_IN_TWEAK_MODE;
    for (i = 0; i < VOICE_NUM_CHANNELS; i++) {
        CVoiceChannel *pChannel = &g_VoiceChannels[i];
        if (pChannel->m_iEntity == nEntity) return i;
        if (pChannel->m_iEntity == -1 && pChannel->m_pVoiceCodec) {
            V_IVoiceCodec_ResetState(pChannel->m_pVoiceCodec);
            CVoiceChannel_Init(pChannel, nEntity);
            g_bVoiceOverdriveOn = TRUE;
            return i;
        }
    }
    return VOICE_CHANNEL_ERROR;
}

/* 1026A0: Voice_GetChannel */
int Voice_GetChannel(int nEntity)
{
    int i;
    for (i = 0; i < VOICE_NUM_CHANNELS; i++)
        if (g_VoiceChannels[i].m_iEntity == nEntity) return i;
    return VOICE_CHANNEL_ERROR;
}

/* 1026C0: UpsampleIntoBuffer - returns the fraction to start with next time */
double UpsampleIntoBuffer(const short *pSrc, int nSrcSamples, CCircularBuffer *pBuffer, double startFraction, double rate)
{
    double maxFraction = nSrcSamples - 1;
    xreal position = startFraction;
    while (position < maxFraction) {
        int iSample = (int)position;
        xreal frac = startFraction - floor(startFraction);
        int val1 = pSrc[iSample], val2 = pSrc[iSample + 1];
        int sample = (int)(((xreal)val2 - val1) * frac + val1);
        CCircularBuffer_Write(pBuffer, &sample, sizeof(short));
        position = (xreal)startFraction + rate;
        startFraction = position;
    }
    return startFraction - floor(position);
}

/* 102760: Voice_AddIncomingData */
int Voice_AddIncomingData(int nChannel, const char *pchData, int nCount)
{
    union { char bytes[8192]; short samples[4096]; } decompressed;
    CVoiceChannel *pChannel;
    int nDecompressed;
    double startTime = 0;
    if (g_bInTweakMode) {
        if (nChannel != TWEAKMODE_CHANNELINDEX) return 0;
        nChannel = 0;
    } else if (nChannel < 0 || nChannel >= VOICE_NUM_CHANNELS) return 0;
    pChannel = &g_VoiceChannels[nChannel];
    if (!pChannel->m_pVoiceCodec) return 0;
    pChannel->m_bStarved = FALSE;
    if (voice_profile.value != 0) startTime = Sys_FloatTime();
    nDecompressed = V_IVoiceCodec_Decompress(pChannel->m_pVoiceCodec, (void *)pchData, nCount, decompressed.bytes, sizeof(decompressed));
    if (voice_profile.value != 0) {
        g_DecompressTime = Sys_FloatTime() - startTime + g_DecompressTime;
        startTime = Sys_FloatTime();
    }
    CAutoGain_ProcessSamples(&pChannel->m_AutoGain, decompressed.samples, nDecompressed);
    if (voice_profile.value != 0) {
        g_GainTime = Sys_FloatTime() - startTime + g_GainTime;
        startTime = Sys_FloatTime();
    }
    pChannel->m_LastFraction = UpsampleIntoBuffer(decompressed.samples, nDecompressed, &pChannel->m_Buffer, pChannel->m_LastFraction, (xreal)g_VoiceSampleFormat.nSamplesPerSec * (1.0 / VOICE_OUTPUT_SAMPLE_RATE));
    pChannel->m_LastSample = decompressed.bytes[nDecompressed];      /* sic: a byte, not a sample */
    if (voice_profile.value != 0) g_UpsampleTime = Sys_FloatTime() - startTime + g_UpsampleTime;
    if (g_pDecompressedFileData) {
        int nToWrite = minimum(nDecompressed * 2, MAX_WAVEFILEDATA_LEN - g_nDecompressedDataBytes);
        memcpy(&g_pDecompressedFileData[g_nDecompressedDataBytes], decompressed.bytes, nToWrite);
        g_nDecompressedDataBytes += nToWrite;
    }
    if (voice_showincoming.value != 0) Con_Printf("Voice - %d incoming samples added to channel %d\n", nDecompressed, nChannel);
    return nChannel;
}

/* 1029F0: VoiceTweak_StartVoiceTweakMode */
int VoiceTweak_StartVoiceTweakMode(void)
{
    if (g_bInTweakMode || !g_pMixerControls) return FALSE;
    Voice_EndAllChannels();
    Voice_RecordStart(NULL, NULL, NULL);
    Voice_AssignChannel(TWEAKMODE_ENTITYINDEX);
    g_bInTweakMode = TRUE;
    return TRUE;
}

/* 102A80: VoiceTweak_EndVoiceTweakMode */
void VoiceTweak_EndVoiceTweakMode(void)
{
    if (!g_bInTweakMode) return;
    V_IMixerControls_Release(g_pMixerControls);
    g_pMixerControls = NULL;
    g_bInTweakMode = FALSE;
    Voice_RecordStop();
}

enum { MicrophoneVolume, OtherSpeakerScale, MicBoost };                  /* VoiceTweakControl */
enum { MIXER_MIC_BOOST, MIXER_MIC_VOLUME, MIXER_MIC_MUTE };              /* IMixerControls::Control */

/* 102AB0: VoiceTweak_SetControlFloat */
void VoiceTweak_SetControlFloat(int iControl, float value)
{
    if (!g_bInTweakMode) return;
    if (iControl == MicrophoneVolume) V_IMixerControls_SetValue_Float(g_pMixerControls, MIXER_MIC_VOLUME, value);
    else if (iControl == OtherSpeakerScale) voice_scale.value = value;
    else if (iControl == MicBoost) V_IMixerControls_SetValue_Float(g_pMixerControls, MIXER_MIC_BOOST, value);
}

/* 102B00: VoiceTweak_GetControlFloat */
float VoiceTweak_GetControlFloat(int iControl)
{
    float value = 1;
    if (!g_bInTweakMode) return 0;
    if (iControl == MicrophoneVolume) V_IMixerControls_GetValue_Float(g_pMixerControls, MIXER_MIC_VOLUME, &value);
    else if (iControl == OtherSpeakerScale) return voice_scale.value;
    else if (iControl == MicBoost) V_IMixerControls_GetValue_Float(g_pMixerControls, MIXER_MIC_BOOST, &value);
    return value;
}

/* 102B70: CAutoGain_ProcessSamples - brings quiet and loud speakers to the same level */
void CAutoGain_ProcessSamples(CAutoGain *self, short *pSamples, int nSamples)
{
    while (nSamples) {
        int nToProcess = minimum(nSamples, self->m_BlockSize - self->m_CurBlockOffset), i;
        for (i = 0; i < nToProcess; i++) {
            int level = pSamples[i] < 0 ? -pSamples[i] : pSamples[i], sample;
            self->m_CurTotal += level;
            if (level > self->m_CurMax) self->m_CurMax = level;
            sample = pSamples[i] * (self->m_FixedCurrentGain + i * self->m_GainMultiplier) >> 7;
            pSamples[i] = sample <= -32768 ? -32768 : sample > 32767 ? 32767 : sample;
        }
        pSamples += nToProcess;
        nSamples -= nToProcess;
        if (self->m_CurBlockOffset % self->m_BlockSize == 0) {
            int avg;
            xreal modifiedMax, gain;
            self->m_CurrentGain = self->m_NextGain;
            self->m_FixedCurrentGain = (int)((xreal)self->m_NextGain * 128.0);
            avg = self->m_CurTotal / self->m_BlockSize;
            modifiedMax = (xreal)(self->m_CurMax - avg) * self->m_AvgToMaxVal + avg;
            gain = 32767.0f / modifiedMax;
            if (!(gain < self->m_MaxGain)) gain = self->m_MaxGain;
            gain *= self->m_Scale;
            self->m_NextGain = gain;
            self->m_GainMultiplier = (int)((gain - self->m_CurrentGain) / (self->m_BlockSize - 1) * 128.0);
            self->m_CurTotal = 0;
            self->m_CurMax = 0;
        }
    }
}

/* 103370: VoiceSE_Idle - fades the other sounds down while somebody talks */
void VoiceSE_Idle(float frametime)
{
    xreal duration;
    if (g_bVoiceOverdriveOn) {
        if (g_VoiceOverdriveDuration == voice_overdrivefadetime.value) return;
        duration = (xreal)g_VoiceOverdriveDuration + frametime;
        g_VoiceOverdriveDuration = duration < voice_overdrivefadetime.value ? duration : voice_overdrivefadetime.value;
    } else {
        if (g_VoiceOverdriveDuration == 0) return;
        duration = (xreal)g_VoiceOverdriveDuration - frametime;
        g_VoiceOverdriveDuration = duration > 0 ? duration : 0;
    }
    g_SND_VoiceOverdrive = ((xreal)voice_overdrive.value - 1.0f) * (0.5 - xcos((xreal)g_VoiceOverdriveDuration / voice_overdrivefadetime.value * M_PI) * 0.5) + 1.0f;
}

typedef struct { sfx_t sfx; int m_x48[6]; short m_x60; } voicesfx_t;
GLOBAL(voicesfx_t, g_VoiceSfx[VOICE_NUM_CHANNELS]);      /* 527288 */

/* 103430: VoiceSE_StartChannel */
void VoiceSE_StartChannel(int iChannel)
{
    sfx_t *sfx;
    if (iChannel < 0 || iChannel >= VOICE_NUM_CHANNELS) return;
    sfx = &g_VoiceSfx[iChannel].sfx;
    g_VoiceSfx[iChannel].m_x60 = 0;
    Q_memset(sfx, 0, sizeof(*sfx));
    strcpy_(sfx->name, "?VoiceData");
    S_StartDynamicSound(cl_viewentity, CHAN_NETWORKVOICE_BASE + iChannel, sfx->name, vec3_origin, 1, 1, 100, TRUE);
}

/* 1034A0: ReadWaveFile */
byte ReadWaveFile(const char *pFilename, char **pData, int *nDataBytes, int *wBitsPerSample, int *nChannels, int *nSamplesPerSec)
{
    union { unsigned short word; int value; } temp;
    void *file = V_IFileSystem_Open(g_pFullFileSystem, pFilename, "rb", NULL);
    if (!file) return FALSE;
    V_IFileSystem_Seek(g_pFullFileSystem, file, 22, 0);
    V_IFileSystem_Read(g_pFullFileSystem, &temp, 2, file);
    *nChannels = temp.word;
    V_IFileSystem_Read(g_pFullFileSystem, &temp, 4, file);
    *nSamplesPerSec = temp.value;
    V_IFileSystem_Seek(g_pFullFileSystem, file, 34, 0);
    V_IFileSystem_Read(g_pFullFileSystem, &temp, 2, file);
    *wBitsPerSample = temp.word;
    V_IFileSystem_Seek(g_pFullFileSystem, file, 40, 0);
    V_IFileSystem_Read(g_pFullFileSystem, &temp, 4, file);
    *nDataBytes = temp.value;
    V_IFileSystem_Read(g_pFullFileSystem, &temp, 4, file);            /* sic: 4 bytes of the data are lost */
    *pData = malloc(*nDataBytes);
    if (!*pData) {
        V_IFileSystem_Close(g_pFullFileSystem, file);
        return FALSE;
    }
    V_IFileSystem_Read(g_pFullFileSystem, *pData, *nDataBytes, file);     /* the file stays open */
    return TRUE;
}

static inline void WriteTempWord(void *file, int value, int size) { V_IFileSystem_Write(g_pFullFileSystem, &value, size, file); }

/* 1035B0: WriteWaveFile */
byte WriteWaveFile(const char *pFilename, const void *pData, int nBytes, int wBitsPerSample, int nChannels, int nSamplesPerSec)
{
    int size;
    void *file = V_IFileSystem_Open(g_pFullFileSystem, pFilename, "wb", NULL);
    if (!file) return FALSE;
    V_IFileSystem_Write(g_pFullFileSystem, "RIFF", 4, file);
    WriteTempWord(file, 0, 4);                       /* the size, filled in at the end */
    V_IFileSystem_Write(g_pFullFileSystem, "WAVE", 4, file);
    V_IFileSystem_Write(g_pFullFileSystem, "fmt ", 4, file);
    WriteTempWord(file, 16, 4);
    WriteTempWord(file, 1, 2);                       /* WAVE_FORMAT_PCM */
    WriteTempWord(file, nChannels, 2);
    WriteTempWord(file, nSamplesPerSec, 4);
    WriteTempWord(file, wBitsPerSample / 8 * nChannels * nSamplesPerSec, 4);
    WriteTempWord(file, wBitsPerSample / 8 * nChannels, 2);
    WriteTempWord(file, wBitsPerSample, 2);
    V_IFileSystem_Write(g_pFullFileSystem, "data", 4, file);
    WriteTempWord(file, nBytes, 4);
    V_IFileSystem_Write(g_pFullFileSystem, (void *)pData, nBytes, file);
    size = V_IFileSystem_Tell(g_pFullFileSystem, file) - 8;
    V_IFileSystem_Seek(g_pFullFileSystem, file, 4, 0);
    V_IFileSystem_Write(g_pFullFileSystem, &size, 4, file);
    V_IFileSystem_Close(g_pFullFileSystem, file);
    return TRUE;
}
