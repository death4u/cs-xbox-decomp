/* cl_util_c2.c - small functions of the client DLL (hlsdk cl_dll/util.cpp, hud_update.cpp, vgui_int.cpp, ev_common.cpp) */
#include "hud_c2.h"
#include "../ui/vgui_c2.h"
#include "xmath_c2.h"
typedef struct { vec3_t origin, viewangles; int iWeaponBits; float fov; } client_data_t;     /* hlsdk engine/cdll_int.h */
typedef struct { int flags, entindex; vec3_t origin, angles, velocity; int ducking; float fparam1, fparam2; int iparam1, iparam2, bparam1, bparam2; } event_args_t;
GLOBAL(kbutton_t, in_attack);
GLOBAL(int, g_runfuncs);                     /* 552C68: first prediction of the command: run sounds and effects */
GLOBAL(local_state_t *, g_finalstate);       /* 552C6C */
GLOBAL(vec3_t, v_angles);
GLOBAL(float, in_fov);                       /* 548E5C */
GLOBAL(float, v_idlescale);
GLOBAL(void *, BorderLayout_vtbl[]);         /* 365C88 */
void CHud_Think(CHud *self); int CL_ButtonBits(int bResetState); void KeyDown(kbutton_t *b);
int ClientSide_RetireWeapon(CBasePlayer *player, CBasePlayerWeapon *weapon);
void CounterStrikeViewport_Initialize(CounterStrikeViewport *self);
CounterStrikeViewport *CounterStrikeViewport_Construct(CounterStrikeViewport *self, int x, int y, int wide, int tall);
#define IN_ATTACK 1

/* 1A74B0: CLIENT_PlaybackEvent - directly queue up an event on the client (com_weapons.cpp: HUD_PlaybackEvent) */
void CLIENT_PlaybackEvent(int flags, const edict_t *pInvoker, int eventindex, float delay, const float *origin, const float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    vec3_t org, ang;
    if (!g_runfuncs || !g_finalstate) return;
    VectorCopy(g_finalstate->playerstate.origin, org);       /* weapon prediction events are assumed to occur at the player's origin */
    VectorCopy(v_angles, ang);
    gEngfuncs.pfnPlaybackEvent(flags, pInvoker, eventindex, delay, org, ang, fparam1, fparam2, iparam1, iparam2, bparam1, bparam2);
}

/* 1A7550: stub_PrecacheModel */
int stub_PrecacheModel(const char *s) { return 0; }

/* 1A7560: stub_NameForFunction */
const char *stub_NameForFunction(unsigned long function) { return "func"; }

/* 1BA750: CBasePlayerWeapon_RetireWeaponClient */
void CBasePlayerWeapon_RetireWeaponClient(CBasePlayerWeapon *self) { ClientSide_RetireWeapon(self->m_pPlayer, self); }

/* 1BA790: VectorAngles */
void VectorAngles(const float *forward, float *angles)
{
    xreal yaw, pitch;
    if (forward[1] == 0 && forward[0] == 0) {
        yaw = 0;
        pitch = forward[2] > 0 ? 90 : 270;
    } else {
        yaw = atan2l(forward[1], forward[0]) * 180.0f * 0.31830988618379067;
        if (yaw < 0) yaw += 360;
        pitch = atan2l(forward[2], xsqrt((xreal)forward[0] * forward[0] + (xreal)forward[1] * forward[1])) * 180.0f * 0.31830988618379067;
        if (pitch < 0) pitch += 360;
    }
    angles[0] = pitch;
    angles[1] = yaw;
    angles[2] = 0;
}

/* 1BA8C0: LoadSprite - the format has a %d for the width of the screen */
int LoadSprite(const char *pszName)
{
    char sz[256];
    sprintf(sz, pszName, g_iScreenWidth);
    return gEngfuncs.pfnSPR_Load(sz);
}

/* 1BAE90: CL_VGui_Startup - makes the panel in which the client DLL shows its windows */
void CL_VGui_Startup(void)
{
    Panel *root = gEngfuncs.VGui_GetPanel();
    FlowLayout *layout;
    CounterStrikeViewport *viewport;
    V_Panel_setBgColor_RGBA(root, 128, 128, 0, 0);
    layout = malloc(sizeof(FlowLayout));     /* BorderLayout has the same members */
    if (layout) {
        layout->vtbl = BorderLayout_vtbl;
        layout->_hgap = 0;
    }
    V_Panel_setLayout(root, layout);
    if (gViewPort) {
        CounterStrikeViewport_Initialize(gViewPort);
        return;
    }
    viewport = malloc(sizeof(CounterStrikeViewport));
    if (viewport) {
        int tall = V_Panel_getTall(root), wide = V_Panel_getWide(root);
        CounterStrikeViewport_Construct(viewport, 0, 0, wide, tall);
    }
    gViewPort = viewport;
    V_Panel_setParent(viewport, root);
}

/* 1BAF80: CHud_UpdateClientData */
int CHud_UpdateClientData(CHud *self, client_data_t *cdata)
{
    int bits;
    VectorCopy(cdata->origin, self->m_vecOrigin);
    VectorCopy(cdata->viewangles, self->m_vecAngles);
    self->m_iKeyBits = CL_ButtonBits(0);
    self->m_iWeaponBits = cdata->iWeaponBits;
    in_fov = cdata->fov;
    CHud_Think(self);
    cdata->fov = self->m_iFOV;
    v_idlescale = self->m_iConcussionEffect;
    bits = self->m_iKeyBits;                 /* CL_ResetButtonBits */
    if ((CL_ButtonBits(0) ^ bits) & IN_ATTACK) {
        if (bits & IN_ATTACK) in_attack.state &= ~7;     /* the other way round than on the PC */
        else KeyDown(&in_attack);
    }
    return 1;                                /* return 1 if in anything in the client_data struct has been changed */
}

/* 1BB990: TimedList_Add; false if the list is full */
byte TimedList_Add(TimedList *self, float time)
{
    TimedItem *item;
    if (self->m_nCount >= self->m_nMax) return FALSE;
    item = malloc(sizeof(TimedItem));
    if (item) item->time = time;
    if (!self->m_pFirst) {
        self->m_pFirst = item;
        item->next = NULL;
        item->prev = NULL;
    } else {
        self->m_pLast->next = item;
        item->prev = self->m_pLast;
    }
    self->m_pLast = self->m_pCurrent = item;
    self->m_nCount++;
    return TRUE;
}

/* seeing through the eyes of g_iUser2 */
static inline int IsFirstPersonSpec(void) { return g_iUser1 == OBS_IN_EYE || (g_iUser1 && gHUD.m_Spectator.m_pip->value == INSET_IN_EYE); }

/* 1BBA20: EV_IsLocal */
int EV_IsLocal(int idx)
{
    if (IsFirstPersonSpec()) return g_iUser2 == idx;
    return gEngfuncs.pEventAPI->EV_IsLocal(idx - 1) != 0;
}

/* 1BBA70: EV_GetGunPosition - figure out the height of the gun */
void EV_GetGunPosition(const event_args_t *args, float *pos, const float *origin)
{
    int idx = args->entindex;
    vec3_t view_ofs = { 0, 0, 17 /* DEFAULT_VIEWHEIGHT */ };
    if (idx >= 1 && idx <= gEngfuncs.GetMaxClients()) {
        if (EV_IsLocal(idx) && !IsFirstPersonSpec())
            gEngfuncs.pEventAPI->EV_LocalPlayerViewheight(view_ofs);     /* grab predicted result for local player */
        else if (args->ducking == 1)
            view_ofs[2] = 12;                /* VEC_DUCK_VIEW */
    }
    pos[0] = (xreal)view_ofs[0] + origin[0];
    pos[1] = (xreal)view_ofs[1] + origin[1];
    pos[2] = (xreal)view_ofs[2] + origin[2];
}

/* 1BBB10: EV_EjectBrass - bullet shell casings; those of the local player always fly */
void EV_EjectBrass(int idx, float *origin, float *velocity, float rotation, int turn, int model, int soundtype)
{
    vec3_t angles = { 0, rotation, 0 };
    TEMPENTITY *shell;
    if (!EV_IsLocal(idx) && g_Shells.m_nCount >= g_Shells.m_nMax) return;
    TimedList_Add(&g_Shells, gHUD.m_flTime);
    shell = gEngfuncs.pEfxAPI->R_TempModel(origin, velocity, angles, 2, model, soundtype);
    if (shell) {
        shell->entity.baseline.angles[0] *= (xreal)turn;
        shell->entity.baseline.angles[1] *= (xreal)turn;
        shell->entity.baseline.angles[2] *= (xreal)turn;
    }
}

/* 1BBBF0: EV_GetDefaultShellInfo - determine where to eject shells from; velocity is halved */
void EV_GetDefaultShellInfo(const event_args_t *args, const float *origin, float *velocity, float *ShellVelocity, float *ShellOrigin,
    const float *forward, const float *right, const float *up, float forwardScale, float upScale, float rightScale, byte bReverseDirection)
{
    int i, idx = args->entindex;
    vec3_t view_ofs = { 0, 0, 28 };
    float fR, fU;
    xreal fF;
    if (idx >= 1 && idx <= gEngfuncs.GetMaxClients()) {
        if (EV_IsLocal(idx)) gEngfuncs.pEventAPI->EV_LocalPlayerViewheight(view_ofs);
        else if (args->ducking == 1) view_ofs[2] = 12;
    }
    fR = (xreal)gEngfuncs.pfnRandomFloat(50, 90) * (rightScale > 0 ? -1.0f : 1.0f);
    fU = gEngfuncs.pfnRandomFloat(75, 175);
    fF = gEngfuncs.pfnRandomFloat(25, 150);
    for (i = 0; i < 3; i++) velocity[i] *= 0.5f;
    for (i = 0; i < 3; i++) {
        if (bReverseDirection == TRUE)
            ShellVelocity[i] = (xreal)velocity[i] - (xreal)fR * right[i] + fF * forward[i] + (xreal)fU * up[i];
        else
            ShellVelocity[i] = fF * forward[i] + (xreal)fR * right[i] + (xreal)fU * up[i] + velocity[i];
        ShellOrigin[i] = (xreal)forwardScale * forward[i] + (xreal)rightScale * right[i] + (xreal)upScale * up[i] + (xreal)velocity[i] * 0.2f + origin[i] + view_ofs[i];
    }
}
