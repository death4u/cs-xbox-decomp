/* cl_pred_w35.c - client prediction (cl_pred.c 0x0321C0..0x033DE0) continued, agent w35 */
#include <stddef.h>
#include "cl_w35.h"
#include "plat_svt.h"

#define I32(p, o) EF(p, o, int)
#define F32(p, o) EF(p, o, float)
#define W35_FABS(x) ((x) < 0 ? -(x) : (x))

/* 0321C0: CL_PM_PrepSound (eax = sample, edi = name) - the bookkeeping of a sound the prediction plays: the time since
 * the last one, the sample's name (a sentence "!NAME" for a sentence index), and the demo record of it */
void CL_PM_PrepSound(const char *sample, char *name, int channel, float volume, float attenuation, int flags, int pitch)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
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
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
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
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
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
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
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
    EF(pm, PM_MAXSPEED, int) = EF(&movevars, 8, int);   /* movevars.maxspeed */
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

#ifdef DECOMP_TEST
#define CL_RunUsercmd w35o_CL_RunUsercmd   /* the test stubs the original */
#endif
void CL_RunUsercmd(byte *from, byte *to, byte *ucmd, int runfuncs, double *pfElapsed, unsigned int random_seed);

/* 032EB0: CL_PredictMove - runs the commands the server has not acknowledged yet from its last player state, and
 * sets the view (simorg, simvel, punchangle, viewheight) between the last two predicted states; repredicting: run
 * again after a new packet (no client-side effects, and also the command being built) */
void CL_PredictMove(int repredicting)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    byte *from, *to = NULL, *fromcmd, *tocmd = NULL, *frame;
    int i, seq, extra;
    float f, frac, delta[3];
    double time;
    xreal smooth;

    if (cls_state != ca_active)
        return;
    if (cls_spectator)
        return;
    pmove = g_clmove;
    CL_SetUpPlayerPrediction(0);
    f = (float)realtime;
    if (cl_intermission)
        return;
    if (!cl_validsequence)
        return;
    if (cls_outgoing_sequence - cls_incoming_acknowledged + 1 >= cl_update_mask)
        return;
    cl_simangles[2] = cl_viewangles[2];
    cl_simangles[0] = cl_viewangles[0];
    cl_simangles[1] = cl_viewangles[1];
    if (cls_demoplayback)
        return;

    frame = cl_frames + cl_parsecountmod * FRAME_SIZE_W35;
    memcpy(cl_predicted_frames + cl_parsecountmod * LS_SIZE, frame + FRAME_PLAYERSTATE_W35 + cl_playernum * ES_SIZE_W35, ES_SIZE_W35);
    memcpy(cl_predicted_frames + cl_parsecountmod * LS_SIZE + LS_CD, frame + FRAME_CLIENTDATA, CD_SIZE);
    Q_memcpy(cl_predicted_frames + cl_parsecountmod * LS_SIZE + LS_WEAPONDATA, frame + FRAME_WEAPONDATA, 0x880);
    from = cl_predicted_frames + cl_parsecountmod * LS_SIZE;
    if (EF(frame, FRAME_INVALID_W35, int))
        return;
    time = EF(frame, FRAME_TIME_W35, double);
    cl_onground = -1;
    fromcmd = CL_CMDS_W35 + (cls_incoming_acknowledged % cl_update_backup) * CMD_SIZE_W35;
    CL_PushPMStates();
    CL_SetSolidPlayers(cl_playernum);

    extra = repredicting ? 0 : 1;
    i = 1;
    g_predict_count = 1;
    if (cl_update_backup - 1 > 1) {
        for (;;) {
            seq = cls_incoming_acknowledged + i;
            if (seq >= cls_outgoing_sequence + extra)
                break;
            tocmd = CL_CMDS_W35 + (seq % cl_update_backup) * CMD_SIZE_W35;
            to = cl_predicted_frames + ((cl_parsecountmod + i) % cl_update_backup) * LS_SIZE;
            CL_RunUsercmd(from, to, tocmd, !repredicting && !EF(tocmd, CMDT_PROCESSEDFUNCS, int), &time, seq);
            EF(tocmd, CMDT_PROCESSEDFUNCS, int) = 1;
            memcpy(cl_predicted_origins[(cls_incoming_acknowledged + i) % cl_update_backup], to + 0x44, 12);
            if (EF(tocmd, CMDT_SENTTIME, float) >= f)
                break;
            i++;
            from = to;
            fromcmd = tocmd;
            g_predict_count = i;
            if (i >= cl_update_backup - 1)
                break;
        }
    }
    CL_PopPMStates();
    if (i >= cl_update_mask)
        return;
    if (!to) {
        if (!repredicting)
            return;
        to = from;
        tocmd = fromcmd;
    }

    if (EF(tocmd, CMDT_SENTTIME, float) == EF(fromcmd, CMDT_SENTTIME, float)) {
        frac = 0;
    } else {
        xreal x = ((xreal)f - EF(fromcmd, CMDT_SENTTIME, float)) /
                  ((xreal)EF(tocmd, CMDT_SENTTIME, float) - EF(fromcmd, CMDT_SENTTIME, float));
        frac = x < 0.0 ? 0.0f : (float)x;
    }

    for (i = 0; i < 3; i++)
        if (W35_FABS((xreal)F32(to, 0x44 + 4 * i) - F32(from, 0x44 + 4 * i)) > 128.0)
            break;
    if (i == 3) {
        InterpolateVector(frac, (float *)(from + 0x44), (float *)(to + 0x44), cl_simorg);
        InterpolateVector(frac, (float *)(from + 0x108), (float *)(to + 0x108), cl_simvel);
        InterpolateVector(frac, (float *)(from + 0x118), (float *)(to + 0x118), cl_punchangle_w35);
        if (I32(from, 0x8F) == I32(to, 0x8F))
            InterpolateVector(frac, (float *)(from + 0x130), (float *)(to + 0x130), cl_viewheight);
        else
            memcpy(cl_viewheight, to + 0x130, 12);
    } else {
        memcpy(cl_simvel, to + 0x108, 12);
        memcpy(cl_simorg, to + 0x44, 12);
        memcpy(cl_punchangle_w35, to + 0x118, 12);
        memcpy(cl_viewheight, to + 0x130, 12);
    }

    cl_onground = (I32(to, 0x124) & FL_ONGROUND_W35) ? g_lastground : -1;   /* client.flags */
    cl_waterlevel = I32(to, 0x128);
    cl_usehull = I32(to, 0x8F);
    cl_stats_weapon = I32(to, 0x114);     /* client.viewmodel */
    cl_moving = 0;
    if (cl_onground > 0 && cl_onground < cl_num_entities) {
        byte *ent = cl_entities + cl_onground * 0x74C;

        delta[0] = F32(ent, 0x242) - F32(ent, 0x147);   /* curstate.origin - prevstate.origin */
        delta[1] = F32(ent, 0x246) - F32(ent, 0x14B);
        delta[2] = 0;
        if (Length(delta) > 0.0) {
            cl_moving = 1;
            cl_predsmoothtime = 0.0;
            goto done;
        }
    }
    if (cl_predsmoothtime > 0.0 && cv_cl_nosmooth.value == 0 && cv_cl_smoothtime.value != 0) {
        xreal d1;
        float d0, d2;

        if (!repredicting)
            cl_predsmoothtime -= host_frametime;
        if (cv_cl_smoothtime.value <= 0.0)
            Cvar_DirectSet(&cv_cl_smoothtime, "0.1");
        if (cl_predsmoothtime < 0.0)
            cl_predsmoothtime = 0.0;
        if (!(cl_predsmoothtime < cv_cl_smoothtime.value))
            cl_predsmoothtime = cv_cl_smoothtime.value;
        smooth = 1.0 - cl_predsmoothtime / cv_cl_smoothtime.value;
        d2 = (float)((xreal)cl_simorg[2] - g_lastorigin[2]);
        d0 = (float)(((xreal)cl_simorg[0] - g_lastorigin[0]) * smooth);
        d1 = ((xreal)cl_simorg[1] - g_lastorigin[1]) * smooth;
        d2 = (float)(d2 * smooth);
        cl_simorg[0] = g_lastorigin[0] + d0;
        cl_simorg[1] = (float)(g_lastorigin[1] + d1);
        cl_simorg[2] = g_lastorigin[2] + d2;
    }
done:
    memcpy(g_lastorigin, cl_simorg, 12);
    CL_SetIdealPitch();
}

/* 033620: CL_InitOverviewBounds - the overview's center, height range and zoom from the world's vertexes */
void CL_InitOverviewBounds(void)
{
    float mins[3] = { 32000, 32000, 32000 }, maxs[3] = { -32000, -32000, -32000 };
    int i, n = EF(cl_worldmodel, 0x90, int);   /* numvertexes */
    const float *v = EF(cl_worldmodel, 0x94, float *);
    float dy;
    xreal dx, a, b;

    for (i = 0; i < n; i++, v += 3) {
        if (v[0] > maxs[0]) maxs[0] = v[0];
        if (v[1] > maxs[1]) maxs[1] = v[1];
        if (v[2] > maxs[2]) maxs[2] = v[2];
        if (v[0] < mins[0]) mins[0] = v[0];
        if (v[1] < mins[1]) mins[1] = v[1];
        if (v[2] < mins[2]) mins[2] = v[2];
    }
    gDevOverview.z_min = maxs[2] + 1.0f;
    gDevOverview.z_max = mins[2] - 1.0f;
    gDevOverview.origin[0] = (maxs[0] + mins[0]) * 0.5f;
    gDevOverview.origin[1] = (maxs[1] + mins[1]) * 0.5f;
    gDevOverview.origin[2] = (maxs[2] + mins[2]) * 0.5f;
    dx = (xreal)maxs[0] - mins[0];
    dy = maxs[1] - mins[1];
    if (dx < dy) {
        gDevOverview.rotated = 0;
        a = 8192.0f / (dx * 1.3333f);
        b = 8192.0f / (xreal)dy;
    } else {
        gDevOverview.rotated = 1;
        a = 8192.0f / dx;
        b = 8192.0f / ((xreal)dy * 1.3333f);
    }
    if (a < (float)b)
        gDevOverview.zoom = (float)a;
    else
        gDevOverview.zoom = (float)b;
}

/* 033A50: CL_InitSpectator - clears the free spectator's state and the overview; a spectator gets a noclip player */
void CL_InitSpectator(void)
{
    memset(cl_spec_playerstate, 0, LS_SIZE);
    memset(&gDevOverview, 0, sizeof(gDevOverview));
    CL_InitOverviewBounds();
    if (cls_spectator) {
        EF(cl_spec_playerstate, 0x0A, short) = (short)(cl_playernum + 1);   /* playerstate.number */
        EF(cl_spec_playerstate, 0x3C, float) = 1.0f;     /* friction */
        EF(cl_spec_playerstate, 0x8F, int) = 1;          /* usehull */
        EF(cl_spec_playerstate, 0x08, byte) = MOVETYPE_NOCLIP_W35;
        EF(cl_spec_playerstate, 0x40, float) = 1.0f;     /* gravity */
        EF(cl_spec_playerstate, LS_CD + 0x5C, int) = EF(&movevars, 0x0C, int);   /* client.maxspeed = spectatormaxspeed */
    }
}

/* 033B10: CL_PredictSpectator - the free spectator's movement: the last command on its own state */
void CL_PredictSpectator(void)
{
    double time = realtime;

    if (cls_state != ca_active || !cls_spectator)
        return;
    CL_SetUpPlayerPrediction(1);
    CL_SetSolidPlayers(cl_playernum);
    CL_RunUsercmd(cl_spec_playerstate, cl_spec_playerstate, cl_cmd, 1, &time, Q_ftol(time * 100.0));
    memcpy(cl_simvel, cl_spec_playerstate + LS_CD + 0x0C, 12);
    memcpy(cl_simorg, cl_spec_playerstate + 0x44, 12);
    memcpy(cl_punchangle_w35, cl_spec_playerstate + LS_CD + 0x1C, 12);
    memcpy(cl_viewheight, cl_spec_playerstate + LS_CD + 0x34, 12);
}

/* 033C10: V_RefApplyOverview (ecx = refdef) - dev_overview: the command moves and zooms the overview, the view
 * looks straight down on it */
void V_RefApplyOverview(void *refdef)
{
    int buttons;

    gDevOverview.origin[0] -= EF(cl_cmd, 0x14, float) * 0.0078125f;   /* sidemove */
    gDevOverview.origin[1] -= EF(cl_cmd, 0x10, float) * 0.0078125f;   /* forwardmove */
    if (EF(cl_cmd, 0x18, float) > 0.0f)  /* upmove */
        gDevOverview.z_min += 1.0f;
    if (EF(cl_cmd, 0x18, float) < 0.0f)
        gDevOverview.z_min -= 1.0f;
    buttons = EF(cl_cmd, 0x1E, int);
    if (buttons & IN_DUCK_W35)
        gDevOverview.z_max -= 1.0f;
    if (buttons & IN_JUMP_W35)
        gDevOverview.z_max += 1.0f;
    if (buttons & IN_ATTACK_W35)
        gDevOverview.zoom += 0.01f;
    if (buttons & IN_ATTACK2_W35)
        gDevOverview.zoom -= 0.01f;
    EF(refdef, 0x8C, int) = 0;
    EF(refdef, 0x70, float) = gDevOverview.origin[0];   /* vieworg */
    EF(refdef, 0x74, float) = gDevOverview.origin[1];
    EF(refdef, 0x78, float) = 16000.0f;
    EF(refdef, 0x7C, float) = 90.0f;      /* viewangles */
    EF(refdef, 0x80, float) = gDevOverview.rotated ? 90.0f : 0.0f;
    EF(refdef, 0x84, float) = 0;
    if (dev_overview.value < 2.0f)
        Con_Printf(" Overview: Zoom %.2f, Map Origin (%.2f, %.2f, %.2f), Z Min %.2f, Z Max %.2f, Rotated %i\n",
                   (double)gDevOverview.zoom, (double)gDevOverview.origin[0], (double)gDevOverview.origin[1],
                   (double)gDevOverview.origin[2], (double)gDevOverview.z_min, (double)gDevOverview.z_max,
                   gDevOverview.rotated);
}

/* 033DA0: CL_BloodEnabled - violence_hblood or violence_ablood */
int CL_BloodEnabled(void)
{
    if (violence_hblood.value != 0 || violence_ablood.value != 0)
        return 1;
    return 0;
}
