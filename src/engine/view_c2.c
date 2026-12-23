/* view_c2.c - the player's view (GoldSrc view.c); V_Init is in init_w14.c */
#include "view_c2.h"
#include "xmath_c2.h"
#if defined(DECOMP_TEST) && defined(__i386__)
#define VIEW_API __attribute__((stdcall))
#else
#define VIEW_API
#endif
float RandomFloat(float low, float high);                                    /* 07AAF0 */
model_t *CL_GetModelByIndex(int index);                                      /* 02C200 */
void CL_SetDemoViewInfo(ref_params_t *rp, float *view, int viewmodel);       /* 01DE40 */
void CL_DemoInterpolateView(ref_params_t *rp, float *view, int *viewmodel);  /* 01DEB0 */
void Chase_Update(void);                                                     /* 01DC00 */
void R_PushDlights(void);                                                    /* 04BA10 */
void R_RenderView(void);                                                     /* 04EF00 */
void ForceFeedbackSystem_StartEffect(void *self, int type, float multiplier, int force);
GLOBAL(void *, g_pForceFeedback);
GLOBAL(cvar_t, lcd_x);                           /* 37A120: the two pictures of LCD glasses (Quake) */
GLOBAL(cvar_t, lcd_yaw);                         /* 37A134 */
GLOBAL(cvar_t, v_gamma); GLOBAL(cvar_t, v_brightness); GLOBAL(cvar_t, v_lightgamma); GLOBAL(cvar_t, v_texgamma); GLOBAL(cvar_t, v_dark);
GLOBAL(cvar_t, chase_active);
GLOBAL(float, old_gamma); GLOBAL(float, old_lightgamma); GLOBAL(float, old_texgamma); GLOBAL(float, old_brightness);       /* 5255F0, 5255F4, 525608, 5255EC */
GLOBAL(byte, texgammatable[256]);                /* 5E6340 */
GLOBAL(int, lightgammatable[1024]);              /* 5E4340 */
GLOBAL(int, lineargammatable[1024]);             /* 5E5340 */
GLOBAL(int, screengammatable[1024]);             /* 5E3320 */
GLOBAL(byte, ramps[3][256]);                     /* 5E2FE0 */
GLOBAL(float, v_blend[4]);                       /* 5E4320 */
GLOBAL(int, sv_active); GLOBAL(int, svs_maxclients);
GLOBAL(int, vid_recalc_refdef);                  /* 6CE2CC */
GLOBAL(int, vid_rowbytes);                       /* 6CE2B8 */
GLOBAL(float, vid_aspect);                       /* 6CE2C4 */
GLOBAL(byte *, vid_buffer);                      /* 6CE2A0 */
GLOBAL(int, vid_width); GLOBAL(int, vid_height);
GLOBAL(vec3_t, v_forward); GLOBAL(vec3_t, v_right); GLOBAL(vec3_t, v_up);     /* 5255CC, 5255F8, 5255E0 */
GLOBAL(int, r_refdef_vrect[4]);                  /* 6E7A20: x, y, width, height */
GLOBAL(vec3_t, r_refdef_vieworg);
GLOBAL(vec3_t, r_refdef_viewangles);
GLOBAL(int, r_refdef_onlyClientDraws);           /* 6E7AAC */
GLOBAL(vec3_t, r_origin);                        /* 6E7FD0 */
GLOBAL(vec3_t, r_soundOrigin);                   /* 552030: where the ears are; 0 while nothing is drawn */
GLOBAL(int, con_forcedup);                       /* 55190C */
GLOBAL(IDemoPlayer *, g_pDemoPlayer);            /* 438A24 */
GLOBAL(int, g_demoPlayerActive);                 /* 438A20 */
/* cl. */
GLOBAL(int, cl_intermission);                    /* 74A27C */
GLOBAL(int, cl_paused);                          /* 74A25C */
GLOBAL(int, cl_waterlevel);                      /* 74A268 */
#define cl_onground g_interpSkipEntity           /* 74A260: entity we stand on, -1 in the air */
GLOBAL(vec3_t, cl_simvel);                       /* 74A150 */
GLOBAL(vec3_t, cl_simorg);
GLOBAL(vec3_t, cl_viewheight);                   /* 74A238 */
GLOBAL(float, cl_idealpitch);                    /* 74A234 */
GLOBAL(vec3_t, cl_viewangles);
GLOBAL(vec3_t, cl_crosshairangle);               /* 74A138 */
GLOBAL(vec3_t, cl_punchangle);                   /* 74A12C */
GLOBAL(byte, cl_cmd[]);                          /* 74A0EC: usercmd_t */
GLOBAL(byte, movevars[]);
GLOBAL(double, cl_oldtime);                      /* 74A298 */
GLOBAL(int, cl_stats_weapon);                    /* 74A070: model index of the view model */
GLOBAL(int, cl_viewentity);
GLOBAL(int, cl_max_edicts);
GLOBAL(byte, cl_viewent[]);                      /* 778A78: cl_entity_t */
GLOBAL(cvar_t, scr_viewsize);                    /* 377654 */
extern double host_frametime;
GLOBAL(int, g_bClientDllCall);
GLOBAL(void, (*cl_funcs_pCalcRefdef)(ref_params_t *pparams));                       /* 7D6CEC */
GLOBAL(void, (*g_pfnCalcShakeHook)(void));                                          /* 37859C */
GLOBAL(void, (*g_pfnApplyShakeHook)(float **origin, float **angles, float *factor)); /* 3785A0 */
GLOBAL(void, (VIEW_API *qglClearColor)(float r, float g, float b, float a));        /* 6A8DA0 */
GLOBAL(void, (VIEW_API *qglClear)(int mask));                                       /* 6A8C8C */
#define GL_COLOR_BUFFER_BIT 0x4000
#define V_CopyVector(from, to) ((to)[0] = (from)[0], (to)[1] = (from)[1], (to)[2] = (from)[2])

/* 0B56A0: BuildGammaTable - g: the gamma of the screen */
void BuildGammaTable(float g)
{
    int i, inf;
    float g1, g3, level;
    double ginv, f;
    xreal value;
    if ((sv_active ? svs_maxclients : cl_maxclients) != 1) {              /* no unfair settings against other players */
        if (v_brightness.value > 2.0) v_brightness.value = 2;
        if (v_lightgamma.value < 1.8) v_lightgamma.value = 1.8f;
        if (g < 1.8) g = 1.8f;
    }
    if (g > 3.0) g = 3;
    g = 1.0 / g;
    value = v_texgamma.value > 1.8 ? (xreal)v_texgamma.value : 1.8;
    v_texgamma.value = value;
    g1 = value * g;
    v_lightgamma.value = v_lightgamma.value > 1.8 ? (xreal)v_lightgamma.value : 1.8;
    if (v_brightness.value <= 0.0) g3 = 0.125f;
    else if (v_brightness.value > 1.0) g3 = 0.05f;
    else g3 = 0.125 - (xreal)v_brightness.value * v_brightness.value * 0.075;
    for (i = 0; i < 256; i++) {
        inf = xpow(i * (double)(1 / 255.0), g1) * 255.0;
        if (inf < 0) inf = 0;
        else if (inf > 255) inf = 255;
        texgammatable[i] = inf;
    }
    for (i = 0; i < 1024; i++) {
        value = xpow(i * (double)(1 / 1023.0), v_lightgamma.value);
        if (v_brightness.value > 1.0) value *= v_brightness.value;        /* dark places get brighter */
        if (value <= g3) level = value / g3 * 0.125;
        else level = (value - g3) / (1.0 - (xreal)g3) * 0.875 + 0.125;
        inf = xpow(level, g) * 1023.0;
        if (inf < 0) inf = 0;
        else if (inf > 1023) inf = 1023;
        lightgammatable[i] = inf;
    }
    ginv = 1.0 / v_gamma.value;
    for (i = 0; i < 1024; i++) {
        value = i * (double)(1 / 1023.0);
        f = value;
        lineargammatable[i] = xpow(value, v_gamma.value) * 1023.0;
        screengammatable[i] = xpow(f, ginv) * 1023.0;
    }
}

/* 0B5960: V_CheckGamma - new tables if one of the cvars has changed */
int V_CheckGamma(void)
{
    if (old_gamma == v_gamma.value && old_lightgamma == v_lightgamma.value && old_texgamma == v_texgamma.value && old_brightness == v_brightness.value) return 0;
    BuildGammaTable(v_gamma.value);
    old_gamma = v_gamma.value;
    old_texgamma = v_texgamma.value;
    old_lightgamma = v_lightgamma.value;
    old_brightness = v_brightness.value;
    vid_recalc_refdef = 1;
    return 1;
}

/* 0B5A00: V_UpdatePalette */
void V_UpdatePalette(void)
{
    if (!V_CheckGamma()) return;
    v_blend[0] = v_blend[1] = v_blend[2] = v_blend[3] = 0;
    for (int i = 0; i < 256; i++) {
        ramps[0][i] = texgammatable[i];
        ramps[1][i] = texgammatable[i];
        ramps[2][i] = texgammatable[i];
    }
}

/* 0B5AB0: V_SetRefParams - what the client DLL's V_CalcRefdef gets */
void V_SetRefParams(ref_params_t *pRefParams)
{
    memset(pRefParams, 0, sizeof(ref_params_t));
    V_CopyVector(r_refdef_vieworg, pRefParams->vieworg);
    V_CopyVector(r_refdef_viewangles, pRefParams->viewangles);
    V_CopyVector(v_forward, pRefParams->forward);
    V_CopyVector(v_right, pRefParams->right);
    V_CopyVector(v_up, pRefParams->up);
    pRefParams->frametime = host_frametime;
    pRefParams->time = cl_time;
    pRefParams->intermission = cl_intermission != 0;
    pRefParams->paused = cl_paused != 0;
    pRefParams->spectator = cls_spectator != 0;
    pRefParams->onground = cl_onground != -1;
    pRefParams->waterlevel = cl_waterlevel;
    V_CopyVector(cl_simvel, pRefParams->simvel);
    V_CopyVector(cl_simorg, pRefParams->simorg);
    V_CopyVector(cl_viewheight, pRefParams->viewheight);
    pRefParams->idealpitch = cl_idealpitch;
    V_CopyVector(cl_viewangles, pRefParams->cl_viewangles);
    pRefParams->health = cl_stats_health;
    V_CopyVector(cl_crosshairangle, pRefParams->crosshairangle);
    pRefParams->viewsize = scr_viewsize.value;
    V_CopyVector(cl_punchangle, pRefParams->punchangle);
    pRefParams->maxclients = cl_maxclients;
    pRefParams->viewentity = cl_viewentity;
    pRefParams->playernum = cl_playernum;
    pRefParams->max_entities = cl_max_edicts;
    pRefParams->demoplayback = cls_demoplayback;
    pRefParams->hardware = 1;
    pRefParams->smoothing = cl_pushmsec;
    pRefParams->cmd = cl_cmd;
    pRefParams->movevars = movevars;
    pRefParams->viewport[2] = vid_width;
    pRefParams->viewport[3] = vid_height;
}

/* 0B5D10: V_GetRefParams - what it changed */
void V_GetRefParams(const ref_params_t *pRefParams)
{
    V_CopyVector(pRefParams->vieworg, r_refdef_vieworg);
    V_CopyVector(pRefParams->viewangles, r_refdef_viewangles);
    V_CopyVector(pRefParams->forward, v_forward);
    V_CopyVector(pRefParams->right, v_right);
    V_CopyVector(pRefParams->up, v_up);
    V_CopyVector(pRefParams->simvel, cl_simvel);
    V_CopyVector(pRefParams->simorg, cl_simorg);
    V_CopyVector(pRefParams->cl_viewangles, cl_viewangles);
    V_CopyVector(pRefParams->crosshairangle, cl_crosshairangle);
    V_CopyVector(pRefParams->punchangle, cl_punchangle);
    V_CopyVector(pRefParams->viewheight, cl_viewheight);
    for (int i = 0; i < 4; i++) r_refdef_vrect[i] = pRefParams->viewport[i];
    r_refdef_onlyClientDraws = pRefParams->onlyClientDraw;
}

/* 0B5E90: V_RenderView */
void V_RenderView(void)
{
    ref_params_t angles;
    int viewnum = 0, i;
    r_soundOrigin[0] = r_soundOrigin[1] = r_soundOrigin[2] = 0;
    if (con_forcedup || cls_state != 5 || cls_signon != 2) return;
    EF(cl_viewent, ENT_MODEL, model_t *) = CL_GetModelByIndex(cl_stats_weapon);
    EF(cl_viewent, ENT_CURSTATE + ES_MODELINDEX, int) = cl_stats_weapon;
    EF(cl_viewent, ENT_CURSTATE + 0x20, int) = 0;                         /* frame */
    EF(cl_viewent, ENT_CURSTATE + 0x10, short) = 0;
    EF(cl_viewent, ENT_INDEX, int) = cl_playernum + 1;
    V_SetRefParams(&angles);
    do {
        g_bClientDllCall = 1;
        if (cl_funcs_pCalcRefdef) cl_funcs_pCalcRefdef(&angles);
        g_bClientDllCall = 0;
        if (viewnum == 0) {
            float *origin = EV(cl_viewent, ENT_ORIGIN);
            if (!cls_demoplayback) {
                CL_SetDemoViewInfo(&angles, origin, cl_stats_weapon);
            } else if (!cls_spectator) {
                if (!g_pDemoPlayer || !g_demoPlayerActive)
                    CL_DemoInterpolateView(&angles, origin, &cl_stats_weapon);
                else
                    ((void (FS_THISCALL *)(IDemoPlayer *, ref_params_t *, float *, int *))((void *const *)g_pDemoPlayer->vtbl)[36])(g_pDemoPlayer, &angles, origin, &cl_stats_weapon);
                EV(cl_viewent, ENT_ANGLES)[0] = EV(cl_viewent, ENT_CURSTATE + ES_ANGLES)[0] = EV(cl_viewent, ENT_LATCHED_PREVANGLES)[0] = -angles.viewangles[0];
                for (i = 1; i < 3; i++)
                    EV(cl_viewent, ENT_ANGLES)[i] = EV(cl_viewent, ENT_CURSTATE + ES_ANGLES)[i] = EV(cl_viewent, ENT_LATCHED_PREVANGLES)[i] = angles.viewangles[i];
                angles.nextView = 0;
            }
        }
        V_GetRefParams(&angles);
        if (angles.intermission) EF(cl_viewent, ENT_MODEL, model_t *) = NULL;
        else if (!angles.paused && chase_active.value) Chase_Update();
        R_PushDlights();
        if (viewnum == 0 && r_refdef_onlyClientDraws) {
            qglClearColor(0, 0, 0, 0);
            qglClear(GL_COLOR_BUFFER_BIT);
        }
        if (lcd_x.value) {                /* two views on every other line */
            vid_rowbytes <<= 1;
            vid_aspect *= 0.5;
            r_refdef_viewangles[1] -= lcd_yaw.value;
            for (i = 0; i < 3; i++) r_refdef_vieworg[i] -= (xreal)lcd_x.value * angles.right[i];
            R_RenderView();
            vid_buffer += (unsigned)vid_rowbytes >> 1;
            R_PushDlights();
            r_refdef_viewangles[1] += (xreal)lcd_yaw.value * 2;
            for (i = 0; i < 3; i++) r_refdef_vieworg[i] += (xreal)lcd_x.value * angles.right[i] * 2;
            R_RenderView();
            vid_buffer -= (unsigned)vid_rowbytes >> 1;
            r_refdef_vrect[3] <<= 1;
            vid_rowbytes = (unsigned)vid_rowbytes >> 1;
            vid_aspect *= 2;
        } else
            R_RenderView();
        if (!angles.onlyClientDraw) V_CopyVector(r_origin, r_soundOrigin);
        viewnum++;
    } while (angles.nextView);
}

/* 0B6200: V_CalcShake */
void V_CalcShake(void)
{
    float frametime;
    xreal fraction, freq;
    g_pfnCalcShakeHook();
    if (gVShake.time < cl_time || gVShake.duration <= 0 || gVShake.amplitude <= 0 || gVShake.frequency <= 0) {
        if (gVShake.time != 0) {          /* the shake is over */
            gVShake.time = 0;
            gVShake.appliedOffset[0] = gVShake.appliedOffset[1] = gVShake.appliedOffset[2] = 0;
            gVShake.appliedAngle = 0;
        }
        return;
    }
    frametime = cl_time - cl_oldtime;
    if (gVShake.nextShake < cl_time) {
        gVShake.nextShake = (xreal)gVShake.duration / gVShake.frequency + cl_time;       /* sic: hlsdk has 1 / frequency */
        for (int i = 0; i < 3; i++) gVShake.offset[i] = RandomFloat(-gVShake.amplitude, gVShake.amplitude);
        gVShake.angle = RandomFloat(-gVShake.amplitude * 0.25, gVShake.amplitude * 0.25);
    }
    fraction = (cl_time - (xreal)gVShake.time) / gVShake.duration;                       /* from -1 to 0 */
    freq = fraction != 0 ? gVShake.frequency / fraction * gVShake.frequency : 0;
    fraction = fraction * fraction * xsin(freq * cl_time);
    gVShake.appliedOffset[0] = gVShake.offset[0] * fraction;
    gVShake.appliedOffset[1] = gVShake.offset[1] * fraction;
    gVShake.appliedOffset[2] = gVShake.offset[2] * fraction;
    gVShake.appliedAngle = gVShake.angle * fraction;
    gVShake.amplitude -= frametime / ((xreal)gVShake.frequency * gVShake.duration) * gVShake.amplitude;
}

/* 0B63F0: V_ApplyShake */
void V_ApplyShake(float *origin, float *angles, float factor)
{
    g_pfnApplyShakeHook(&origin, &angles, &factor);
    if (origin) {
        origin[0] += (xreal)gVShake.appliedOffset[0] * factor;
        origin[1] += (xreal)gVShake.appliedOffset[1] * factor;
        origin[2] += (xreal)gVShake.appliedOffset[2] * factor;
    }
    if (angles) angles[2] += (xreal)gVShake.appliedAngle * factor;
}

/* 0B6460: V_ScreenShake - user message */
int V_ScreenShake(const char *pszName, int iSize, void *pbuf)
{
    const ScreenShake *shake = pbuf;
    xreal duration = shake->duration * (1 / 4096.0), amplitude;
    gVShake.duration = duration;
    gVShake.time = duration + cl_time;
    amplitude = shake->amplitude * (1 / 4096.0);
    if (amplitude > gVShake.amplitude) gVShake.amplitude = amplitude;     /* a weaker shake does not replace it */
    gVShake.nextShake = 0;
    gVShake.frequency = shake->frequency * (1 / 256.0);
    if (g_pForceFeedback) ForceFeedbackSystem_StartEffect(g_pForceFeedback, 2, 0.8f, 0);
    return 1;
}

/* 0B6500: V_ScreenFade - user message */
int V_ScreenFade(const char *pszName, int iSize, void *pbuf)
{
    const screenfade_t *fade = pbuf;
    xreal end;
    cl_sf.fadeEnd = fade->duration * (1 / 4096.0);
    cl_sf.fadeReset = fade->holdTime * (1 / 4096.0);
    cl_sf.fader = fade->r;
    cl_sf.fadeg = fade->g;
    cl_sf.fadeb = fade->b;
    cl_sf.fadealpha = fade->a;
    cl_sf.fadeFlags = fade->fadeFlags;
    cl_sf.fadeSpeed = 0;
    if (!fade->duration) return 1;
    if (fade->fadeFlags & FFADE_OUT) {
        if (cl_sf.fadeEnd) cl_sf.fadeSpeed = -(cl_sf.fadealpha / (xreal)cl_sf.fadeEnd);
        cl_sf.fadeEnd += cl_time;
        cl_sf.fadeTotalEnd = cl_sf.fadeEnd;
        cl_sf.fadeReset += cl_sf.fadeEnd;
    } else {
        if (cl_sf.fadeEnd) cl_sf.fadeSpeed = cl_sf.fadealpha / (xreal)cl_sf.fadeEnd;
        end = cl_sf.fadeReset + (xreal)cl_time;
        cl_sf.fadeReset = end;
        cl_sf.fadeEnd = end + cl_sf.fadeEnd;
    }
    return 1;
}

/* 0B6630: V_FadeAlpha - how strong the fade colour is now, 0 to 255 */
int V_FadeAlpha(void)
{
    int flags = cl_sf.fadeFlags, alpha;
    if (cl_sf.fadeReset < cl_time && cl_sf.fadeEnd < cl_time && !(flags & FFADE_STAYOUT)) return 0;
    if (flags & FFADE_LONGFADE) cl_sf.fadeFlags = flags &= ~FFADE_LONGFADE;
    if (flags & FFADE_STAYOUT) {
        if ((flags & FFADE_OUT) && cl_sf.fadeTotalEnd > cl_time) {
            alpha = (cl_sf.fadeTotalEnd - (xreal)cl_time) * cl_sf.fadeSpeed + cl_sf.fadealpha;
        } else {
            alpha = cl_sf.fadealpha;
            cl_sf.fadeEnd = cl_time + (xreal)0.1;
        }
    } else {
        xreal f = (cl_sf.fadeEnd - (xreal)cl_time) * cl_sf.fadeSpeed;
        if (flags & FFADE_OUT) f += cl_sf.fadealpha;
        alpha = f;
    }
    if (alpha > cl_sf.fadealpha) alpha = cl_sf.fadealpha;
    if (alpha < 0) alpha = 0;
    return alpha;
}

/* 0B6770: V_InitLevel */
void V_InitLevel(void)
{
    memset(&gVShake, 0, sizeof(gVShake));
    if (v_dark.value) {                   /* begin the level with a slow fade from black */
        xreal reset = cl_time + (xreal)5.0;
        cl_sf.fadealpha = 255;
        cl_sf.fadeSpeed = 51;
        cl_sf.fadeReset = reset;
        cl_sf.fadeEnd = reset + 5.0f;
        v_dark.value = 0;
    } else {
        cl_sf.fadeSpeed = 0;
        cl_sf.fadeEnd = 0;
        cl_sf.fadealpha = 0;
        cl_sf.fadeReset = 0;
    }
    cl_sf.fadeb = 0;
    cl_sf.fadeg = 0;
    cl_sf.fader = 0;
    cl_sf.fadeFlags = 0;
}
