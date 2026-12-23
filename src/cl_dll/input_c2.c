/* input_c2.c: button state and the user commands of the client DLL (hlsdk cl_dll/input.cpp) */
#include "cl_dll_c2.h"
typedef void (*voidfn_t)(void);
enum { IN_CANCEL = 1 << 6, IN_LEFT = 1 << 7, IN_RIGHT = 1 << 8, IN_ALT1 = 1 << 14 };
GLOBAL(kbutton_t, in_break); GLOBAL(kbutton_t, in_klook); GLOBAL(kbutton_t, in_jlook); GLOBAL(kbutton_t, in_mlook); GLOBAL(kbutton_t, in_up); GLOBAL(kbutton_t, in_down); GLOBAL(kbutton_t, in_left); GLOBAL(kbutton_t, in_right); GLOBAL(kbutton_t, in_forward); GLOBAL(kbutton_t, in_back); GLOBAL(kbutton_t, in_lookup); GLOBAL(kbutton_t, in_lookdown); GLOBAL(kbutton_t, in_moveleft); GLOBAL(kbutton_t, in_moveright); GLOBAL(kbutton_t, in_speed); GLOBAL(kbutton_t, in_strafe); GLOBAL(kbutton_t, in_attack2); GLOBAL(kbutton_t, in_use); GLOBAL(kbutton_t, in_jump); GLOBAL(kbutton_t, in_duck); GLOBAL(kbutton_t, in_fastlook); GLOBAL(kbutton_t, in_reload); GLOBAL(kbutton_t, in_alt1); GLOBAL(kbutton_t, in_graph); GLOBAL(kbutton_t, in_attack); GLOBAL(kbutton_t, in_score); GLOBAL(kbutton_t, in_buymenu);
GLOBAL(cvar_t *, lookstrafe); GLOBAL(cvar_t *, lookspring); GLOBAL(cvar_t *, cl_anglespeedkey); GLOBAL(cvar_t *, cl_yawspeed); GLOBAL(cvar_t *, cl_pitchspeed); GLOBAL(cvar_t *, cl_upspeed); GLOBAL(cvar_t *, cl_forwardspeed); GLOBAL(cvar_t *, cl_backspeed); GLOBAL(cvar_t *, cl_sidespeed); GLOBAL(cvar_t *, cl_movespeedkey); GLOBAL(cvar_t *, cl_pitchup); GLOBAL(cvar_t *, cl_pitchdown); GLOBAL(cvar_t *, cl_vsmoothing); GLOBAL(cvar_t *, m_pitch); GLOBAL(cvar_t *, m_yaw); GLOBAL(cvar_t *, m_forward); GLOBAL(cvar_t *, m_side);
GLOBAL(cvar_t *, in_joystick);               /* 5437E4 */
GLOBAL(cvar_t *, aim_enable);                /* 543A0C (name guessed): switched by the profile option */
GLOBAL(int, in_impulse); GLOBAL(int, in_cancel); GLOBAL(int, g_weaponselect);
GLOBAL(kblist_t *, g_kbkeys);                /* 552BB4 */
GLOBAL(CounterStrikeViewport *, gViewPort);  /* 552B7C */
GLOBAL(CVoiceStatus, g_ClientVoiceMgr);
GLOBAL(int, g_bScoreboardOpen);
GLOBAL(stopwatch_t, g_BuyMenuButtonTime);    /* 552E68: how long +buymenu is held */
GLOBAL(void *, g_pJoystickConfig); GLOBAL(void *, g_pForceFeedback);   /* 552C9C, 552C70 */
GLOBAL(int, g_bShutdownHook); GLOBAL(voidfn_t, g_pfnShutdownHook);   /* 55184C, 7D6CC8 */
GLOBAL(float, s_flFireUntil); GLOBAL(float, s_flUseDelay);                 /* 5BDA64, 5BDA68 */
GLOBAL(vec3_t, s_oldangles); GLOBAL(int, s_oldangles_init);                /* static of CL_CreateMove */
GLOBAL(ProfileOptions, g_ProfileOptions);
void CHudSpectator_HandleButtonsDown(CHudSpectator *self, int ButtonPressed);
int CounterStrikeViewport_KeyInput(CounterStrikeViewport *self, int down, int keynum, const char *pszCurrentBinding);
void ScorePanel_Open(void *self); void BuyMenu_ButtonUp(void);
void JoystickConfig_SetForwardAxis(void *self, const char *axis); void JoystickConfig_SetLookAxis(void *self, const char *axis); void JoystickConfig_SetSideAxis(void *self, const char *axis); void JoystickConfig_SetTurnAxis(void *self, const char *axis);
void Cmd_ExecuteString(const char *text, int src);
void CAM_Init(void); void V_Init(void); void IN_Init(void); void IN_Move(float frametime, usercmd_t *cmd);
void ForceFeedback_Init(void); void JoystickConfig_Init(void); void JoystickConfig_Load(int stickLayout, int buttonLayout); void IN_SetSensitivityLevel(int level);
int QueryPerformanceCounter(void *count); int isalnum(int c); long atol(const char *s);
#define FCVAR_ARCHIVE 1
#define BUTTON_DOWN 1
#define BUTTON_IMPULSE_DOWN 2
#define BUTTON_IMPULSE_UP 4

/* 18F600: UTIL_ReplaceKeyBindings (replace every "+command" of a hint by "[key]"; the result is allocated) */
int UTIL_ReplaceKeyBindings(const char *pszText, char **ppszResult)
{
    char szOut[4096], szBinding[64], *out = szOut;
    if (!ppszResult)
        return FALSE;
    *ppszResult = NULL;
    while (*pszText) {
        if (*pszText != '+') {
            *out++ = *pszText++;
            continue;
        }
        char *b = szBinding;
        do {
            if ((!isalnum(*pszText) && b != szBinding) || b - szBinding >= (int)sizeof(szBinding) - 1)
                break;
            *b++ = *pszText++;
        } while (*pszText);
        *b = '\0';
        const char *key = szBinding[1] ? gEngfuncs.Key_LookupBinding(szBinding + 1) : NULL;   /* without the '+' */
        if (key)
            *out++ = '[';
        for (const char *s = key ? key : szBinding; *s; s++)
            *out++ = *s;
        if (key)
            *out++ = ']';
    }
    *out = '\0';
    char *result = malloc(strlen_(szOut) + 1);
    strcpy_(result, szOut);
    *ppszResult = result;
    return TRUE;
}

/* 18F750: KB_Find (the button of a name the engine may ask for) */
kbutton_t *KB_Find(const char *name)
{
    for (kblist_t *p = g_kbkeys; p; p = p->next)
        if (!stricmp(name, p->name))
            return p->pkey;
    return NULL;
}

/* 18F790: KB_Add */
void KB_Add(const char *name, kbutton_t *pkb)
{
    if (KB_Find(name))
        return;
    kblist_t *p = malloc(sizeof(kblist_t));
    memset(p, 0, sizeof(*p));
    strcpy_(p->name, name);
    p->pkey = pkb;
    p->next = g_kbkeys;
    g_kbkeys = p;
}

/* 18F7F0: KB_Shutdown */
void KB_Shutdown(void)
{
    kblist_t *p = g_kbkeys, *n;
    for (; p; p = n) {
        n = p->next;
        free(p);
    }
    g_kbkeys = NULL;
}

/* 18F820: KeyDown (the command's argument is the number of the key; typed at the console it has none) */
void KeyDown(kbutton_t *b)
{
    const char *c = gEngfuncs.Cmd_Argv(1);
    int k = c[0] ? atol(c) : -1;
    if (k == b->down[0] || k == b->down[1])
        return;                              /* repeating key */
    if (!b->down[0])
        b->down[0] = k;
    else if (!b->down[1])
        b->down[1] = k;
    else {
        gEngfuncs.Con_DPrintf("Three keys down for a button '%c' '%c' '%c'!\n", b->down[0], b->down[1], c);
        return;
    }
    if (b->state & BUTTON_DOWN)
        return;
    b->state |= BUTTON_DOWN | BUTTON_IMPULSE_DOWN;
}

/* 18F880: KeyUp */
void KeyUp(kbutton_t *b)
{
    const char *c = gEngfuncs.Cmd_Argv(1);
    if (!c[0]) {                             /* typed manually at the console: unstick everything */
        b->down[0] = b->down[1] = 0;
        b->state = BUTTON_IMPULSE_UP;
        return;
    }
    int k = atol(c);
    if (b->down[0] == k)
        b->down[0] = 0;
    else if (b->down[1] == k)
        b->down[1] = 0;
    else
        return;                              /* key up without a corresponding down (menu pass through) */
    if (b->down[0] || b->down[1])
        return;                              /* some other key is still holding it down */
    if (!(b->state & BUTTON_DOWN))
        return;
    b->state &= ~BUTTON_DOWN;
    b->state |= BUTTON_IMPULSE_UP;
}

/* 18F8F0: HUD_Key_Event (return 1 to let the engine handle the key) */
int HUD_Key_Event(int down, int keynum, const char *pszCurrentBinding) { return gViewPort ? CounterStrikeViewport_KeyInput(gViewPort, down, keynum, pszCurrentBinding) : 1; }

/* CHudSpectator::HandleButtonsUp */
static void CHudSpectator_HandleButtonsUp(CHudSpectator *self, int ButtonPressed)
{
    if (!gViewPort || !(V_Panel_isVisible(gViewPort->m_pSpectatorPanel) & 0xFF))
        return;
    if (ButtonPressed & (IN_FORWARD | IN_BACK))
        self->m_zoomDelta = 0;
    if (ButtonPressed & (IN_MOVELEFT | IN_MOVERIGHT))
        self->m_moveDelta = 0;
}

/* 18F920: IN_BreakDown */
void IN_BreakDown(void) { KeyDown(&in_break); }
/* 18F930: IN_BreakUp */
void IN_BreakUp(void) { KeyUp(&in_break); }
/* 18F940: IN_KLookDown */
void IN_KLookDown(void) { KeyDown(&in_klook); }
/* 18F950: IN_KLookUp */
void IN_KLookUp(void) { KeyUp(&in_klook); }
/* 18F960: IN_JLookDown */
void IN_JLookDown(void) { KeyDown(&in_jlook); }
/* 18F970: IN_JLookUp */
void IN_JLookUp(void) { KeyUp(&in_jlook); }
/* 18F980: IN_MLookDown */
void IN_MLookDown(void) { KeyDown(&in_mlook); }
/* 18FE70: IN_MLookUp */
void IN_MLookUp(void) { KeyUp(&in_mlook); }
/* 18F990: IN_UpDown */
void IN_UpDown(void) { KeyDown(&in_up); }
/* 18F9A0: IN_UpUp */
void IN_UpUp(void) { KeyUp(&in_up); }
/* 18F9B0: IN_DownDown */
void IN_DownDown(void) { KeyDown(&in_down); }
/* 18F9C0: IN_DownUp */
void IN_DownUp(void) { KeyUp(&in_down); }
/* 18F9D0: IN_LeftDown */
void IN_LeftDown(void) { KeyDown(&in_left); }
/* 18F9E0: IN_LeftUp */
void IN_LeftUp(void) { KeyUp(&in_left); }
/* 18F9F0: IN_RightDown */
void IN_RightDown(void) { KeyDown(&in_right); }
/* 18FA00: IN_RightUp */
void IN_RightUp(void) { KeyUp(&in_right); }
/* 18FA10: IN_ForwardDown */
void IN_ForwardDown(void) { KeyDown(&in_forward); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_FORWARD); }
/* 18FA30: IN_ForwardUp */
void IN_ForwardUp(void) { KeyUp(&in_forward); CHudSpectator_HandleButtonsUp(&gHUD.m_Spectator, IN_FORWARD); }
/* 18FA60: IN_BackDown */
void IN_BackDown(void) { KeyDown(&in_back); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_BACK); }
/* 18FA80: IN_BackUp */
void IN_BackUp(void) { KeyUp(&in_back); CHudSpectator_HandleButtonsUp(&gHUD.m_Spectator, IN_BACK); }
/* 18FAB0: IN_LookupDown */
void IN_LookupDown(void) { KeyDown(&in_lookup); }
/* 18FAC0: IN_LookupUp */
void IN_LookupUp(void) { KeyUp(&in_lookup); }
/* 18FAD0: IN_LookdownDown */
void IN_LookdownDown(void) { KeyDown(&in_lookdown); }
/* 18FAE0: IN_LookdownUp */
void IN_LookdownUp(void) { KeyUp(&in_lookdown); }
/* 18FAF0: IN_MoveleftDown */
void IN_MoveleftDown(void) { KeyDown(&in_moveleft); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_MOVELEFT); }
/* 18FB10: IN_MoveleftUp */
void IN_MoveleftUp(void) { KeyUp(&in_moveleft); CHudSpectator_HandleButtonsUp(&gHUD.m_Spectator, IN_MOVELEFT); }
/* 18FB40: IN_MoverightDown */
void IN_MoverightDown(void) { KeyDown(&in_moveright); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_MOVERIGHT); }
/* 18FB60: IN_MoverightUp */
void IN_MoverightUp(void) { KeyUp(&in_moveright); CHudSpectator_HandleButtonsUp(&gHUD.m_Spectator, IN_MOVERIGHT); }
/* 18FB90: IN_SpeedDown */
void IN_SpeedDown(void) { KeyDown(&in_speed); }
/* 18FBA0: IN_SpeedUp */
void IN_SpeedUp(void) { KeyUp(&in_speed); }
/* 18FBB0: IN_StrafeDown */
void IN_StrafeDown(void) { KeyDown(&in_strafe); }
/* 18FBC0: IN_StrafeUp */
void IN_StrafeUp(void) { KeyUp(&in_strafe); }
/* 18FBD0: IN_Attack2Down */
void IN_Attack2Down(void) { KeyDown(&in_attack2); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_ATTACK2); }
/* 18FBF0: IN_Attack2Up */
void IN_Attack2Up(void) { KeyUp(&in_attack2); }
/* 18FC00: IN_UseDown */
void IN_UseDown(void) { KeyDown(&in_use); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_USE); }
/* 18FC20: IN_UseUp */
void IN_UseUp(void) { KeyUp(&in_use); }
/* 18FC30: IN_JumpDown */
void IN_JumpDown(void) { KeyDown(&in_jump); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_JUMP); }
/* 18FC50: IN_JumpUp */
void IN_JumpUp(void) { KeyUp(&in_jump); }
/* 18FC60: IN_DuckDown */
void IN_DuckDown(void) { KeyDown(&in_duck); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_DUCK); }
/* 18FC80: IN_DuckUp */
void IN_DuckUp(void) { KeyUp(&in_duck); }
/* 18FCA0: IN_FastLookDown */
void IN_FastLookDown(void) { KeyDown(&in_fastlook); }
/* 18FC90: IN_FastLookUp */
void IN_FastLookUp(void) { KeyUp(&in_fastlook); }
/* 18FD20: IN_ReloadDown */
void IN_ReloadDown(void) { KeyDown(&in_reload); }
/* 18FD30: IN_ReloadUp */
void IN_ReloadUp(void) { KeyUp(&in_reload); }
/* 18FD40: IN_Alt1Down */
void IN_Alt1Down(void) { KeyDown(&in_alt1); }
/* 18FD50: IN_Alt1Up */
void IN_Alt1Up(void) { KeyUp(&in_alt1); }
/* 18FD60: IN_GraphDown */
void IN_GraphDown(void) { KeyDown(&in_graph); }
/* 18FD70: IN_GraphUp */
void IN_GraphUp(void) { KeyUp(&in_graph); }
/* 18FD80: IN_AttackDown */
void IN_AttackDown(void) { KeyDown(&in_attack); CHudSpectator_HandleButtonsDown(&gHUD.m_Spectator, IN_ATTACK); }
/* 18FDA0: IN_AttackUp */
void IN_AttackUp(void) { KeyUp(&in_attack); in_cancel = 0; }

/* 18FCD0: IN_BuyMenuDown */
void IN_BuyMenuDown(void)
{
    long long now;
    KeyDown(&in_buymenu);
    g_BuyMenuButtonTime.elapsed = 0;
    QueryPerformanceCounter(&now);
    g_BuyMenuButtonTime.start = now;
    g_BuyMenuButtonTime.running = TRUE;
}

/* 18FCB0: IN_BuyMenuUp */
void IN_BuyMenuUp(void)
{
    KeyUp(&in_buymenu);
    BuyMenu_ButtonUp();
}

/* 18FDC0: IN_Impulse */
void IN_Impulse(void) { in_impulse = atol(gEngfuncs.Cmd_Argv(1)); }

/* 18FDE0: IN_ScoreDown */
void IN_ScoreDown(void)
{
    KeyDown(&in_score);
    if (gViewPort && gViewPort->m_pScoreBoard && gEngfuncs.GetMaxClients() > 1)
        ScorePanel_Open(gViewPort->m_pScoreBoard);
}

/* 18FE20: IN_ScoreUp */
void IN_ScoreUp(void)
{
    KeyUp(&in_score);
    if (!gViewPort || g_bScoreboardOpen || !gViewPort->m_pScoreBoard)
        return;
    V_Panel_setVisible(gViewPort->m_pScoreBoard, FALSE);
    g_ClientVoiceMgr.m_bInSquelchMode = FALSE;   /* CVoiceStatus::StopSquelchMode */
    V_IVoiceStatusHelper_UpdateCursorState(g_ClientVoiceMgr.m_pHelper);
}

/* 18FE80: IN_SetForwardAxis (cl_forwardaxis <axis>: which stick axis moves the player forward) */
void IN_SetForwardAxis(void)
{
    if (gEngfuncs.Cmd_Argc() == 2 && g_pJoystickConfig)
        JoystickConfig_SetForwardAxis(g_pJoystickConfig, gEngfuncs.Cmd_Argv(1));
}

/* 18FEC0: IN_SetLookAxis */
void IN_SetLookAxis(void)
{
    if (gEngfuncs.Cmd_Argc() == 2 && g_pJoystickConfig)
        JoystickConfig_SetLookAxis(g_pJoystickConfig, gEngfuncs.Cmd_Argv(1));
}

/* 18FF00: IN_SetSideAxis */
void IN_SetSideAxis(void)
{
    if (gEngfuncs.Cmd_Argc() == 2 && g_pJoystickConfig)
        JoystickConfig_SetSideAxis(g_pJoystickConfig, gEngfuncs.Cmd_Argv(1));
}

/* 18FF40: IN_SetTurnAxis */
void IN_SetTurnAxis(void)
{
    if (gEngfuncs.Cmd_Argc() == 2 && g_pJoystickConfig)
        JoystickConfig_SetTurnAxis(g_pJoystickConfig, gEngfuncs.Cmd_Argv(1));
}

/* 18FF80: CL_KeyState (0.25 if a key was pressed and released during the frame, 0.5 if it was pressed and held, 0 if held then
 * released, and 1.0 if held for the entire time) */
float CL_KeyState(kbutton_t *key)
{
    float val;
    int impulsedown = key->state & BUTTON_IMPULSE_DOWN, impulseup = key->state & BUTTON_IMPULSE_UP, down = key->state & BUTTON_DOWN;
    if (impulsedown && !impulseup)
        val = down ? 0.5f : 0;               /* pressed and held this frame? */
    else if (impulseup && !impulsedown)
        val = 0;                             /* released this frame? */
    else if (!impulsedown && !impulseup)
        val = down ? 1.0f : 0;               /* held the entire frame? */
    else
        val = down ? 0.75f : 0.25f;          /* released and re-pressed this frame, or pressed and released */
    key->state &= BUTTON_DOWN;               /* clear impulses */
    return val;
}

/* 18FFF0: CL_AdjustAngles (moves the local angle positions) */
void CL_AdjustAngles(float frametime, float *viewangles)
{
    float speed = in_speed.state & 1 ? frametime * cl_anglespeedkey->value : frametime;
    if (!(in_strafe.state & 1)) {
        viewangles[YAW] = viewangles[YAW] - (xreal)CL_KeyState(&in_right) * cl_yawspeed->value * speed;
        viewangles[YAW] = (360.0 / 65536) * ((int)(((xreal)CL_KeyState(&in_left) * cl_yawspeed->value * speed + viewangles[YAW]) * (65536 / 360.0)) & 65535);   /* anglemod */
    }
    if (in_klook.state & 1) {
        viewangles[PITCH] = viewangles[PITCH] - (xreal)CL_KeyState(&in_forward) * cl_pitchspeed->value * speed;
        viewangles[PITCH] = (xreal)CL_KeyState(&in_back) * cl_pitchspeed->value * speed + viewangles[PITCH];
    }
    float up = CL_KeyState(&in_lookup), down = CL_KeyState(&in_lookdown);
    xreal pitch = viewangles[PITCH] - (xreal)up * cl_pitchspeed->value * speed + (xreal)down * cl_pitchspeed->value * speed;
    viewangles[PITCH] = pitch;
    if (pitch > cl_pitchdown->value)
        viewangles[PITCH] = cl_pitchdown->value;
    if (-cl_pitchup->value > viewangles[PITCH])
        viewangles[PITCH] = -cl_pitchup->value;
    if (viewangles[ROLL] > 50)
        viewangles[ROLL] = 50;
    if (viewangles[ROLL] < -50)
        viewangles[ROLL] = -50;
}

/* 190400: CL_UseButtons (the use button of the Xbox does what the icon on the HUD shows; returns the buttons to send) */
int CL_UseButtons(void)
{
    enum { USE_SWITCH_TO_C4 = 1, USE_FIRE, USE_HOLD, USE_PRESS, USE_RELOAD };
    if (!gpGlobals || !g_pClientGlobals)
        return 0;
    if (in_use.state & 3)
        switch (gHUD.m_bUseIconActive & 1 ? gHUD.m_iUseAction : USE_RELOAD) {
        case USE_SWITCH_TO_C4:
            if (in_use.state & 2) {
                Cmd_ExecuteString("weapon_c4", 1);
                s_flUseDelay = gpGlobals->time + 0.25f;
            }
            return 0;
        case USE_FIRE:
            in_attack.state = 0;
            in_attack.down[0] = 0;
            in_attack.down[1] = 0;
            s_flUseDelay = gpGlobals->time + 0.25f;
            s_flFireUntil = gpGlobals->time + 10.0f;
            return IN_ATTACK;
        case USE_HOLD:
            return IN_USE;
        case USE_PRESS:
            return in_use.state & 2 ? IN_USE : 0;
        case USE_RELOAD:
            return in_use.state & 2 ? IN_RELOAD : 0;
        default:
            return 0;
        }
    if (s_flFireUntil > gpGlobals->time && in_attack.down[0] == -1) {
        in_attack.down[0] = 0;
        in_attack.down[1] = 0;
        in_attack.state = 0;
    }
    if (s_flUseDelay > 0 && s_flUseDelay < gpGlobals->time)
        s_flUseDelay = 0;
    return 0;
}

/* 190550: CL_ButtonBits (the bit field with all button states; the reset clears the "impulse down" of the buttons) */
int CL_ButtonBits(int bResetState)
{
    int bits = CL_UseButtons();
    if (in_attack.state & 3) bits |= IN_ATTACK;
    if (in_duck.state & 3) bits |= IN_DUCK;
    if (in_jump.state & 3) bits |= IN_JUMP;
    if (in_forward.state & 3) bits |= IN_FORWARD;
    if (in_back.state & 3) bits |= IN_BACK;
    if (in_reload.state & 3) bits |= IN_RELOAD;
    if (in_cancel) bits |= IN_CANCEL;
    if (in_left.state & 3) bits |= IN_LEFT;
    if (in_right.state & 3) bits |= IN_RIGHT;
    if (in_moveleft.state & 3) bits |= IN_MOVELEFT;
    if (in_moveright.state & 3) bits |= IN_MOVERIGHT;
    if (in_attack2.state & 3) bits |= IN_ATTACK2;
    if (in_alt1.state & 3) bits |= IN_ALT1;
    if (in_score.state & 3) bits |= IN_SCORE;
    if (gHUD.m_iHealth <= 0 || g_bScoreboardOpen)   /* dead, or in the intermission: show the scores */
        bits |= IN_SCORE;
    if (bResetState) {
        in_attack.state &= ~2;
        in_duck.state &= ~2;
        in_jump.state &= ~2;
        in_forward.state &= ~2;
        in_back.state &= ~2;
        in_use.state &= ~2;
        in_left.state &= ~2;
        in_right.state &= ~2;
        in_moveleft.state &= ~2;
        in_moveright.state &= ~2;
        in_attack2.state &= ~2;
        in_reload.state &= ~2;
        in_alt1.state &= ~2;
        in_score.state &= ~2;
    }
    return bits;
}

/* 190150: CL_CreateMove (send the intended movement message to the server; active: client data is present and not in a demo) */
void CL_CreateMove(float frametime, usercmd_t *cmd, int active)
{
    vec3_t viewangles;
    if (!(s_oldangles_init & 1))
        s_oldangles_init |= 1;
    if (active) {
        gEngfuncs.GetViewAngles(viewangles);
        CL_AdjustAngles(frametime, viewangles);
        memset(cmd, 0, sizeof(*cmd));
        gEngfuncs.SetViewAngles(viewangles);
        if (in_strafe.state & 1) {
            cmd->sidemove = (xreal)CL_KeyState(&in_right) * cl_sidespeed->value + cmd->sidemove;
            cmd->sidemove = cmd->sidemove - (xreal)CL_KeyState(&in_left) * cl_sidespeed->value;
        }
        cmd->sidemove = (xreal)CL_KeyState(&in_moveright) * cl_sidespeed->value + cmd->sidemove;
        cmd->sidemove = cmd->sidemove - (xreal)CL_KeyState(&in_moveleft) * cl_sidespeed->value;
        cmd->upmove = (xreal)CL_KeyState(&in_up) * cl_upspeed->value + cmd->upmove;
        cmd->upmove = cmd->upmove - (xreal)CL_KeyState(&in_down) * cl_upspeed->value;
        if (!(in_klook.state & 1)) {
            cmd->forwardmove = (xreal)CL_KeyState(&in_forward) * cl_forwardspeed->value + cmd->forwardmove;
            cmd->forwardmove = cmd->forwardmove - (xreal)CL_KeyState(&in_back) * cl_backspeed->value;
        }
        IN_Move(frametime, cmd);             /* let the controller move the player */
        float spd = gEngfuncs.GetClientMaxspeed();
        if (spd != 0) {                      /* clip to maxspeed */
            xreal fmov = sqrtl((xreal)cmd->forwardmove * cmd->forwardmove + (xreal)cmd->upmove * cmd->upmove + (xreal)cmd->sidemove * cmd->sidemove);
            if (fmov > spd) {
                xreal fratio = spd / fmov;
                cmd->forwardmove = fratio * cmd->forwardmove;
                cmd->sidemove = fratio * cmd->sidemove;
                cmd->upmove = fratio * cmd->upmove;
            }
        }
        if (in_speed.state & 1) {
            cmd->forwardmove *= cl_movespeedkey->value;
            cmd->sidemove *= cl_movespeedkey->value;
            cmd->upmove *= cl_movespeedkey->value;
        }
    } else
        IN_Move(frametime, cmd);
    cmd->impulse = in_impulse;
    in_impulse = 0;
    cmd->weaponselect = g_weaponselect;
    g_weaponselect = 0;
    cmd->buttons = CL_ButtonBits(1);
    if (g_ClientVoiceMgr.m_bInSquelchMode)   /* the player list is open: ignore the attack button */
        cmd->buttons &= ~IN_ATTACK;
    if (in_joystick->value) {                /* the server looks at the buttons, not at the speed */
        if (cmd->forwardmove > 0)
            cmd->buttons |= IN_FORWARD;
        else if (cmd->forwardmove < 0)
            cmd->buttons |= IN_BACK;
    }
    gEngfuncs.GetViewAngles(viewangles);
    if (gHUD.m_iHealth > 0) {                /* the dead cannot turn */
        VectorCopy(viewangles, cmd->viewangles);
        VectorCopy(viewangles, s_oldangles);
    } else
        VectorCopy(s_oldangles, cmd->viewangles);
}

/* 190690: InitInput */
void InitInput(void)
{
    gEngfuncs.pfnAddCommand("+moveup", IN_UpDown);
    gEngfuncs.pfnAddCommand("-moveup", IN_UpUp);
    gEngfuncs.pfnAddCommand("+movedown", IN_DownDown);
    gEngfuncs.pfnAddCommand("-movedown", IN_DownUp);
    gEngfuncs.pfnAddCommand("+left", IN_LeftDown);
    gEngfuncs.pfnAddCommand("-left", IN_LeftUp);
    gEngfuncs.pfnAddCommand("+right", IN_RightDown);
    gEngfuncs.pfnAddCommand("-right", IN_RightUp);
    gEngfuncs.pfnAddCommand("+forward", IN_ForwardDown);
    gEngfuncs.pfnAddCommand("-forward", IN_ForwardUp);
    gEngfuncs.pfnAddCommand("+back", IN_BackDown);
    gEngfuncs.pfnAddCommand("-back", IN_BackUp);
    gEngfuncs.pfnAddCommand("+lookup", IN_LookupDown);
    gEngfuncs.pfnAddCommand("-lookup", IN_LookupUp);
    gEngfuncs.pfnAddCommand("+lookdown", IN_LookdownDown);
    gEngfuncs.pfnAddCommand("-lookdown", IN_LookdownUp);
    gEngfuncs.pfnAddCommand("+strafe", IN_StrafeDown);
    gEngfuncs.pfnAddCommand("-strafe", IN_StrafeUp);
    gEngfuncs.pfnAddCommand("+moveleft", IN_MoveleftDown);
    gEngfuncs.pfnAddCommand("-moveleft", IN_MoveleftUp);
    gEngfuncs.pfnAddCommand("+moveright", IN_MoverightDown);
    gEngfuncs.pfnAddCommand("-moveright", IN_MoverightUp);
    gEngfuncs.pfnAddCommand("+speed", IN_SpeedDown);
    gEngfuncs.pfnAddCommand("-speed", IN_SpeedUp);
    gEngfuncs.pfnAddCommand("+attack", IN_AttackDown);
    gEngfuncs.pfnAddCommand("-attack", IN_AttackUp);
    gEngfuncs.pfnAddCommand("+attack2", IN_Attack2Down);
    gEngfuncs.pfnAddCommand("-attack2", IN_Attack2Up);
    gEngfuncs.pfnAddCommand("+use", IN_UseDown);
    gEngfuncs.pfnAddCommand("-use", IN_UseUp);
    gEngfuncs.pfnAddCommand("+jump", IN_JumpDown);
    gEngfuncs.pfnAddCommand("-jump", IN_JumpUp);
    gEngfuncs.pfnAddCommand("impulse", IN_Impulse);
    gEngfuncs.pfnAddCommand("+klook", IN_KLookDown);
    gEngfuncs.pfnAddCommand("-klook", IN_KLookUp);
    gEngfuncs.pfnAddCommand("+mlook", IN_MLookDown);
    gEngfuncs.pfnAddCommand("-mlook", IN_MLookUp);
    gEngfuncs.pfnAddCommand("+jlook", IN_JLookDown);
    gEngfuncs.pfnAddCommand("-jlook", IN_JLookUp);
    gEngfuncs.pfnAddCommand("+duck", IN_DuckDown);
    gEngfuncs.pfnAddCommand("-duck", IN_DuckUp);
    gEngfuncs.pfnAddCommand("+fastlook", IN_FastLookDown);
    gEngfuncs.pfnAddCommand("-fastlook", IN_FastLookUp);
    gEngfuncs.pfnAddCommand("+buymenu", IN_BuyMenuDown);
    gEngfuncs.pfnAddCommand("-buymenu", IN_BuyMenuUp);
    gEngfuncs.pfnAddCommand("+reload", IN_ReloadDown);
    gEngfuncs.pfnAddCommand("-reload", IN_ReloadUp);
    gEngfuncs.pfnAddCommand("+alt1", IN_Alt1Down);
    gEngfuncs.pfnAddCommand("-alt1", IN_Alt1Up);
    gEngfuncs.pfnAddCommand("+score", IN_ScoreDown);
    gEngfuncs.pfnAddCommand("-score", IN_ScoreUp);
    gEngfuncs.pfnAddCommand("+showscores", IN_ScoreDown);
    gEngfuncs.pfnAddCommand("-showscores", IN_ScoreUp);
    gEngfuncs.pfnAddCommand("+graph", IN_GraphDown);
    gEngfuncs.pfnAddCommand("-graph", IN_GraphUp);
    gEngfuncs.pfnAddCommand("+break", IN_BreakDown);
    gEngfuncs.pfnAddCommand("-break", IN_BreakUp);
    gEngfuncs.pfnAddCommand("cl_forwardaxis", IN_SetForwardAxis);
    gEngfuncs.pfnAddCommand("cl_lookaxis", IN_SetLookAxis);
    gEngfuncs.pfnAddCommand("cl_sideaxis", IN_SetSideAxis);
    gEngfuncs.pfnAddCommand("cl_turnaxis", IN_SetTurnAxis);
    lookstrafe = gEngfuncs.pfnRegisterVariable("lookstrafe", "0", FCVAR_ARCHIVE);
    lookspring = gEngfuncs.pfnRegisterVariable("lookspring", "0", FCVAR_ARCHIVE);
    cl_anglespeedkey = gEngfuncs.pfnRegisterVariable("cl_anglespeedkey", "0.67", 0);
    cl_yawspeed = gEngfuncs.pfnRegisterVariable("cl_yawspeed", "210", 0);
    cl_pitchspeed = gEngfuncs.pfnRegisterVariable("cl_pitchspeed", "225", 0);
    cl_upspeed = gEngfuncs.pfnRegisterVariable("cl_upspeed", "320", 0);
    cl_forwardspeed = gEngfuncs.pfnRegisterVariable("cl_forwardspeed", "400", FCVAR_ARCHIVE);
    cl_backspeed = gEngfuncs.pfnRegisterVariable("cl_backspeed", "400", FCVAR_ARCHIVE);
    cl_sidespeed = gEngfuncs.pfnRegisterVariable("cl_sidespeed", "400", 0);
    cl_movespeedkey = gEngfuncs.pfnRegisterVariable("cl_movespeedkey", "0.52", 0);
    cl_pitchup = gEngfuncs.pfnRegisterVariable("cl_pitchup", "89", 0);
    cl_pitchdown = gEngfuncs.pfnRegisterVariable("cl_pitchdown", "89", 0);
    cl_vsmoothing = gEngfuncs.pfnRegisterVariable("cl_vsmoothing", "0.05", FCVAR_ARCHIVE);
    m_pitch = gEngfuncs.pfnRegisterVariable("m_pitch", "0.022", FCVAR_ARCHIVE);
    m_yaw = gEngfuncs.pfnRegisterVariable("m_yaw", "0.022", FCVAR_ARCHIVE);
    m_forward = gEngfuncs.pfnRegisterVariable("m_forward", "1", FCVAR_ARCHIVE);
    m_side = gEngfuncs.pfnRegisterVariable("m_side", "0.8", FCVAR_ARCHIVE);
    CAM_Init();
    IN_Init();
    g_kbkeys = NULL;                         /* KB_Init */
    KB_Add("in_graph", &in_graph);
    KB_Add("in_mlook", &in_mlook);
    KB_Add("in_jlook", &in_jlook);
    V_Init();
    ForceFeedback_Init();
    JoystickConfig_Init();
    JoystickConfig_Load(g_ProfileOptions.stickLayout, g_ProfileOptions.buttonLayout);
    IN_SetSensitivityLevel(g_ProfileOptions.sensitivity);
    aim_enable->value = g_ProfileOptions.aimAssist ? 1.0f : 0.0f;
}

/* 190CA0: ShutdownInput */
void ShutdownInput(void)
{
    if (g_pJoystickConfig) {
        V_Deletable_ScalarDeletingDtor(g_pJoystickConfig, 1);
        g_pJoystickConfig = NULL;
    }
    if (g_pForceFeedback) {
        V_Deletable_ScalarDeletingDtor(g_pForceFeedback, 1);
        g_pForceFeedback = NULL;
    }
    if (g_bShutdownHook && g_pfnShutdownHook)
        g_pfnShutdownHook();
    KB_Shutdown();
}
