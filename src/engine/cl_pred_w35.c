/* cl_pred_w35.c - client prediction (cl_pred.c 0x0321C0..0x033DE0) continued, agent w35 */
#include <stddef.h>
#include "cl_w35.h"

#define I32(p, o) EF(p, o, int)
#define F32(p, o) EF(p, o, float)

/* 0321C0: CL_PM_PrepSound (eax = sample, edi = name) - the bookkeeping of a sound the prediction plays: the time since
 * the last one, the sample's name (a sentence "!NAME" for a sentence index), and the demo record of it */
void CL_PM_PrepSound(const char *sample, char *name, int channel, float volume, float attenuation, int flags, int pitch)
{
    if (!EF(pmove, PM_RUNFUNCS, int))
        return;
    g_pmsound_interval = (float)(cl_time - g_pmsound_lasttime);
    g_pmsound_lasttime = (float)cl_time;
    if (flags & SND_SENTENCE_W35) {
        Q_snprintf(name, 64, "!%s", rgpszrawsentence[Q_atoi(sample + 1)]);
    } else {
        const char *s = sample;
        char *d = name;

        I32(name, 0x40) = 0;
        I32(name, 0x44) = 0;
        while ((*d++ = *s++) != 0)
            ;
    }
    if (cls_demorecording)
        CL_WriteDemoSound(channel, sample, volume, attenuation, flags, pitch);
}

/* 032270: CL_PM_PlaySound (pmove->PM_PlaySound) - a sound of the predicted player, at its origin */
void CL_PM_PlaySound(int channel, const char *sample, float volume, float attenuation, int flags, int pitch)
{
    char name[0x48];

    CL_PM_PrepSound(sample, name, channel, volume, attenuation, flags, pitch);
    if (channel == CHAN_STATIC_W35) {
        S_StartStaticSound(I32(pmove, PM_PLAYER_INDEX) + 1, CHAN_STATIC_W35, name, (float *)((byte *)pmove + PM_ORIGIN),
                           volume, attenuation, flags, pitch);
        return;
    }
    S_StartDynamicSound(I32(pmove, PM_PLAYER_INDEX) + 1, channel, name, (float *)((byte *)pmove + PM_ORIGIN), volume,
                        attenuation, pitch, 1);
}

/* 032310: CL_PM_PlaySoundNoPos (the Xbox's second pmove sound callback) - the same, not positioned */
void CL_PM_PlaySoundNoPos(int channel, const char *sample, float volume, float attenuation, int flags, int pitch)
{
    char name[0x48];

    CL_PM_PrepSound(sample, name, channel, volume, attenuation, flags, pitch);
    if (channel == CHAN_STATIC_W35) {
        S_StartStaticSound(I32(pmove, PM_PLAYER_INDEX) + 1, CHAN_STATIC_W35, name, (float *)((byte *)pmove + PM_ORIGIN),
                           volume, attenuation, flags, pitch);
        return;
    }
    S_StartDynamicSound(I32(pmove, PM_PLAYER_INDEX) + 1, channel, name, (float *)((byte *)pmove + PM_ORIGIN), volume,
                        attenuation, pitch, 0);
}

/* Q_strncpy, inlined by the original */
static void w35_strncpy(char *dest, const char *src, int count)
{
    while (*src && count--)
        *dest++ = *src++;
    if (count > 0)
        *dest = 0;
}

/* 032560: CL_RunUsercmd - one usercmd of the local player through the client dll's player movement: from's state
 * goes into pmove, the moved player comes back in to.  Commands longer than 50 ms run as two halves. */
void CL_RunUsercmd(byte *from, byte *to, byte *ucmd, int runfuncs, double *pfElapsed, unsigned int random_seed)
{
    byte cmd[UCMD_SIZE];
    byte *pm, *f, *t;
    int i;

    if (EF(ucmd, UCMD_MSEC, byte) > 50.0) {
        byte split[UCMD_SIZE];
        byte temp[LS_SIZE];

        memcpy(split, ucmd, UCMD_SIZE);
        EF(split, UCMD_MSEC, byte) = (byte)Q_ftol(EF(split, UCMD_MSEC, byte) * 0.5);
        CL_RunUsercmd(from, temp, split, runfuncs, pfElapsed, random_seed);
        EF(split, 0x20, byte) = 0;        /* impulse */
        EF(split, 0x21, byte) = 0;        /* weaponselect */
        CL_RunUsercmd(temp, to, split, runfuncs, pfElapsed, random_seed);
        return;
    }

    pm = pmove;
    memcpy(cmd, ucmd, UCMD_SIZE);
    F32(pm, PM_TIME) = (float)(*pfElapsed * 1000.0);
    I32(pm, PM_SERVER) = 0;
    I32(pm, PM_RUNFUNCS) = runfuncs;
    I32(pm, PM_MULTIPLAYER) = cl_maxclients > 1;
    F32(pm, PM_FRAMETIME) = (float)(EF(cmd, UCMD_MSEC, byte) * 0.001);
    memcpy(to, from, LS_SIZE);

    f = from + LS_CD;
    I32(pm, PM_PLAYER_INDEX) = EF(from, 0x0A, short) - 1;   /* playerstate.number */
    I32(pm, 0xB8) = I32(f, 0x28);         /* flags */
    I32(pm, 0x90) = I32(f, 0x44);         /* bInDuck */
    I32(pm, 0x94) = I32(f, 0x4C);         /* flTimeStepSound */
    F32(pm, 0x8C) = (float)I32(f, 0x50);  /* flDuckTime */
    F32(pm, 0xAC) = (float)I32(f, 0x54);  /* flSwimTime */
    F32(pm, 0xCC) = (float)I32(f, 0x58);  /* waterjumptime */
    I32(pm, 0xE4) = I32(f, 0x2C);         /* waterlevel */
    I32(pm, 0xE8) = I32(f, 0x30);         /* watertype */
    I32(pm, PM_ONGROUND) = I32(f, 0x28) & 0x200;   /* FL_ONGROUND */
    I32(pm, 0xD4) = I32(f, 0x88);         /* deadflag */
    for (i = 0; i < 3; i++) F32(pm, 0x5C + 4 * i) = F32(f, 0x0C + 4 * i);   /* velocity */
    for (i = 0; i < 3; i++) F32(pm, 0x80 + 4 * i) = F32(f, 0x34 + 4 * i);   /* view_ofs */
    for (i = 0; i < 3; i++) F32(pm, PM_ORIGIN + 4 * i) = F32(from, 0x44 + 4 * i);   /* playerstate.origin */
    for (i = 0; i < 3; i++) F32(pm, 0x74 + 4 * i) = F32(from, 0xAB + 4 * i);  /* playerstate.basevelocity */
    for (i = 0; i < 3; i++) F32(pm, 0xA0 + 4 * i) = F32(f, 0x1C + 4 * i);   /* punchangle */
    for (i = 0; i < 3; i++) F32(pm, 0x44 + 4 * i) = F32(from, 0x50 + 4 * i);  /* angles */
    for (i = 0; i < 3; i++) F32(pm, 0x50 + 4 * i) = F32(from, 0x50 + 4 * i);  /* oldangles */
    F32(pm, 0xC4) = F32(from, 0x3C);      /* friction */
    I32(pm, 0xBC) = I32(from, 0x8F);      /* usehull */
    I32(pm, 0xC8) = EF(from, 0x9F, short);   /* oldbuttons */
    I32(pm, 0xD0) = cl_stats_health <= 0; /* dead */
    I32(pm, 0xD8) = cls_spectator != 0;   /* spectator */
    I32(pm, 0xDC) = EF(from, 0x08, byte); /* movetype */
    F32(pm, 0xC0) = F32(from, 0x40);      /* gravity */
    I32(pm, 0xB4) = EF(from, 0x14, short);   /* effects */
    I32(pm, 0x98) = I32(from, 0x93);      /* iStepLeft */
    I32(pm, 0x9C) = I32(from, 0xA3);      /* flFallVelocity */
    if (cls_physinfo[0])
        w35_strncpy((char *)pm + PM_PHYSINFO, cls_physinfo, 0xFF);
    else
        EF(pm, PM_PHYSINFO, char) = 0;
    EF(pm, PM_PHYSINFO + 0xFF, char) = 0;
    EF(pm, PM_MOVEVARS, void *) = g_pmovevars;
    I32(pm, 0x1F8) = I32(f, 0x5C);        /* maxspeed */
    memcpy(pm + PM_CMD, cmd, UCMD_SIZE);
    for (i = 0; i < 17; i++) I32(pm, 0x1FC + 4 * i) = I32(f, 0x18C + 4 * i);   /* iuser1..vuser4 */
    EF(pm, PM_PLAYSOUND, void *) = (void *)W35FN(CL_PM_PlaySound);
    EF(pm, PM_PLAYSOUNDNOPOS, void *) = (void *)W35FN(CL_PM_PlaySoundNoPos);
    EF(pm, PM_TRACETEXTURE, void *) = (void *)W35FN(PM_TraceTexture);
    EF(pm, PM_PLAYBACKEVENT, void *) = (void *)W35FN(CL_PlaybackEvent);

    g_fClientSide = 1;
    if (cl_funcs_pClientMove) {
        cl_funcs_pClientMove(pm, 0);
        pm = pmove;
    }
    g_fClientSide = 0;
    g_lastground = I32(pm, PM_ONGROUND);
    if (g_lastground > 0)
        g_lastground = I32(pm, PM_PHYSENTS + g_lastground * PE_SIZE + PE_INFO);

    t = to + LS_CD;
    I32(t, 0x28) = I32(pm, 0xB8);
    I32(t, 0x44) = I32(pm, 0x90);
    I32(t, 0x4C) = I32(pm, 0x94);
    I32(t, 0x50) = Q_ftol(F32(pm, 0x8C));
    I32(t, 0x54) = Q_ftol(F32(pm, 0xAC));
    I32(t, 0x58) = Q_ftol(F32(pm, 0xCC));
    I32(t, 0x2C) = I32(pm, 0xE4);
    I32(t, 0x30) = I32(pm, 0xE8);
    I32(t, 0x5C) = I32(pm, 0x1F8);
    I32(t, 0x88) = I32(pm, 0xD4);
    for (i = 0; i < 3; i++) F32(t, 0x0C + 4 * i) = F32(pm, 0x5C + 4 * i);
    for (i = 0; i < 3; i++) F32(t, 0x34 + 4 * i) = F32(pm, 0x80 + 4 * i);
    for (i = 0; i < 3; i++) F32(to, 0x44 + 4 * i) = F32(pm, PM_ORIGIN + 4 * i);
    for (i = 0; i < 3; i++) F32(to, 0xAB + 4 * i) = F32(pm, 0x74 + 4 * i);
    for (i = 0; i < 3; i++) F32(t, 0x1C + 4 * i) = F32(pm, 0xA0 + 4 * i);
    EF(to, 0x9F, short) = EF(pm, PM_CMD + 0x1E, short);    /* oldbuttons = cmd.buttons */
    F32(to, 0x3C) = F32(pm, 0xC4);
    EF(to, 0x08, byte) = (byte)I32(pm, 0xDC);
    EF(to, 0x14, short) = (short)I32(pm, 0xB4);
    I32(to, 0x8F) = I32(pm, 0xBC);
    I32(to, 0x93) = I32(pm, 0x98);
    I32(to, 0xA3) = I32(pm, 0x9C);
    for (i = 0; i < 17; i++) I32(t, 0x18C + 4 * i) = I32(pm, 0x1FC + 4 * i);

    ClientDLL_PostRunCmd(from, to, cmd, runfuncs, *pfElapsed, random_seed);
    *pfElapsed += EF(cmd, UCMD_MSEC, byte) * 0.001;
}
