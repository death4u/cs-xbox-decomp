/* cl_demo_w4.c - demo recording and playback (GoldSrc cl_demo.c; decompiled from default.xbe) */
#include "engine_w4.h"
#include "filesystem_w4.h"
typedef struct cvar_s { const char *name; char *string; int flags; float value; struct cvar_s *next; } cvar_t;

GLOBAL(int, cls_netchan_sequences[7]);    /* 781320: cls.netchan incoming_sequence, incoming_acknowledged,
                                             incoming_reliable_acknowledged, incoming_reliable_sequence,
                                             outgoing_sequence, reliable_sequence, last_reliable_sequence */
GLOBAL(FileHandle_t, cls_demofile);       /* 78546C */
GLOBAL(float, cls_demostarttime);         /* 785460 */
GLOBAL(int, cls_demostartframe);          /* 785464 */
GLOBAL(double, realtime);                 /* 6CE040 */
GLOBAL(int, host_framecount);             /* 6CE048 */

enum { dem_norewind = 1, dem_read = 2, dem_cmd = 3, dem_clientdata = 4, dem_nextsection = 5, dem_event = 6,
       dem_weaponanim = 7, dem_sound = 8, dem_demobuffer = 9 };

/* 020090: CL_WriteDemoSequence (esi = file) */
void CL_WriteDemoSequence(FileHandle_t file)
{
    for (int i = 0; i < 7; i++) FS_Write(&cls_netchan_sequences[i], 4, file);
}

/* 020120: CL_ReadDemoSequence */
void CL_ReadDemoSequence(void)
{
    for (int i = 0; i < 7; i++) FS_Read(&cls_netchan_sequences[i], 4, cls_demofile);
}

/* the command byte, the time since the demo started and the frame count (inlined by the original) */
static void CL_WriteDemoCmdHeader(unsigned char cmd)
{
    FS_Write(&cmd, 1, cls_demofile);
    float f = realtime - cls_demostarttime;
    FS_Write(&f, 4, cls_demofile);
    int frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demofile);
}

/* 020490: CL_WriteDemoClientData - 32 bytes the client.dll hands over (origin, viewangles, weapon bits, fov) */
void CL_WriteDemoClientData(const void *data)
{
    if (!cls_demofile) return;
    CL_WriteDemoCmdHeader(dem_clientdata);
    FS_Write(data, 32, cls_demofile);
}

/* 020530: CL_WriteDemoWeaponAnim */
void CL_WriteDemoWeaponAnim(int anim, int body)
{
    if (!cls_demofile) return;
    CL_WriteDemoCmdHeader(dem_weaponanim);
    FS_Write(&anim, 4, cls_demofile);
    FS_Write(&body, 4, cls_demofile);
}

/* a frame of demo view information as recorded (0x1B4 bytes) */
typedef struct {
    unsigned char bytes0[0xC8];
    void *cmd;                            /* +C8 */
    void *movevars;                       /* +CC */
    unsigned char bytes1[0x18];
} ref_params_t;                           /* 0xE8, hlsdk ref_params.h */
typedef struct {
    float time;
    ref_params_t rp;                      /* +04 */
    unsigned char cmd[0x34];              /* +EC: usercmd_t */
    unsigned char movevars[0x84];         /* +120: movevars_t (Xbox layout) */
    float view[3];                        /* +1A4 */
    int viewmodel;                        /* +1B0 */
} demo_info_t;

GLOBAL(demo_info_t, g_demoInfoHistory[32]); /* 3AAD48: newest first */
GLOBAL(ref_params_t, g_demoRefParams);    /* 7D6604: the current one, without the time; */
GLOBAL(unsigned char, g_demoCmd[0x34]);   /* 7D66EC */
GLOBAL(unsigned char, g_demoMovevars[0x84]); /* 7D6720 */
GLOBAL(float, g_demoView[3]);             /* 7D67A4 */
GLOBAL(int, g_demoViewmodel);             /* 7D67B0 */

static void copy_dwords(void *dst, const void *src, int n)
{
    for (int i = 0; i < n; i++) ((unsigned int *)dst)[i] = ((const unsigned int *)src)[i];
}

/* 01DE20: CL_DemoInfoFixPointers (eax = info) - points the ref_params at the info's own cmd and movevars */
void CL_DemoInfoFixPointers(demo_info_t *info)
{
    info->rp.cmd = info->cmd;
    info->rp.movevars = info->movevars;
}

/* 01DE40: CL_SetDemoViewInfo (edx = rp, eax = view) */
void CL_SetDemoViewInfo(const ref_params_t *rp, const float *view, int viewmodel)
{
    copy_dwords(&g_demoRefParams, rp, sizeof(ref_params_t) / 4);
    g_demoRefParams.cmd = g_demoCmd;
    g_demoRefParams.movevars = g_demoMovevars;
    copy_dwords(g_demoCmd, rp->cmd, sizeof(g_demoCmd) / 4);
    copy_dwords(g_demoMovevars, rp->movevars, sizeof(g_demoMovevars) / 4);
    g_demoView[0] = view[0];
    g_demoView[1] = view[1];
    g_demoView[2] = view[2];
    g_demoViewmodel = viewmodel;
}

/* 020220: CL_PushDemoInfo - shifts the history and puts info at its front with the given time */
void CL_PushDemoInfo(const demo_info_t *info, float time)
{
    for (int i = 31; i > 0; i--) copy_dwords(&g_demoInfoHistory[i], &g_demoInfoHistory[i - 1], sizeof(demo_info_t) / 4);
    copy_dwords(&g_demoInfoHistory[0], info, sizeof(demo_info_t) / 4);
    CL_DemoInfoFixPointers(&g_demoInfoHistory[0]);
    g_demoInfoHistory[0].time = time;
}

/* 0202B0: CL_ReadDemoInfo - a recorded frame of view information from the demo file */
void CL_ReadDemoInfo(float time)
{
    demo_info_t info;
    FS_Read(&info, sizeof(info), cls_demofile);
    copy_dwords(g_demoCmd, info.cmd, sizeof(g_demoCmd) / 4);
    copy_dwords(g_demoMovevars, info.movevars, sizeof(g_demoMovevars) / 4);
    g_demoView[1] = info.view[1];
    g_demoView[2] = info.view[2];
    g_demoView[0] = info.view[0];
    g_demoViewmodel = info.viewmodel;
    CL_PushDemoInfo(&info, time);
}

typedef struct IDemoPlayer_s { void **vtbl; } IDemoPlayer;
GLOBAL(IDemoPlayer *, g_pDemoPlayer);     /* 438A24 */
GLOBAL(int, g_demoPlayerActive);          /* 438A20 */

/* 0201D0: CL_ReadDemoSequenceOrPlayer - the netchan sequences from the demo player interface when one is active,
 * else from the demo file */
void CL_ReadDemoSequenceOrPlayer(void)
{
    if (g_pDemoPlayer && g_demoPlayerActive) {
        typedef void (FS_THISCALL *getseq_t)(IDemoPlayer *, int *, int *, int *, int *, int *, int *, int *);
        ((getseq_t)g_pDemoPlayer->vtbl[0x98 / 4])(g_pDemoPlayer, &cls_netchan_sequences[0], &cls_netchan_sequences[1],
            &cls_netchan_sequences[2], &cls_netchan_sequences[3], &cls_netchan_sequences[4], &cls_netchan_sequences[5],
            &cls_netchan_sequences[6]);
        return;
    }
    CL_ReadDemoSequence();
}

/* 0205F0: CL_WriteDemoSound (esi = sample) */
void CL_WriteDemoSound(int channel, const char *sample, float volume, float attenuation, int flags, int pitch)
{
    if (!cls_demofile) return;
    CL_WriteDemoCmdHeader(dem_sound);
    FS_Write(&channel, 4, cls_demofile);
    int len = strlen(sample);
    FS_Write(&len, 4, cls_demofile);
    FS_Write(sample, strlen(sample), cls_demofile);
    FS_Write(&volume, 4, cls_demofile);
    FS_Write(&attenuation, 4, cls_demofile);
    FS_Write(&flags, 4, cls_demofile);
    FS_Write(&pitch, 4, cls_demofile);
}

/* Q_strncpy, inlined by the original */
static void Demo_strncpy(char *dest, const char *src, int count)
{
    if (count < 0) return;
    while (*src && count--) *dest++ = *src++;
    if (count > 0) *dest = 0;
}

/* 020370: CL_RecordCommand (eax = cmdname) - a console command into the demo.  The Xbox build sizes the copy by a
 * pointer (sizeof(char *) - 1 = 3 characters) of a 64-byte block. */
void CL_RecordCommand(const char *cmdname)
{
    char *szCmd = malloc(64);
    CL_WriteDemoCmdHeader(dem_cmd);
    for (int i = 0; i < 16; i++) ((unsigned int *)szCmd)[i] = 0;
    Demo_strncpy(szCmd, cmdname, sizeof(szCmd) - 1);
    szCmd[sizeof(szCmd) - 1] = 0;
    FS_Write(szCmd, 64, cls_demofile);
    free(szCmd);
}

int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 _snprintf */
int Q_atoi(const char *str);              /* 03DC80 (edx = str) */
void *eng_S_PrecacheSound(const char *name);  /* 090A90 */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
void S_StartStaticSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int flags, int pitch); /* 1011C0 (ecx = name) */
GLOBAL(char *, rgpszrawsentence[]);       /* 5DF780 */
GLOBAL(int, cl_playernum);                /* 771224: cl.playernum */
GLOBAL(float, cl_simorg[3]);              /* 74A144: cl.simorg */
#define SND_SENTENCE 0x10
#define CHAN_STATIC 6

/* 020770: CL_DemoPlaySound (ecx = sample, ebx = flags) (untested: the sound callees take register arguments) - a
 * sound recorded in the demo, at the local player.  A sentence ("!<index>") goes by name. */
void CL_DemoPlaySound(int channel, const char *sample, float attenuation, float volume, int flags, int pitch)
{
    char name[64];
    void *sfx;
    if (flags & SND_SENTENCE) {
        Q_snprintf(name, sizeof(name), "!%s", rgpszrawsentence[Q_atoi(sample + 1)]);
        sfx = name;
    } else {
        sfx = eng_S_PrecacheSound(sample);
        if (!sfx) return;
    }
    /* the sfx_t starts with its name, which is what the sound functions take */
    if (channel == CHAN_STATIC) S_StartStaticSound(cl_playernum + 1, CHAN_STATIC, sfx, cl_simorg, volume, attenuation, flags, pitch);
    else S_StartDynamicSound(cl_playernum + 1, channel, sfx, cl_simorg, volume, attenuation, pitch, 1);
}

/* 020830: CL_ReadDemoSound (untested: calls CL_DemoPlaySound) */
void CL_ReadDemoSound(void)
{
    char sample[256];
    int channel, len, flags, pitch;
    float volume, attenuation;
    FS_Read(&channel, 4, cls_demofile);
    FS_Read(&len, 4, cls_demofile);
    FS_Read(sample, len, cls_demofile);
    sample[len] = 0;
    FS_Read(&volume, 4, cls_demofile);
    FS_Read(&attenuation, 4, cls_demofile);
    FS_Read(&flags, 4, cls_demofile);
    FS_Read(&pitch, 4, cls_demofile);
    CL_DemoPlaySound(channel, sample, attenuation, volume, flags, pitch);
}

/* 020950: CL_WriteDemoEvent - an event and its 0x48-byte event_args_t */
void CL_WriteDemoEvent(int flags, int idx, float delay, const void *eargs)
{
    if (!cls_demofile) return;
    CL_WriteDemoCmdHeader(dem_event);
    FS_Write(&flags, 4, cls_demofile);
    FS_Write(&idx, 4, cls_demofile);
    FS_Write(&delay, 4, cls_demofile);
    FS_Write(eargs, 0x48, cls_demofile);
}

void CL_QueueEvent(int flags, int index, float delay, void *pargs); /* 031390 (ebx = flags) */

/* 020A50: CL_ReadDemoEvent (untested: CL_QueueEvent takes flags in ebx) */
void CL_ReadDemoEvent(void)
{
    unsigned char eargs[0x48];
    int flags, idx;
    float delay;
    FS_Read(&flags, 4, cls_demofile);
    FS_Read(&idx, 4, cls_demofile);
    FS_Read(&delay, 4, cls_demofile);
    FS_Read(eargs, sizeof(eargs), cls_demofile);
    CL_QueueEvent(flags, idx, delay, eargs);
}

GLOBAL(FileHandle_t, cls_demoheader);     /* 785470: the startup segment being recorded */
GLOBAL(demo_info_t, g_currentDemoInfo);   /* 7D6600: g_demoRefParams.. g_demoViewmodel with a time in front */
typedef struct sizebuf_s { const char *buffername; int flags; unsigned char *data; int maxsize; int cursize; } sizebuf_t;

/* 020B80: CL_WriteDemoStartup (ebx = msg) - the part of msg from start on into the demo's startup segment */
void CL_WriteDemoStartup(int start, sizebuf_t *msg)
{
    if (!cls_demoheader) return;
    int len = msg->cursize - start;
    if (len <= 0) return;
    unsigned char c = 0;
    FS_Write(&c, 1, cls_demoheader);
    float f = realtime - cls_demostarttime;
    FS_Write(&f, 4, cls_demoheader);
    int frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demoheader);
    FS_Write(&g_currentDemoInfo, sizeof(demo_info_t), cls_demoheader);
    CL_WriteDemoSequence(cls_demoheader);
    FS_Write(&len, 4, cls_demoheader);
    FS_Write(msg->data + start, len, cls_demoheader);
}

GLOBAL(int, cls_demorecording);           /* 785454 */
GLOBAL(int, cls_demomessages);            /* 785580: messages recorded */

/* 020D20: CL_WriteDemoMessage (ebx = msg) - a network message (from start on) into the demo */
void CL_WriteDemoMessage(int start, sizebuf_t *msg)
{
    if (!cls_demorecording || !cls_demofile) return;
    int len = msg->cursize - start;
    if (len < 0) return;
    cls_demomessages++;
    CL_WriteDemoCmdHeader(dem_norewind);
    FS_Write(&g_currentDemoInfo, sizeof(demo_info_t), cls_demofile);
    CL_WriteDemoSequence(cls_demofile);
    FS_Write(&len, 4, cls_demofile);
    FS_Write(msg->data + start, len, cls_demofile);
}

GLOBAL(int, cls_demoplayback);            /* 785458 */
GLOBAL(int, cls_timedemo);                /* 78545C */
GLOBAL(int, cls_state);                   /* 7812E0 */
GLOBAL(void *, g_demoBuffer);             /* 551864 */
GLOBAL(int, g_demoBufferSize);            /* 551860 */
GLOBAL(cvar_t, cl_gg);                    /* 3718F0: "cl_gg", writes fps.txt after a demo */
void CL_WriteFpsLog(void);                /* 021F90 */
void CL_FinishTimeDemo(void);             /* 021E20 */
#ifdef DECOMP_TEST
#define Cbuf_AddText w4o_Cbuf_AddText   /* the test logs these calls at the original (patched) addresses */
#define CL_WriteFpsLog w4o_CL_WriteFpsLog
#define CL_FinishTimeDemo w4o_CL_FinishTimeDemo
void CL_WriteFpsLog(void);
void CL_FinishTimeDemo(void);
#endif
void Cbuf_AddText(const char *text);      /* 03B970 (edi = text): 'cd stop' after playback */

/* 020C70: CL_StopPlayback */
void CL_StopPlayback(void)
{
    if (!cls_demoplayback) return;
    if (g_pDemoPlayer && g_demoPlayerActive) {
        typedef void (FS_THISCALL *stop_t)(IDemoPlayer *);
        ((stop_t)g_pDemoPlayer->vtbl[0x8C / 4])(g_pDemoPlayer);
    } else
        g_pFileSystem->vtbl->Close(g_pFileSystem, cls_demofile);
    cls_demoplayback = 0;
    cls_demofile = 0;
    cls_state = 1;                        /* ca_disconnected */
    cls_demomessages = 0;
    if (g_demoBuffer) free(g_demoBuffer);
    g_demoBuffer = 0;
    g_demoBufferSize = 0;
    if (cl_gg.value != 0.0f) CL_WriteFpsLog();
    if (cls_timedemo) CL_FinishTimeDemo();
    Cbuf_AddText("cd stop\n");
}
