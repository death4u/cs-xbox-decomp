/* cl_demo_w41.c - the demo editing commands (cl_demo.c 0x01E2C0..0x01FB60), agent w41 (with cl_demo_w5.h's types) */
#include <stddef.h>
#include "cl_demo_w5.h"

typedef void (*w41_voidfn_t)(void);
GLOBAL(w41_voidfn_t, g_pfnCmdArgcHook);   /* 378558 */
GLOBAL(int, cmd_argc);                    /* 4253E8 */
GLOBAL(int, g_demoCommandsAllowed);       /* 748648 */
GLOBAL(demoentry_t *, g_pCurrentDemoEntry); /* 55185C */
GLOBAL(int, g_demoSegment);               /* 7D6190 */
GLOBAL(demoheader_t, g_demoHeader);       /* 7D61A0 */
GLOBAL(int, cls_td_lastframe);            /* 785584 */
GLOBAL(int, cls_td_startframe);           /* 785588 */
GLOBAL(int, cls_demoappending);           /* 785478 */
GLOBAL(int, cls_demowaiting);             /* 785474 */
GLOBAL(char, cls_demofilename[260]);      /* 78547C */
GLOBAL(char, com_gamedir[]);              /* 7481E0 */
GLOBAL(char *, cl_worldmodel);            /* 778A68: model_t * (its name first) */
int remove(const char *path);             /* 238F72 */
#ifdef DECOMP_TEST
#define CL_DemoCallback w41o_CL_DemoCallback
#endif
void CL_DemoCallback(void);               /* 01CDB0 */
#define DEM_NOREWIND_W41 2

void CL_AppendDemo_f(void);

/* 01E2C0: CL_AppendDemo_f - "appenddemo <name> [cd track]": copies the demo to <name>.dm2 and records a new segment
 * at its end (CL_Stop_f then replaces the demo with it) */
void CL_AppendDemo_f(void)
{
    char name[256], tmpname[256], mapname[256];
    int argc, track, size, i;
    FileHandle_t f;
    unsigned char c;
    float t;
    int frame;
    const char *s;
    char *d;

    if (g_demoCommandsAllowed != 1)
        return;
    if (cls_demorecording || cls_demoplayback) {
        Con_Printf("Appenddemo only available when not running or recording a demo.\n");
        return;
    }
    if (cls_state != 5) {
        Con_Printf("You must be in an active map spawned on a machine that allows creation of files in %s\n", com_gamedir);
        return;
    }
    g_pfnCmdArgcHook();
    argc = cmd_argc;
    if (argc != 2 && argc != 3) {
        Con_Printf("appenddemo <demoname> <cd track>\n");
        return;
    }
    if (strstr(Cmd_Argv(1), "..")) {
        Con_Printf("Relative pathnames are not allowed.\n");
        return;
    }
    if (argc == 3) {
        track = Q_atoi(Cmd_Argv(2));
        Con_Printf("Forcing CD track to %i\n", track);
    } else {
        track = -1;
    }
    Q_snprintf(name, sizeof(name), "%s", Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Appending to demo %s.\n", name);
    /* Q_strncpy(cls.demofilename, name, 255), inlined */
    d = cls_demofilename;
    s = name;
    i = 255;
    if (*s) {
        while (i--) {
            *d++ = *s++;
            if (!*s)
                break;
        }
    }
    if (i > 0)
        *d = 0;
    cls_demofilename[255] = 0;
    f = FS_Open(name, "rb");
    if (!f) {
        Con_Printf("Error:  couldn't open demo file %s for appending.\n", name);
        return;
    }
    COM_StripExtension(name, tmpname);
    COM_DefaultExtension(tmpname, ".dm2");
    cls_demofile = FS_Open(tmpname, "w+b");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return;
    }
    FS_Seek(f, 0, 2);
    size = FS_Tell(f);
    FS_Seek(f, 0, 0);
    FS_Seek(cls_demofile, 0, 0);
    COM_CopyFileChunk(cls_demofile, f, size);
    FS_Close(f);
    FS_Seek(cls_demofile, 0, 0);
    FS_Read(&g_demoHeader, sizeof(g_demoHeader), cls_demofile);
    for (i = 0; i < 6; i++) {
        if (g_demoHeader.szFileStamp[i] != "HLDEMO"[i]) {
            Con_Printf("%s is not a demo file\n", name);
            goto fail;
        }
        if (!g_demoHeader.szFileStamp[i])
            break;
    }
    COM_FileBase(cl_worldmodel, mapname);
    if (Q_strcmp(g_demoHeader.szMapName, mapname)) {
        Con_Printf("%s was recorded on a different map, cannot append.\n", name);
        goto fail;
    }
    if (g_demoHeader.nNetProtocolVersion != 46 || g_demoHeader.nDemoProtocol != 5) {
        Con_Printf("ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
                   g_demoHeader.nNetProtocolVersion, g_demoHeader.nDemoProtocol, 46, 5);
        goto fail;
    }
    FS_Seek(cls_demofile, g_demoHeader.nDirectoryOffset, 0);
    FS_Read(&g_demoBufferSize, 4, cls_demofile);
    if (g_demoBufferSize < 1 || g_demoBufferSize > 1024) {
        Con_Printf("ERROR: demo had bogus # of directory entries:  %i\n", g_demoBufferSize);
        FS_Close(cls_demofile);
        cls_demofile = 0;
        return;
    }
    g_demoBuffer = malloc((g_demoBufferSize + 1) * sizeof(demoentry_t));
    FS_Read(g_demoBuffer, g_demoBufferSize * sizeof(demoentry_t), cls_demofile);
    g_demoSegment = g_demoBufferSize;
    g_pCurrentDemoEntry = &g_demoEntries[g_demoBufferSize];
    g_demoBufferSize++;
    Q_memset(g_pCurrentDemoEntry, 0, sizeof(demoentry_t));
    FS_Seek(cls_demofile, g_demoHeader.nDirectoryOffset, 0);
    g_pCurrentDemoEntry->nEntryType = 1;
    Q_snprintf(g_pCurrentDemoEntry->szDescription, sizeof(g_pCurrentDemoEntry->szDescription), "Playback '%i'",
               g_demoBufferSize - 1);
    g_pCurrentDemoEntry->nFlags = 0;
    g_pCurrentDemoEntry->nCDTrack = track;
    g_pCurrentDemoEntry->fTrackTime = 0;
    g_pCurrentDemoEntry->nOffset = FS_Tell(cls_demofile);
    cls_demostarttime = (float)realtime;
    cls_demostartframe = host_framecount;
    cls_demomessages = 0;
    c = DEM_NOREWIND_W41;
    FS_Write(&c, 1, cls_demofile);
    t = F32(realtime - cls_demostarttime);
    FS_Write(&t, 4, cls_demofile);
    frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demofile);
    cls_demowaiting = 1;
    cls_demorecording = 1;
    cls_td_startframe = host_framecount;
    cls_td_lastframe = -1;
    cls_demoappending = 1;
    CL_DemoCallback();
    return;
fail:
    remove(tmpname);
    FS_Close(cls_demofile);
    cls_demofile = 0;
}

/* the demo file's header from f: 0 (and an error printed) unless it is a version 5 demo of protocol 46 */
static int w41_checkheader(FileHandle_t f, const char *name)
{
    int i;

    FS_Read(&g_demoHeader, sizeof(g_demoHeader), f);
    for (i = 0; i < 6; i++) {
        if (g_demoHeader.szFileStamp[i] != "HLDEMO"[i]) {
            Con_Printf("%s is not a demo file\n", name);
            return 0;
        }
        if (!g_demoHeader.szFileStamp[i])
            break;
    }
    if (g_demoHeader.nNetProtocolVersion != 46 || g_demoHeader.nDemoProtocol != 5) {
        Con_Printf("ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
                   g_demoHeader.nNetProtocolVersion, g_demoHeader.nDemoProtocol, 46, 5);
        return 0;
    }
    return 1;
}

/* Q_strncpy(dest, src, 255), inlined by the original, and the terminator at 255 */
static void w41_strncpy255(char *dest, const char *src)
{
    int i = 255;
    char *d = dest;

    if (*src) {
        while (i--) {
            *d++ = *src++;
            if (!*src)
                break;
        }
    }
    if (i > 0)
        *d = 0;
    dest[255] = 0;
}

int rename(const char *from, const char *to); /* 22CBBB */

/* 01E8E0: CL_SwapDemo_f - "swapdemo <name> <seg#> <seg#>": exchanges two directory entries (through <name>.dm2,
 * which then replaces the demo) */
void CL_SwapDemo_f(void)
{
    char name[256], tmpname[256], filename[256];
    demoentry_t e;
    int seg1, seg2, size, i;
    FileHandle_t f;

    if (g_demoCommandsAllowed != 1)
        return;
    if (cls_demorecording || cls_demoplayback) {
        Con_Printf("Swapdemo only available when not running or recording a demo.\n");
        return;
    }
    g_pfnCmdArgcHook();
    if (cmd_argc != 4) {
        Con_Printf("Swapdemo <demoname> <seg#> <seg#>\nSwaps segments, segment 1 cannot be moved\n");
        return;
    }
    if (strstr(Cmd_Argv(1), "..")) {
        Con_Printf("Relative pathnames are not allowed.\n");
        return;
    }
    seg1 = Q_atoi(Cmd_Argv(2));
    if (seg1 <= 1) {
        Con_Printf("Cannot swap the STARTUP segment.\n");
        return;
    }
    seg2 = Q_atoi(Cmd_Argv(3));
    Q_snprintf(name, sizeof(name), "%s", Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Swapping segment %i for %i from demo %s.\n", seg1, seg2, name);
    w41_strncpy255(filename, name);
    f = FS_Open(filename, "rb");
    if (!f) {
        Con_Printf("Error:  couldn't open demo file %s for swapping.\n", name);
        return;
    }
    COM_StripExtension(name, tmpname);
    COM_DefaultExtension(tmpname, ".dm2");
    cls_demofile = FS_Open(tmpname, "w+b");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return;
    }
    FS_Seek(f, 0, 2);
    size = FS_Tell(f);
    FS_Seek(f, 0, 0);
    FS_Seek(cls_demofile, 0, 0);
    COM_CopyFileChunk(cls_demofile, f, size);
    FS_Seek(f, 0, 0);
    FS_Seek(cls_demofile, 0, 0);
    if (!w41_checkheader(f, name))
        goto fail;
    FS_Seek(f, g_demoHeader.nDirectoryOffset, 0);
    FS_Read(&g_demoBufferSize, 4, f);
    if (g_demoBufferSize < 1 || g_demoBufferSize > 1024) {
        Con_Printf("ERROR: demo had bogus # of directory entries:  %i\n", g_demoBufferSize);
        goto fail;
    }
    g_demoBuffer = malloc(g_demoBufferSize * sizeof(demoentry_t));
    FS_Read(g_demoBuffer, g_demoBufferSize * sizeof(demoentry_t), f);
    e = g_demoEntries[seg1 - 1];
    g_demoEntries[seg1 - 1] = g_demoEntries[seg2 - 1];
    g_demoEntries[seg2 - 1] = e;
    FS_Seek(cls_demofile, g_demoHeader.nDirectoryOffset, 0);
    FS_Write(&g_demoBufferSize, 4, cls_demofile);
    for (i = 0; i < g_demoBufferSize; i++)
        FS_Write(&g_demoEntries[i], sizeof(demoentry_t), cls_demofile);
    FS_Close(cls_demofile);
    cls_demofile = 0;
    FS_Close(f);
    Con_Printf("Replacing old demo with edited version.\n");
    remove(filename);
    rename(tmpname, filename);
    free(g_demoBuffer);
    g_demoBuffer = 0;
    g_demoBufferSize = 0;
    return;
fail:
    FS_Close(cls_demofile);
    FS_Close(f);
    remove(tmpname);
    cls_demofile = 0;
}

/* the demo file name and its .dm2 copy: f (the demo) and cls.demofile (the copy) open at their start, the copy holding
 * the whole demo; 0 (with what failed printed) if a file could not be opened */
static int w41_opencopy(const char *name, char *filename, char *tmpname, FileHandle_t *pf, const char *what)
{
    FileHandle_t f;
    int size;

    w41_strncpy255(filename, name);
    f = FS_Open(filename, "rb");
    if (!f) {
        Con_Printf(what, name);
        return 0;
    }
    COM_StripExtension(name, tmpname);
    COM_DefaultExtension(tmpname, ".dm2");
    cls_demofile = FS_Open(tmpname, "w+b");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return 0;
    }
    FS_Seek(f, 0, 2);
    size = FS_Tell(f);
    FS_Seek(f, 0, 0);
    FS_Seek(cls_demofile, 0, 0);
    COM_CopyFileChunk(cls_demofile, f, size);
    FS_Seek(f, 0, 0);
    FS_Seek(cls_demofile, 0, 0);
    *pf = f;
    return 1;
}

/* the edited directory into the copy, which then replaces the demo */
static void w41_writedirectory(FileHandle_t f, const char *filename, const char *tmpname)
{
    int i;

    FS_Seek(cls_demofile, g_demoHeader.nDirectoryOffset, 0);
    FS_Write(&g_demoBufferSize, 4, cls_demofile);
    for (i = 0; i < g_demoBufferSize; i++)
        FS_Write(&g_demoEntries[i], sizeof(demoentry_t), cls_demofile);
    FS_Close(cls_demofile);
    cls_demofile = 0;
    FS_Close(f);
    Con_Printf("Replacing old demo with edited version.\n");
    remove(filename);
    rename(tmpname, filename);
    free(g_demoBuffer);
    g_demoBuffer = 0;
    g_demoBufferSize = 0;
}

/* an argument of setdemoinfo: NULL when there is none */
static const char *w41_arg(int i)
{
    const char *s = Cmd_Argv(i);

    return s && *s ? s : NULL;
}

/* 01EE20: CL_SetDemoInfo_f - "setdemoinfo <name> <seg#> <info ...>": a segment's title, cd track and fades */
void CL_SetDemoInfo_f(void)
{
    char name[256], tmpname[256], filename[256];
    int seg, i;
    FileHandle_t f;
    demoentry_t *e;
    const char *s;
    char *d;

    if (g_demoCommandsAllowed != 1)
        return;
    if (cls_demorecording || cls_demoplayback) {
        Con_Printf("Setdemoinfo only available when not running or recording a demo.\n");
        return;
    }
    g_pfnCmdArgcHook();
    if (cmd_argc < 3) {
        Con_Printf("Setdemoinfo <demoname> <seg#> <info ...>\n");
        Con_Printf("   title \"text\"\n");
        Con_Printf("   play tracknum\n");
        Con_Printf("   fade <in | out> <fast | slow>\n\n");
        Con_Printf("Use -option to disable, e.g., -title\n");
        return;
    }
    if (strstr(Cmd_Argv(1), "..")) {
        Con_Printf("Relative pathnames are not allowed.\n");
        return;
    }
    seg = Q_atoi(Cmd_Argv(2));
    if (seg <= 1) {
        Con_Printf("Cannot Setdemoinfo the STARTUP segment.\n");
        return;
    }
    Q_snprintf(name, sizeof(name), "%s", Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Setting info for segment %i in demo %s.\n", seg, name);
    if (!w41_opencopy(name, filename, tmpname, &f, "Error:  couldn't open demo file %s for Setdemoinfo.\n"))
        return;
    if (!w41_checkheader(f, name))
        goto fail;
    FS_Seek(f, g_demoHeader.nDirectoryOffset, 0);
    FS_Read(&g_demoBufferSize, 4, f);
    if (g_demoBufferSize < 1 || g_demoBufferSize > 1024) {
        Con_Printf("ERROR: demo had bogus # of directory entries:  %i\n", g_demoBufferSize);
        goto fail;
    }
    g_demoBuffer = malloc(g_demoBufferSize * sizeof(demoentry_t));
    FS_Read(g_demoBuffer, g_demoBufferSize * sizeof(demoentry_t), f);
    e = &g_demoEntries[seg - 1];
    for (i = 3; (s = w41_arg(i)) != NULL; ) {
        i++;
        if (!Q_strncasecmp("-TITLE", s, 99999)) {
            e->nFlags &= ~FDEMO_TITLE;
        } else if (!Q_strncasecmp("-PLAY", s, 99999)) {
            e->nFlags &= ~FDEMO_PLAY;
        } else if (!Q_strncasecmp("-FADE", s, 99999)) {
            e->nFlags &= ~(FDEMO_FADE_IN_SLOW | FDEMO_FADE_IN_FAST | FDEMO_FADE_OUT_SLOW | FDEMO_FADE_OUT_FAST);
        } else if (!Q_strncasecmp("TITLE", s, 99999)) {
            s = Cmd_Argv(i++);
            if (s && *s) {
                /* Q_strncpy(e->szDescription, s, 63), inlined */
                int n = 63;
                d = e->szDescription;
                while (n--) {
                    *d++ = *s++;
                    if (!*s)
                        break;
                }
                if (n > 0)
                    *d = 0;
                e->szDescription[63] = 0;
                e->nFlags |= FDEMO_TITLE;
            } else {
                Con_Printf("Title flag requires a double-quoted value.\n");
            }
        } else if (!Q_strncasecmp("PLAY", s, 99999)) {
            s = Cmd_Argv(i++);
            if (s && *s) {
                e->nCDTrack = Q_atoi(s);
                e->nFlags |= FDEMO_PLAY;
            } else {
                Con_Printf("Play flag requires a cd track #.\n");
            }
        } else if (!Q_strncasecmp("FADE", s, 99999)) {
            s = Cmd_Argv(i++);
            if (!s || !*s) {
                Con_Printf("Fade flag requires a direction and speed (in fast, e.g.)\n");
            } else if (!Q_strncasecmp("IN", s, 99999)) {
                s = Cmd_Argv(i++);
                if (s && *s && !Q_strncasecmp("FAST", s, 99999))
                    e->nFlags |= FDEMO_FADE_IN_FAST;
                else if (s && *s && !Q_strncasecmp("SLOW", s, 99999))
                    e->nFlags |= FDEMO_FADE_IN_SLOW;
                else
                    Con_Printf("Fade flag requires a speed (fast or slow).\n");
            } else if (!Q_strncasecmp("OUT", s, 99999)) {
                s = Cmd_Argv(i++);
                if (s && *s && !Q_strncasecmp("FAST", s, 99999))
                    e->nFlags |= FDEMO_FADE_OUT_FAST;
                else if (s && *s && !Q_strncasecmp("SLOW", s, 99999))
                    e->nFlags |= FDEMO_FADE_OUT_SLOW;
                else
                    Con_Printf("Fade flag requires a speed (fast or slow).\n");
            } else {
                Con_Printf("Fade flag requires a direction (in or out).\n");
            }
        } else {
            Con_Printf("Setdemoinfo, unrecognized flag:  %s\n", s);
            break;
        }
    }
    w41_writedirectory(f, filename, tmpname);
    return;
fail:
    FS_Close(cls_demofile);
    FS_Close(f);
    remove(tmpname);
    cls_demofile = 0;
}

/* 01F5B0: CL_RemoveDemo_f - "removedemo <name> <seg#>": rewrites the demo (through <name>.dm2) without a segment */
void CL_RemoveDemo_f(void)
{
    char name[256], tmpname[256], filename[256];
    int seg, count, i, n;
    FileHandle_t f;
    demoentry_t *entries, *e;

    if (g_demoCommandsAllowed != 1)
        return;
    if (cls_demorecording || cls_demoplayback) {
        Con_Printf("Removedemo only available when not running or recording a demo.\n");
        return;
    }
    g_pfnCmdArgcHook();
    if (cmd_argc != 3) {
        Con_Printf("removedemo <demoname> <segment to remove>\nSegment 1 cannot be removed\n");
        return;
    }
    if (strstr(Cmd_Argv(1), "..")) {
        Con_Printf("Relative pathnames are not allowed.\n");
        return;
    }
    seg = Q_atoi(Cmd_Argv(2));
    if (seg <= 1) {
        Con_Printf("Cannot remove the STARTUP segment.\n");
        return;
    }
    seg--;
    Q_snprintf(name, sizeof(name), "%s", Cmd_Argv(1));
    COM_DefaultExtension(name, ".dem");
    Con_Printf("Removing segment %i from demo %s.\n", seg + 1, name);
    w41_strncpy255(filename, name);
    f = FS_Open(filename, "rb");
    if (!f) {
        Con_Printf("Error:  couldn't open demo file %s for segment removal.\n", name);
        return;
    }
    COM_StripExtension(name, tmpname);
    COM_DefaultExtension(tmpname, ".dm2");
    cls_demofile = FS_Open(tmpname, "w+b");
    if (!cls_demofile) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return;
    }
    FS_Seek(f, 0, 0);
    FS_Seek(cls_demofile, 0, 0);
    FS_Read(&g_demoHeader, sizeof(g_demoHeader), f);
    FS_Write(&g_demoHeader, sizeof(g_demoHeader), cls_demofile);
    for (i = 0; i < 6; i++) {
        if (g_demoHeader.szFileStamp[i] != "HLDEMO"[i]) {
            Con_Printf("%s is not a demo file\n", name);
            goto fail;
        }
        if (!g_demoHeader.szFileStamp[i])
            break;
    }
    if (g_demoHeader.nNetProtocolVersion != 46 || g_demoHeader.nDemoProtocol != 5) {
        Con_Printf("ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
                   g_demoHeader.nNetProtocolVersion, g_demoHeader.nDemoProtocol, 46, 5);
        goto fail;
    }
    FS_Seek(f, g_demoHeader.nDirectoryOffset, 0);
    FS_Read(&g_demoBufferSize, 4, f);
    if (g_demoBufferSize < 1 || g_demoBufferSize > 1024) {
        Con_Printf("ERROR: demo had bogus # of directory entries:  %i\n", g_demoBufferSize);
        goto fail;
    }
    if (g_demoBufferSize == 1) {
        Con_Printf("ERROR: Can't remove last directory entry.\n");
        goto fail;
    }
    g_demoBuffer = malloc(g_demoBufferSize * sizeof(demoentry_t));
    FS_Read(g_demoBuffer, g_demoBufferSize * sizeof(demoentry_t), f);
    count = g_demoBufferSize - 1;
    entries = malloc(count * sizeof(demoentry_t));
    /* the other segments' data, one after the other behind the header */
    for (i = 0, n = 0; i < g_demoBufferSize; i++) {
        if (i == seg)
            continue;
        e = &entries[n++];
        *e = g_demoEntries[i];
        e->nOffset = FS_Tell(cls_demofile);
        FS_Seek(f, g_demoEntries[i].nOffset, 0);
        COM_CopyFileChunk(cls_demofile, f, e->nFileLength);
    }
    g_demoHeader.nDirectoryOffset = FS_Tell(cls_demofile);
    FS_Write(&count, 4, cls_demofile);
    for (i = 0; i < count; i++)
        FS_Write(&entries[i], sizeof(demoentry_t), cls_demofile);
    FS_Seek(cls_demofile, 0, 0);
    FS_Write(&g_demoHeader, sizeof(g_demoHeader), cls_demofile);
    FS_Close(cls_demofile);
    cls_demofile = 0;
    FS_Close(f);
    Con_Printf("Replacing old demo with edited version.\n");
    remove(filename);
    rename(tmpname, filename);
    free(entries);
    free(g_demoBuffer);
    g_demoBuffer = 0;
    g_demoBufferSize = 0;
    return;
fail:
    FS_Close(cls_demofile);
    FS_Close(f);
    cls_demofile = 0;
}
