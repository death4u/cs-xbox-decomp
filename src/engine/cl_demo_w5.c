/* cl_demo_w5.c - demo playback, continued (GoldSrc cl_demo.c; decompiled from default.xbe) */
#include "cl_demo_w5.h"

/* a byte ring buffer: data follows the 16-byte header */
typedef struct {
    int count;                            /* bytes held (at most size) */
    int readpos;                          /* oldest byte once the buffer has wrapped */
    int writepos;
    int size;
    unsigned char data[1];
} ringbuf_t;

/* 01DD60: RingBuffer_Write (ecx = src) - appends len bytes, overwriting the oldest when full */
void RingBuffer_Write(const unsigned char *src, ringbuf_t *rb, int len)
{
    int left = len;
    while (left) {
        int w = rb->writepos;
        int end = left + w;
        if (end >= rb->size) end = rb->size;
        int n = end - w;
        for (int i = 0; i < n; i++) rb->data[w + i] = src[i];
        src += n;
        rb->writepos = end % rb->size;
        left += w - end;
    }
    if (len > rb->size - rb->count) {
        rb->count = rb->size;
        rb->readpos = rb->writepos;
    } else
        rb->count += len;
}

GLOBAL(float, g_demoSpeed);               /* 3718EC: playback speed (1.0), set by playdemo */

/* 01DE10: CL_DemoTime - realtime scaled by the playback speed (returns in st0) */
xreal CL_DemoTime(void)
{
    return (xreal)g_demoSpeed * realtime;
}

void CL_DemoInfoFixPointers(demo_info_t *info); /* 01DE20 (eax = info) */

/* 067800: VectorMA (edx = start, ecx = dir, eax = dest) */
static void VectorMA_(const float *start, float scale, const float *dir, float *dest)
{
    dest[0] = (xreal)scale * dir[0] + start[0];
    dest[1] = (xreal)scale * dir[1] + start[1];
    dest[2] = (xreal)scale * dir[2] + start[2];
}

/* 01DEB0: CL_DemoInterpolateView - the view of a playing demo at the current time: the newest recorded frame's
 * ref_params (keeping the caller's viewport, cmd and movevars), with origin, angles, velocity, simorg, view height
 * and the client's view interpolated between the two recorded frames around (time - 0.02).  A timedemo takes the
 * newest frame as it is. */
void CL_DemoInterpolateView(ref_params_t *rp, float *view, int *viewmodel)
{
    demo_info_t *cur = 0, *prev;
    int viewport[4];
    for (int i = 0; i < 4; i++) viewport[i] = rp->viewport[i];
    void *movevars = rp->movevars, *cmd = rp->cmd;
    *rp = g_demoInfoHistory[0].rp;
    for (int i = 0; i < 4; i++) rp->viewport[i] = viewport[i];
    rp->cmd = cmd;
    rp->movevars = movevars;

    if (cls_timedemo) {
        view[0] = g_demoInfoHistory[0].view[0];
        view[1] = g_demoInfoHistory[0].view[1];
        view[2] = g_demoInfoHistory[0].view[2];
        *viewmodel = g_demoInfoHistory[0].viewmodel;
        return;
    }
    float t = F32(CL_DemoTime() - cls_demostarttime - 0.02);
    prev = &g_demoInfoHistory[0];
    for (int i = 1; i < 31; i++) {
        cur = &g_demoInfoHistory[i];
        CL_DemoInfoFixPointers(cur);
        if (cur->time == 0.0f || cur->time < t) break;
        prev = cur;
    }
    if (!cur || cur->time == 0.0f || cur->time == prev->time) return;

    xreal f = (t - cur->time) / (prev->time - cur->time);
    float frac = F32(f);
    if (f > 1.0) frac = 1.0f;
    else if (frac < 0.0) frac = 0.0f;

    float delta[3];
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->rp.vieworg[i] - cur->rp.vieworg[i]);
    VectorMA_(cur->rp.vieworg, frac, delta, rp->vieworg);
    for (int i = 0; i < 3; i++) {
        float d = F32((xreal)prev->rp.viewangles[i] - cur->rp.viewangles[i]);
        if (d > 180.0f) d = F32(d - 360.0f);
        else if (d < -180.0f) d = F32(d + 360.0f);
        rp->viewangles[i] = (xreal)d * frac + cur->rp.viewangles[i];
    }
    NormalizeAngles(rp->viewangles);
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->rp.simvel[i] - cur->rp.simvel[i]);
    VectorMA_(cur->rp.simvel, frac, delta, rp->simvel);
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->rp.simorg[i] - cur->rp.simorg[i]);
    VectorMA_(cur->rp.simorg, frac, delta, rp->simorg);
    for (int i = 0; i < 3; i++)
        rp->viewheight[i] = ((xreal)prev->rp.viewheight[i] - cur->rp.viewheight[i]) * frac + cur->rp.viewheight[i];
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->view[i] - cur->view[i]);
    VectorMA_(cur->view, frac, delta, view);
    *viewmodel = prev->viewmodel;
}

typedef void (*voidfn_t)(void);
GLOBAL(voidfn_t, g_pfnCmdArgcHook);       /* 378558: an empty hook Cmd_Argc calls first */
GLOBAL(int, cmd_argc);                    /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);             /* 4251A8 */
GLOBAL(int, g_demoCommandsAllowed);       /* 748648: 1 when demo console commands may run (set by 03CA10) */
GLOBAL(demoentry_t *, g_pCurrentDemoEntry); /* 55185C */
GLOBAL(int, g_demoSegment);               /* 7D6190: index of the playing directory entry */
GLOBAL(int, cls_forcetrack);              /* 785468 */
GLOBAL(screenfade_t, g_demoFade);         /* 7D67C0 */

/* Cmd_Argc, inlined by the original */
static int Cmd_Argc(void)
{
    g_pfnCmdArgcHook();
    return cmd_argc;
}

/* the 6-character stamp compare the original inlines (strncmp(s, "HLDEMO", 6)) */
static int Demo_StampDiffers(const char *s)
{
    static const char stamp[] = "HLDEMO";
    for (int i = 0; i < 6; i++) {
        if (s[i] != stamp[i]) return 1;
        if (!s[i]) break;
    }
    return 0;
}

/* 01FB60: CL_ListDemo_f - "listdemo <name>": the header and directory of a demo file */
void CL_ListDemo_f(void)
{
    char name[256], type[32];
    demoheader_t header;
    int count;
    if (g_demoCommandsAllowed != 1) return;
    if (cls_demorecording || cls_demoplayback) {
        Con_Printf("Listdemo only available when not running or recording.\n");
        return;
    }
    Q_snprintf(name, sizeof(name), "%s", Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Demo contents for %s.\n", name);
    cls_demofile = FS_Open(name, "rb");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open.\n");
        return;
    }
    FS_Read(&header, sizeof(header), cls_demofile);
    if (Demo_StampDiffers(header.szFileStamp)) {
        Con_Printf("%s is not a demo file\n", name);
        goto close;
    }
    Con_Printf("Demo file protocols %iN:%iD\nServer protocols at %iN:%iD\n", header.nNetProtocolVersion,
        header.nDemoProtocol, 46, 5);
    Con_Printf("Map name :  %s\n", header.szMapName);
    Con_Printf("Game .dll:  %s\n", header.szDllDir);
    FS_Seek(cls_demofile, header.nDirectoryOffset, 0);
    FS_Read(&count, 4, cls_demofile);
    if (count < 1 || count > 1024) {
        Con_Printf("ERROR: demo had bogus # of directory entries:  %i\n", count);
        goto close;
    }
    demoentry_t *entries = malloc(count * sizeof(demoentry_t));
    FS_Read(entries, count * sizeof(demoentry_t), cls_demofile);
    Con_Printf("\n");
    for (int i = 0; i < count; ) {
        demoentry_t *e = &entries[i];
        Q_snprintf(type, sizeof(type), e->nEntryType ? "Normal segment" : "Start segment");
        i++;
        Con_Printf("%i:  %s\n  \"%20s\"\nTime:  %.2f s.\nFrames:  %i\nSize:  %.2fK\n", i, type, e->szDescription,
            (double)e->fTrackTime, e->nFrames, e->nFileLength * (1.0 / 1024));
        if (e->nFlags) Con_Printf("  Flags:\n");
        if (e->nFlags & FDEMO_TITLE) Con_Printf("     Title \"%s\"\n", e->szDescription);
        if (e->nFlags & FDEMO_PLAY) Con_Printf("     Play %i\n", e->nCDTrack);
        if (e->nFlags & FDEMO_FADE_IN_SLOW) Con_Printf("     Fade in slow\n");
        if (e->nFlags & FDEMO_FADE_IN_FAST) Con_Printf("     Fade in fast\n");
        if (e->nFlags & FDEMO_FADE_OUT_SLOW) Con_Printf("     Fade out slow\n");
        if (e->nFlags & FDEMO_FADE_OUT_FAST) Con_Printf("     Fade out fast\n");
        Con_Printf("\n");
    }
    FS_Close(cls_demofile);
    cls_demofile = 0;
    free(entries);
    return;
close:
    FS_Close(cls_demofile);
    cls_demofile = 0;
}

/* 01FEE0: CL_DemoSegmentEffects - at the start of a segment: its cd track, and a fade in */
void CL_DemoSegmentEffects(void)
{
    char cmd[128];
    demoentry_t *e = g_pCurrentDemoEntry;
    if (!e) return;
    if (e->nFlags & FDEMO_PLAY) {
        Q_snprintf(cmd, sizeof(cmd), "cd stop\ncd play %i\n", e->nCDTrack);
        Cbuf_AddText(cmd);
        e = g_pCurrentDemoEntry;
    }
    if (e->nFlags & FDEMO_FADE_IN_FAST) {
        g_demoFade.duration = 0x800;      /* 0.5 s (1/4096 s units) */
        g_demoFade.holdTime = 0;
        g_demoFade.r = g_demoFade.g = g_demoFade.b = 0;
        g_demoFade.a = 255;
        g_demoFade.fadeFlags = 0;         /* FFADE_IN */
        V_ScreenFade(0, 0, &g_demoFade);
    }
    if (e->nFlags & FDEMO_FADE_IN_SLOW) {
        g_demoFade.duration = 0x2000;     /* 2 s */
        g_demoFade.holdTime = 0;
        g_demoFade.r = g_demoFade.g = g_demoFade.b = 0;
        g_demoFade.a = 255;
        g_demoFade.fadeFlags = 0;
        V_ScreenFade(0, 0, &g_demoFade);
    }
}

/* 01FFE0: CL_NextDemoSegment - moves playback to the next directory entry; 0 at the end of the demo */
int CL_NextDemoSegment(void)
{
    if (g_demoSegment >= 1 && g_pCurrentDemoEntry && (g_pCurrentDemoEntry->nFlags & FDEMO_PLAY))
        Cbuf_AddText("cd stop\n");
    g_demoSegment++;
    if (g_demoSegment >= g_demoBufferSize) {
        Host_EndGame("End of demo.\n");
        return 0;
    }
    g_pCurrentDemoEntry = &g_demoEntries[g_demoSegment];
    cls_forcetrack = g_pCurrentDemoEntry->nCDTrack;
    FS_Seek(cls_demofile, g_pCurrentDemoEntry->nOffset, 0);
    cls_demostartframe = host_framecount;
    cls_demomessages = 0;
    cls_demostarttime = CL_DemoTime();
    return 1;
}

typedef void (*weaponanimhook_t)(int *anim, int *body);
GLOBAL(weaponanimhook_t, g_pfnDemoWeaponAnimHook); /* 3785C8 (an empty function by default) */
GLOBAL(float, cl_weaponstarttime);        /* 7791E0 */
GLOBAL(int, cl_weaponsequence);           /* 7791E4 */
GLOBAL(int __attribute__((aligned(1))), cl_viewent_body); /* 778CAE: cl.viewent.curstate.body (unaligned) */
void CL_WriteDemoWeaponAnim(int anim, int body); /* 020530 */

/* 020AF0: CL_ReadDemoWeaponAnim */
void CL_ReadDemoWeaponAnim(void)
{
    int anim, body;
    FS_Read(&anim, 4, cls_demofile);
    FS_Read(&body, 4, cls_demofile);
    int a = anim, b = body;
    g_pfnDemoWeaponAnimHook(&a, &b);
    cl_weaponsequence = a;
    cl_weaponstarttime = 0;
    cl_viewent_body = b;
    if (cls_demorecording) CL_WriteDemoWeaponAnim(a, b);
}

GLOBAL(demoheader_t, g_demoHeader);       /* 7D61A0: the demo file's header */
GLOBAL(voidfn_t, g_pfnDemoStopCallback);  /* 7D6CB4 */
GLOBAL(int, g_inDemoStopCallback);        /* 7D6D4C */
GLOBAL(int, cls_td_lastframe);            /* 785584: cls.td_lastframe */
GLOBAL(int, cls_demoappending);           /* 785478 */
GLOBAL(char, cls_demofilename[260]);      /* 78547C */
int remove(const char *path);             /* 238F72 */
int rename(const char *from, const char *to); /* 22CBBB */

/* Q_strncpy, inlined by the original */
static void Demo_strncpy5(char *dest, const char *src, int count)
{
    if (*src) {
        while (count--) {
            *dest++ = *src++;
            if (!*src) break;
        }
    }
    if (count > 0) *dest = 0;
}

/* 020E30: CL_Stop_f - "stop": ends the recording (the last segment's length, time and frames; the directory; the
 * header with its offset).  An appended recording was written to <name>.dm2, which then replaces the demo. */
void CL_Stop_f(void)
{
    char name[260], tmp[256];
    if (g_demoCommandsAllowed != 1) return;
    if (!cls_demorecording) {
        Con_Printf("Not recording a demo.\n");
        return;
    }
    unsigned char c = dem_nextsection;
    FS_Write(&c, 1, cls_demofile);
    xreal rt = realtime;
    float now = F32(rt);
    float f = F32(rt - cls_demostarttime);
    FS_Write(&f, 4, cls_demofile);
    int frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demofile);
    g_inDemoStopCallback = 1;
    if (g_pfnDemoStopCallback) g_pfnDemoStopCallback();
    g_inDemoStopCallback = 0;
    int curpos = FS_Tell(cls_demofile);
    demoentry_t *e = g_pCurrentDemoEntry;
    e->nFileLength = curpos - e->nOffset;
    e->fTrackTime = (xreal)now - cls_demostarttime;
    e->nFrames = cls_demomessages;
    FS_Write(&g_demoBufferSize, 4, cls_demofile);
    for (int i = 0; i < g_demoBufferSize; i++) FS_Write(&g_demoEntries[i], sizeof(demoentry_t), cls_demofile);
    if (g_demoBuffer) free(g_demoBuffer);
    g_demoBuffer = 0;
    g_demoBufferSize = 0;
    g_demoHeader.nDirectoryOffset = curpos;
    FS_Seek(cls_demofile, 0, 0);
    FS_Write(&g_demoHeader, sizeof(g_demoHeader), cls_demofile);
    FS_Close(cls_demofile);
    cls_td_lastframe = host_framecount;
    cls_demofile = 0;
    cls_demorecording = 0;
    if (cls_demoappending) {
        Con_Printf("Replacing old demo with appended version.\n");
        Demo_strncpy5(name, cls_demofilename, 259);
        name[259] = 0;
        remove(cls_demofilename);
        COM_StripExtension(cls_demofilename, tmp);
        COM_DefaultExtension(tmp, ".dm2");
        rename(tmp, name);
    }
    Con_Printf("Completed demo\n");
}

/* 01CDB0: CL_DemoCallback - the client's demo callback, flagged while it runs */
void CL_DemoCallback(void)
{
    g_inDemoStopCallback = 1;
    if (g_pfnDemoStopCallback) g_pfnDemoStopCallback();
    g_inDemoStopCallback = 0;
}

GLOBAL(int, cls_demowaiting);             /* 785474 */
GLOBAL(int, cls_td_startframe);         /* 785588: cls.td_startframe */
GLOBAL(char, com_gamedir[260]);           /* 7481E0 */
extern unsigned char *cl_worldmodel;      /* 778A68 (chase_w4.c): cl.worldmodel, its name first */
GLOBAL(unsigned int, cl_mapCRC);          /* 7791CC */

/* 0210D0: CL_Record_f - "record <demoname> [cd track]": a new demo with the startup segment (copied from the
 * connection's startup file) and a "Playback" segment that recording continues into */
void CL_Record_f(void)
{
    char name[256], gamedir[260], mapname[260];
    int track;
    if (Cmd_Argc() < 2) {
        Con_Printf("record <demoname> <cd>\n");
        return;
    }
    if (cls_demorecording) {
        Con_Printf("Already recording.\n");
        return;
    }
    if (cls_demoplayback) {
        Con_Printf("Can't record during demo playback.\n");
        return;
    }
    if (!cls_demoheader || cls_state != 5) {
        Con_Printf("You must be in an active map spawned on a machine that allows creation of files in %s\n", com_gamedir);
        return;
    }
    int argc = Cmd_Argc();
    if (argc != 2 && argc != 3) {
        Con_Printf("record <demoname> <cd track>\n");
        return;
    }
    if (strstr(Cmd_Argv(1), "..")) {
        Con_Printf("Relative pathnames are not allowed.\n");
        return;
    }
    if (argc == 3) {
        track = Q_atoi(Cmd_Argv(2));
        Con_Printf("Forcing CD track to %i\n", track);
    } else
        track = -1;
    Q_snprintf(name, sizeof(name), "%s", Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("recording to %s.\n", name);
    cls_demofile = FS_Open(name, "wb");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open.\n");
        return;
    }
    Q_memset(&g_demoHeader, 0, sizeof(g_demoHeader));
    Demo_strncpy5(g_demoHeader.szFileStamp, "HLDEMO", 6);
    COM_FileBase((const char *)cl_worldmodel, mapname);
    Demo_strncpy5(g_demoHeader.szMapName, mapname, 259);
    g_demoHeader.szMapName[259] = 0;
    Demo_strncpy5(gamedir, com_gamedir, 259);
    gamedir[259] = 0;
    COM_FileBase(gamedir, g_demoHeader.szDllDir);
    g_demoHeader.mapCRC = cl_mapCRC;
    g_demoHeader.nDemoProtocol = 5;
    g_demoHeader.nNetProtocolVersion = 46;
    g_demoHeader.nDirectoryOffset = 0;
    FS_Write(&g_demoHeader, sizeof(g_demoHeader), cls_demofile);

    Q_memset(&g_demoBufferSize, 0, 8);    /* the entry count and the entries pointer */
    g_demoBufferSize = 2;
    g_demoBuffer = malloc(2 * sizeof(demoentry_t));
    Q_memset(g_demoBuffer, 0, g_demoBufferSize * sizeof(demoentry_t));
    demoentry_t *e = g_pCurrentDemoEntry = g_demoEntries;
    {
        const char *s = "LOADING";
        char *d = e->szDescription;
        while ((*d++ = *s++)) ;
    }
    e->nEntryType = 0;
    e->nFlags = 0;
    e->nCDTrack = track;
    e->fTrackTime = 0;
    g_pCurrentDemoEntry->nOffset = FS_Tell(cls_demofile);
    cls_demowaiting = 1;
    cls_demorecording = 1;
    FS_Tell(cls_demofile);

    /* the startup segment so far ends with a section marker */
    unsigned char c = dem_nextsection;
    FS_Write(&c, 1, cls_demoheader);
    float f = F32(realtime - cls_demostarttime);
    FS_Write(&f, 4, cls_demoheader);
    int frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demoheader);
    FS_Flush(cls_demoheader);
    int len = FS_Tell(cls_demoheader);
    FS_Seek(cls_demoheader, 0, 0);
    COM_CopyFileChunk(cls_demofile, cls_demoheader, len);
    FS_Seek(cls_demoheader, len, 0);

    cls_demostarttime = realtime;
    cls_demostartframe = host_framecount;
    cls_demomessages = 0;
    g_pCurrentDemoEntry->nFileLength = FS_Tell(cls_demofile) - g_pCurrentDemoEntry->nOffset;
    e = g_pCurrentDemoEntry = &g_demoEntries[1];
    e->nEntryType = 1;
    Q_snprintf(e->szDescription, sizeof(e->szDescription), "Playback");
    e = g_pCurrentDemoEntry;
    e->nFlags = 0;
    e->nCDTrack = track;
    e->fTrackTime = 0;
    g_pCurrentDemoEntry->nOffset = FS_Tell(cls_demofile);
    c = dem_read;
    FS_Write(&c, 1, cls_demofile);
    f = F32(realtime - cls_demostarttime);
    FS_Write(&f, 4, cls_demofile);
    frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demofile);
    cls_td_startframe = host_framecount;
    cls_td_lastframe = -1;
    cls_demoappending = 0;
    CL_DemoCallback();
}

extern int g_demoPlayerActive;            /* 438A20 (cl_demo_w4.c) */
GLOBAL(int, cls_demonum);                 /* 785250: -1 stops the demo loop */
GLOBAL(float, cls_demoplaystart);         /* 785248: realtime when playback started */
GLOBAL(int, cls_demoplayframe);           /* 78524C */
GLOBAL(int, cls_td_unk[2]);               /* 785788 */
GLOBAL(unsigned char, cls_netchan[1]);    /* 7812E8: cls.netchan */
GLOBAL(netadr_t, net_from);               /* 6BA5E0 */
GLOBAL(unsigned char, g_netLagData[1]);   /* 448AC8 */
GLOBAL(int, g_netThreaded[2]);            /* 551E14: both set when networking runs on a thread */
GLOBAL(unsigned char, g_netCritSec[1]);   /* 6BA5C0 */
typedef void (__attribute__((stdcall)) *critsecfn_t)(void *cs);
#ifdef DECOMP_TEST
GLOBAL(critsecfn_t, pRtlEnterCriticalSection); /* 3210C0 (import) */
GLOBAL(critsecfn_t, pRtlLeaveCriticalSection); /* 3210C4 (import) */
#else
/* the Vita: the import slots hold Xbox addresses; call the native critical sections */
void EnterCriticalSection(void *cs);
void LeaveCriticalSection(void *cs);
#define pRtlEnterCriticalSection EnterCriticalSection
#define pRtlLeaveCriticalSection LeaveCriticalSection
#endif

/* 021690: CL_PlayDemo_f - "playdemo <demoname> [replayspeed]" */
void CL_PlayDemo_f(void)
{
    char name[256];
    if (g_demoCommandsAllowed != 1) return;
    if (Cmd_Argc() != 2 && Cmd_Argc() != 3) {
        Con_Printf("playdemo <demoname> <replayspeed>: plays a demo\n");
        Con_Printf("replayspeed == 1.0 default\n");
        return;
    }
    g_demoSpeed = 1.0f;
    if (Cmd_Argc() == 3) {
        xreal s = Q_atof(Cmd_Argv(2));
        g_demoSpeed = s;
        if (!(s > 0.001)) g_demoSpeed = 1.0f;
        Con_Printf("Playdemo:  Time scale %f\n", (double)g_demoSpeed);
    }
    CL_Disconnect();
    g_demoPlayerActive = 0;
    Demo_strncpy5(name, Cmd_Argv(1), 251);
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Playing demo from %s.\n", name);
    cls_demofile = FS_Open(name, "rb");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open.\n");
        cls_demonum = -1;
        return;
    }
    FS_Read(&g_demoHeader, sizeof(g_demoHeader), cls_demofile);
    if (Demo_StampDiffers(g_demoHeader.szFileStamp)) {
        Con_Printf("%s is not a demo file\n", name);
        FS_Close(cls_demofile);
        cls_demofile = 0;
        cls_demonum = -1;
        return;
    }
    if (g_demoHeader.nNetProtocolVersion != 46 || g_demoHeader.nDemoProtocol != 5)
        Con_Printf("WARNING! demo protocol outdated.\nDemo file protocols %i:%i, Engine protocol is at %i:%i\n",
            g_demoHeader.nNetProtocolVersion, g_demoHeader.nDemoProtocol, 46, 5);
    FS_Seek(cls_demofile, g_demoHeader.nDirectoryOffset, 0);
    FS_Read(&g_demoBufferSize, 4, cls_demofile);
    if (g_demoBufferSize < 1 || g_demoBufferSize > 1024) {
        Con_Printf("ERROR: demo had bogus # of directory entries:  %i\n", g_demoBufferSize);
        FS_Close(cls_demofile);
        cls_demofile = 0;
        cls_demonum = -1;
        CL_Disconnect();
        return;
    }
    g_demoBuffer = malloc(g_demoBufferSize * sizeof(demoentry_t));
    FS_Read(g_demoBuffer, g_demoBufferSize * sizeof(demoentry_t), cls_demofile);
    g_pCurrentDemoEntry = g_demoEntries;
    g_demoSegment = 0;
    FS_Seek(cls_demofile, g_pCurrentDemoEntry->nOffset, 0);
    cls_demostarttime = (xreal)g_demoSpeed * realtime;
    cls_forcetrack = g_pCurrentDemoEntry->nCDTrack;
    cls_demostartframe = host_framecount;
    cls_td_unk[0] = 0;
    cls_td_unk[1] = 0;
    cls_demoplayback = 1;
    cls_state = 3;                        /* ca_connected */
    Netchan_Setup(cls_netchan, 0, net_from, -1, &cls_state, CL_GetFragmentSize);
    if (g_netThreaded[0] && g_netThreaded[1]) pRtlEnterCriticalSection(g_netCritSec);
    NET_ClearLagData(g_netLagData);
    if (g_netThreaded[0] && g_netThreaded[1]) pRtlLeaveCriticalSection(g_netCritSec);
    cls_demomessages = 0;
    cls_demoplaystart = realtime;
    cls_demoplayframe = -1;
}

extern IDemoPlayer *g_pDemoPlayer;        /* 438A24 (cl_demo_w4.c) */

/* 021B00: CL_DemPlay_f - "dem_play" */
void CL_DemPlay_f(void)
{
    if (!g_pDemoPlayer || !g_demoPlayerActive) {
        Con_Printf("Not viewing a demo.\n");
        return;
    }
    g_pDemoPlayer->vtbl->SetPaused(g_pDemoPlayer, 0);
}

/* 021B30: CL_DemPause_f - "dem_pause" */
void CL_DemPause_f(void)
{
    if (!g_pDemoPlayer || !g_demoPlayerActive) {
        Con_Printf("Not viewing a demo.\n");
        return;
    }
    g_pDemoPlayer->vtbl->SetPaused(g_pDemoPlayer, 1);
}

/* 021B60: CL_DemSpeed_f - "dem_speed <replayspeed>" */
void CL_DemSpeed_f(void)
{
    if (!g_pDemoPlayer || !g_demoPlayerActive) {
        Con_Printf("Not viewing a demo.\n");
        return;
    }
    if (Cmd_Argc() != 2) {
        Con_Printf("dem_speed <replayspeed>\n");
        return;
    }
    const char *s = Cmd_Argv(1);
    if (g_pDemoPlayer) g_pDemoPlayer->vtbl->SetTimeScale(g_pDemoPlayer, Q_atof(s));
}

/* 021BF0: CL_DemStart_f - "dem_start" and "dem_back": nothing in this build beyond the check */
void CL_DemStart_f(void)
{
    if (!g_pDemoPlayer || !g_demoPlayerActive) Con_Printf("Not viewing a demo.\n");
}

/* 021C10: CL_ViewDemo_f - "viewdemo <demoname>": plays a demo through the demo player */
void CL_ViewDemo_f(void)
{
    char name[260];
    if (g_demoCommandsAllowed != 1) return;
    g_demoPlayerActive = 1;
    if (!g_pDemoPlayer) {
        Con_Printf("viewdemo not available.\n");
        return;
    }
    if (Cmd_Argc() != 2) {
        Con_Printf("viewdemo <demoname> : shows a demo\n");
        return;
    }
    CL_Disconnect();
    COM_FileBase(com_gamedir, name);
    Q_strcat(name, "\\");
    Q_strcat(name, Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Playing demo from %s.\n", name);
    if (!g_pDemoPlayer || !(char)g_pDemoPlayer->vtbl->LoadGame(g_pDemoPlayer, name, 0)) {
        Con_Printf("Playdemo: couldn't load demo %s.\n", name);
        cls_demonum = -1;
        return;
    }
    cls_demoplayback = 1;
    cls_state = 3;                        /* ca_connected */
    cls_td_unk[0] = 0;
    cls_td_unk[1] = 0;
    Netchan_Setup(cls_netchan, 0, net_from, -1, &cls_state, CL_GetFragmentSize);
    if (g_netThreaded[0] && g_netThreaded[1]) pRtlEnterCriticalSection(g_netCritSec);
    NET_ClearLagData(g_netLagData);
    if (g_netThreaded[0] && g_netThreaded[1]) pRtlLeaveCriticalSection(g_netCritSec);
    cls_demoplayframe = -1;
    cls_demoplaystart = realtime;
}

GLOBAL(float, cls_td_starttime);          /* 78558C */

/* 021E20: CL_FinishTimeDemo */
void CL_FinishTimeDemo(void)
{
    int frames = host_framecount - cls_td_startframe - 1;
    xreal time = realtime - (xreal)cls_td_starttime;
    cls_timedemo = 0;
    if (time == 0.0f) time = 1.0f;
    Con_Printf("%i frames %5.3f seconds %5.3f fps\n", frames, (double)time, (double)(frames / time));
}

/* 021E80: CL_TimeDemo_f - "timedemo <demoname>" */
void CL_TimeDemo_f(void)
{
    if (g_demoCommandsAllowed != 1) return;
    if (Cmd_Argc() != 2) {
        Con_Printf("timedemo <demoname>: gets demo speeds\n");
        return;
    }
    CL_PlayDemo_f();
    cls_td_starttime = realtime;
    cls_timedemo = 1;
    cls_td_startframe = host_framecount;
    cls_td_lastframe = -1;
}

GLOBAL(int, gg_min);                      /* 7D63C0: lowest per-second frame count */
GLOBAL(int, gg_max);                      /* 7D63C4 */
GLOBAL(int, gg_lastframe);                /* 7D63C8 */
GLOBAL(int, gg_numseconds);               /* 7D67B4 */
GLOBAL(float, gg_secondstart);            /* 7D65E0 */
GLOBAL(int, gg_fps[1]);                   /* 7D67E0: frames of each second */

/* 021EE0: CL_GG_f - "gg <demoname>": Game Gauge 99, a timedemo that keeps per-second frame counts */
void CL_GG_f(void)
{
    if (g_demoCommandsAllowed != 1) return;
    if (Cmd_Argc() != 2) {
        Con_Printf("gg <demoname> : Game Gauge 99\n");
        return;
    }
    CL_PlayDemo_f();
    cvar_t *v = Cvar_FindVar("cl_gg");
    if (v) Cvar_DirectSet(v, "1");
    cls_td_starttime = realtime;
    gg_max = 0;
    gg_min = 0x7FFFFFFF;
    gg_lastframe = host_framecount;
    gg_numseconds = 0;
    gg_secondstart = 0;
    cls_timedemo = 1;
    cls_td_startframe = host_framecount;
    cls_td_lastframe = -1;
}

GLOBAL(char, gpszVersionString[32]);      /* 7481C0 */
GLOBAL(int, giActive);                    /* 5EF7A0: DLL_ACTIVE 1, DLL_RESTART 2, DLL_CLOSE 3 */
GLOBAL(int, giStateInfo);                 /* 551F98 */

/* 021F90: CL_WriteFpsLog - the Game Gauge result, to the console and fps.txt; then quits unless -noquit */
void CL_WriteFpsLog(void)
{
    cvar_t *v = Cvar_FindVar("cl_gg");
    if (v) Cvar_DirectSet(v, "0");
    int frames = host_framecount - cls_td_startframe - 1;
    xreal time = realtime - (xreal)cls_td_starttime;
    if (time == 0.0f) time = 1.0f;
    float fps = F32(frames / time);
    Con_Printf("%5.2f Half-Life v%s\n", (double)fps, gpszVersionString);
    Con_Printf("%d Min\n", gg_min);
    Con_Printf("%d Max\n", gg_max);
    for (int i = 0; i < gg_numseconds; i++) Con_Printf("%d Second %d\n", gg_fps[i], i + 1);
    FileHandle_t f = FS_Open("fps.txt", "w");
    FS_FPrintf(f, "%5.2f Half-Life v%s\n", (double)fps, gpszVersionString);
    FS_FPrintf(f, "%d Min\n", gg_min);
    FS_FPrintf(f, "%d Max\n", gg_max);
    for (int i = 0; i < gg_numseconds; i++) FS_FPrintf(f, "%d Second %d\n", gg_fps[i], i + 1);
    FS_Close(f);
    if (COM_CheckParm("-noquit")) return;
    if (Cmd_Argc() == 1) {
        giActive = 3;
        if (cls_state) CL_Disconnect();
        Host_ShutdownServer(0);
        giActive = 3;
    } else {
        giActive = 2;
        giStateInfo = 4;
    }
}

GLOBAL(float, g_ggRestart);               /* 6CE408: nonzero restarts the timedemo counters each second */

/* 022170: CL_GGSpeeds - Game Gauge: once a second, the frames of that second (min, max, up to 300 seconds) */
void CL_GGSpeeds(float time)
{
    if (gg_secondstart == 0.0f) {
        gg_secondstart = time;
        return;
    }
    if ((xreal)time - gg_secondstart < 1.0f) return;
    if (g_ggRestart == 0.0f) {
        int frames = host_framecount - gg_lastframe;
        if (frames > gg_max) gg_max = frames;
        if (frames < gg_min) gg_min = frames;
        if (gg_numseconds < 300) gg_fps[gg_numseconds++] = frames;
    } else {
        cls_td_startframe = host_framecount;
        cls_td_starttime = realtime;
    }
    gg_lastframe = host_framecount;
    gg_secondstart = time;
}

/* 022240: Demo_WriteBuffer - client data into the demo being recorded (demo_api_t.WriteBuffer) */
void Demo_WriteBuffer(int size, unsigned char *buffer)
{
    if (!cls_demorecording || !cls_demofile || size < 0) return;
    unsigned char c = dem_demobuffer;
    FS_Write(&c, 1, cls_demofile);
    float f = F32(realtime - cls_demostarttime);
    FS_Write(&f, 4, cls_demofile);
    int frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demofile);
    FS_Write(&size, 4, cls_demofile);
    FS_Write(buffer, size, cls_demofile);
}

typedef void (*demobufferfn_t)(int size, unsigned char *buffer);
GLOBAL(demobufferfn_t, g_pfnDemoReadBuffer); /* 7D6D18: the client's Demo_ReadBuffer */

/* 022310: CL_ReadDemoBuffer - client data from the demo, handed to the client */
void CL_ReadDemoBuffer(void)
{
    unsigned char buffer[0x8000];
    int size;
    for (int i = 0; i < 0x2000; i++) ((unsigned int *)buffer)[i] = 0;
    FS_Read(&size, 4, cls_demofile);
    FS_Read(buffer, size, cls_demofile);
    g_inDemoStopCallback = 1;
    if (g_pfnDemoReadBuffer) g_pfnDemoReadBuffer(size, buffer);
    g_inDemoStopCallback = 0;
}

/* 0223B0: Demo_IsRecording */
int Demo_IsRecording(void) { return cls_demorecording != 0; }
/* 0223C0: Demo_IsPlayingback */
int Demo_IsPlayingback(void) { return cls_demoplayback != 0; }
/* 0223D0: Demo_IsTimeDemo */
int Demo_IsTimeDemo(void) { return cls_timedemo != 0; }

typedef int (*democlientdatafn_t)(unsigned char *cdata, float time);
GLOBAL(democlientdatafn_t, g_pfnDemoClientData); /* 7D6CB0 */
GLOBAL(double, cl_time);                  /* 74A290: cl.time */
GLOBAL(float, cl_viewangles5[3]);         /* 74A120: cl.viewangles */
GLOBAL(float, scr_fov_value);             /* 377668: the fov cvar's value */

/* 01CD40: CL_DemoClientData (esi = cdata) - a recorded client data block (origin, viewangles, weapons, fov): the
 * client may take it, else the view angles and fov are set from it */
void CL_DemoClientData(unsigned char *cdata)
{
    g_inDemoStopCallback = 1;
    if (g_pfnDemoClientData && g_pfnDemoClientData(cdata, cl_time)) {
        g_inDemoStopCallback = 0;
        if (cls_td_unk[1]) return;
        cl_viewangles5[0] = ((float *)cdata)[3];
        cl_viewangles5[1] = ((float *)cdata)[4];
        cl_viewangles5[2] = ((float *)cdata)[5];
        scr_fov_value = ((float *)cdata)[7];
        return;
    }
    g_inDemoStopCallback = 0;
}

GLOBAL(sizebuf_t, net_message);           /* 6BA580 */
GLOBAL(int, sv_active);                   /* 5EF7C0: sv.active */
GLOBAL(int, g_demoLastMessageFrame);      /* 55186C: a timedemo reads one message a frame */
GLOBAL(int, g_demoFadeOutStarted);        /* 551868 */
void CL_ReadDemoInfo(float time);         /* 0202B0 */
void CL_ReadDemoSequenceOrPlayer(void);   /* 0201D0 */
void CL_ReadDemoEvent(void);              /* 020A50 */
void CL_ReadDemoSound(void);              /* 020830 */

static void Demo_FadeOut(int duration)
{
    g_demoFadeOutStarted = 1;
    g_demoFade.duration = duration;
    g_demoFade.holdTime = 0x199;          /* 0.1 s */
    g_demoFade.r = g_demoFade.g = g_demoFade.b = 0;
    g_demoFade.a = 255;
    g_demoFade.fadeFlags = 1;             /* FFADE_OUT */
    V_ScreenFade(0, 0, &g_demoFade);
}

/* 0223E0: CL_ReadDemoMessage - the demo's commands up to the next network message whose time has come; that message
 * goes into net_message (returns 1).  0 when it must wait (the read position goes back) or the demo ended. */
int CL_ReadDemoMessage(void)
{
    unsigned char msgbuf[0x10000];
    unsigned char cmd, cdata[32];
    char cmdbuf[64];
    float f, elapsed;
    int frame, msglen = 0;
    if (!cls_demofile) {
        cls_demoplayback = 0;
        CL_Disconnect();
        if (sv_active) Host_ShutdownServer(0);
        Con_Printf("Tried to read a demo message with no demo file\n");
        return 0;
    }
    for (;;) {
        int curpos = FS_Tell(cls_demofile);
        net_message.cursize = 0;
        FS_Read(&cmd, 1, cls_demofile);
        FS_Read(&f, 4, cls_demofile);
        FS_Read(&frame, 4, cls_demofile);
        xreal t = CL_DemoTime();
        elapsed = F32(t - cls_demostarttime);
        int wait = !cls_timedemo && f >= elapsed;
        if (cmd != 0 && cmd != dem_nextsection && wait) {
            FS_Seek(cls_demofile, curpos, 0);
            return 0;
        }
        if (cmd == dem_read) {
            cls_demostarttime = t;
            cls_demostartframe = host_framecount;
            continue;
        }
        if (cmd == dem_nextsection) {
            if (CL_NextDemoSegment()) continue;
            break;
        }
        if (cmd == dem_cmd) {
            FS_Read(cmdbuf, 64, cls_demofile);
            Cbuf_AddText(cmdbuf);
            Cbuf_AddText("\n");
            continue;
        }
        if (cmd == dem_clientdata) {
            FS_Read(cdata, 32, cls_demofile);
            CL_DemoClientData(cdata);
            scr_fov_value = ((float *)cdata)[7];
            continue;
        }
        if (cmd == dem_event) { CL_ReadDemoEvent(); continue; }
        if (cmd == dem_weaponanim) { CL_ReadDemoWeaponAnim(); continue; }
        if (cmd == dem_sound) { CL_ReadDemoSound(); continue; }
        if (cmd == dem_demobuffer) { CL_ReadDemoBuffer(); continue; }
        break;                            /* 0, dem_norewind and anything else: a network message */
    }

    if (cls_timedemo && g_demoLastMessageFrame == host_framecount) {
        FS_Seek(cls_demofile, FS_Tell(cls_demofile) - 9, 0);
        return 0;
    }
    g_demoLastMessageFrame = host_framecount;
    if (host_framecount == cls_td_startframe + 1) cls_td_starttime = realtime;
    demoentry_t *e;
    if (g_demoSegment) {
        if (!cls_demomessages) CL_DemoSegmentEffects();
        if (g_demoSegment && cls_demomessages == 1) {
            e = g_pCurrentDemoEntry;
            g_demoFadeOutStarted = 0;
            if (e->nFlags & FDEMO_TITLE) {
                TextMessage_SetDemoMessage(e->szDescription, 0.01f, 1.0f, 2.0f);
                CL_HudMessage("__DEMOMESSAGE__");
                e = g_pCurrentDemoEntry;
            }
            if (!cls_timedemo) cls_demostarttime = CL_DemoTime();
        } else
            e = g_pCurrentDemoEntry;
    } else
        e = g_pCurrentDemoEntry;
    cls_demomessages++;
    if (g_demoSegment && !g_demoFadeOutStarted) {
        if ((e->nFlags & FDEMO_FADE_OUT_FAST) && e->fTrackTime + 0.02 <= elapsed + 0.5) Demo_FadeOut(0x800);
        if ((e->nFlags & FDEMO_FADE_OUT_SLOW) && !g_demoFadeOutStarted && e->fTrackTime + 0.02 <= elapsed + 2.0)
            Demo_FadeOut(0x2000);
    }
    CL_ReadDemoInfo(elapsed);
    CL_ReadDemoSequenceOrPlayer();
    if (FS_Read(&msglen, 4, cls_demofile) != 4) {
        Host_EndGame("Bad demo length.\n");
        return 0;
    }
    if (msglen < 0) {
        Host_EndGame("Demo message length < 0.\n");
        return 0;
    }
    if (msglen > 0x10000) {
        Host_EndGame("Demo message > MAX_POSSIBLE_MSG");
        return 0;
    }
    if (msglen > 0 && FS_Read(msgbuf, msglen, cls_demofile) != msglen) {
        Host_EndGame("Error reading demo message data.\n");
        return 0;
    }
    Q_memcpy(net_message.data, msgbuf, msglen);
    net_message.cursize = msglen;
    return 1;
}

typedef int (FS_THISCALL *dpreadmsg_t)(IDemoPlayer *p, unsigned char *data, int maxsize);
typedef void (FS_THISCALL *dpgetseq_t)(IDemoPlayer *p, int *, int *, int *, int *, int *, int *, int *);
extern int cls_netchan_sequences[7];      /* 781320 (cl_demo_w4.c) */

/* 022940: CL_GetDemoMessage - the next demo message, from the demo player when one is active */
int CL_GetDemoMessage(void)
{
    if (!g_pDemoPlayer || !g_demoPlayerActive) return CL_ReadDemoMessage();
    int n = ((dpreadmsg_t)((void *const *)g_pDemoPlayer->vtbl)[0x94 / 4])(g_pDemoPlayer, net_message.data, net_message.maxsize);
    net_message.cursize = n;
    if (!n) return 0;
    if (g_pDemoPlayer)
        ((dpgetseq_t)((void *const *)g_pDemoPlayer->vtbl)[0x98 / 4])(g_pDemoPlayer, &cls_netchan_sequences[0],
            &cls_netchan_sequences[1], &cls_netchan_sequences[2], &cls_netchan_sequences[3], &cls_netchan_sequences[4],
            &cls_netchan_sequences[5], &cls_netchan_sequences[6]);
    return 1;
}
