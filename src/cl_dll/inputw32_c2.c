/* inputw32_c2.c: the controller in the client DLL (hlsdk cl_dll/inputw32.cpp; the mouse is gone, IN_Move is the Xbox's own) */
#include "cl_dll_c2.h"
#include "xmath_c2.h"
#include "gamepad_c2.h"
#define FCVAR_ARCHIVE 1
enum { K_JOY1 = 203, K_AUX1 = 207 };
enum { JOY_MAX_AXES = 4 };                   /* X, Y, Z, R */
enum { AxisNada = 0, AxisForward, AxisLook, AxisSide, AxisTurn };
GLOBAL(cvar_t *, m_filter);                /* the variables without a comment are registered but not used */
GLOBAL(cvar_t *, sensitivity);
GLOBAL(cvar_t *, in_joystick);
GLOBAL(cvar_t *, joy_name);
GLOBAL(cvar_t *, joy_advanced);
GLOBAL(cvar_t *, joy_advaxisx);
GLOBAL(cvar_t *, joy_advaxisy);
GLOBAL(cvar_t *, joy_advaxisz);
GLOBAL(cvar_t *, joy_advaxisr);
GLOBAL(cvar_t *, joy_advaxisu);
GLOBAL(cvar_t *, joy_advaxisv);
GLOBAL(cvar_t *, joy_forwardthreshold);
GLOBAL(cvar_t *, joy_sidethreshold);
GLOBAL(cvar_t *, joy_pitchthreshold);
GLOBAL(cvar_t *, joy_yawthreshold);
GLOBAL(cvar_t *, joy_forwardsensitivity);
GLOBAL(cvar_t *, joy_sidesensitivity);
GLOBAL(cvar_t *, joy_pitchsensitivity);
GLOBAL(cvar_t *, joypitchinvert);
GLOBAL(cvar_t *, joy_yawsensitivity);
GLOBAL(cvar_t *, joy_wwhack1);
GLOBAL(cvar_t *, joy_wwhack2);
GLOBAL(cvar_t *, aim_friction);
GLOBAL(cvar_t *, aim_pitchyaw);
GLOBAL(cvar_t *, aim_fastturn);
GLOBAL(cvar_t *, aim_walkthreshold);
GLOBAL(cvar_t *, aim_acceltime);
GLOBAL(cvar_t *, aim_edge);                /* stick deflection from which the turn is accelerated */
GLOBAL(cvar_t *, aim_edge_x_min);
GLOBAL(cvar_t *, aim_edge_x_max);
GLOBAL(cvar_t *, aim_edge_accel_time);     /* then this long to reach aim_edge_x_max */
GLOBAL(cvar_t *, aim_edge_accel_delay);    /* then this long at aim_edge_x_min */
GLOBAL(cvar_t *, aim_rate);                /* turn rate of the right stick, degrees per second; set by the sensitivity option */
GLOBAL(cvar_t *, aim_spin_time);
GLOBAL(cvar_t *, aim_pitch_ratio);         /* looking up and down is slower than turning */
GLOBAL(cvar_t *, aim_snap_rate);           /* how fast it has to move for that */
GLOBAL(cvar_t *, aim_use_spin);
GLOBAL(cvar_t *, aim_use_snap);            /* a stick thrown to the edge turns at aim_edge_x_max at once */
GLOBAL(cvar_t *, aim_magnet_angle);
GLOBAL(cvar_t *, aim_magnet_power);
GLOBAL(cvar_t *, aim_near_clip);
GLOBAL(cvar_t *, aim_edge_settle_time);    /* seconds at the edge before anything happens */
GLOBAL(cvar_t *, cl_pitchup); GLOBAL(cvar_t *, cl_pitchdown); GLOBAL(cvar_t *, cl_forwardspeed); GLOBAL(cvar_t *, cl_sidespeed);
GLOBAL(kbutton_t, in_fastlook);
GLOBAL(int, iMouseInUse);
GLOBAL(int, joy_avail); GLOBAL(int, joy_advancedinit); GLOBAL(int, joy_haspov); GLOBAL(int, joy_oldpovstate);
GLOBAL(int, joy_numbuttons);                 /* 543A04 */
GLOBAL(unsigned, joy_oldbuttonstate);        /* 5439B8: bits 0-7 the analog buttons, 8-15 the digital ones */
GLOBAL(int, dwAxisMap[JOY_MAX_AXES]); GLOBAL(int, dwControlMap[JOY_MAX_AXES]); GLOBAL(void *, pdwRawValue[JOY_MAX_AXES]);     /* set, but not used any more */
GLOBAL(int, mouse_oldbuttonstate);           /* 5437D8 */
/* state of IN_Move */
GLOBAL(float, g_flAimYaw);                   /* 552C10: the view angles the stick turns */
GLOBAL(float, g_flAimPitch);                 /* 552C14 */
GLOBAL(byte, s_bAimEdge);                    /* 543A3C: the right stick is at its edge */
GLOBAL(byte, s_bAimEdgeSettled);             /* 5437DC: for longer than aim_edge_settle_time */
GLOBAL(byte, s_bAimSnap);                    /* 5BDA90 */
GLOBAL(float, s_flOldAimMagnitude);          /* 543A18 */
GLOBAL(float, s_flOldAimSpeed);              /* 5439A4 */
GLOBAL(stopwatch_t, s_AimEdgeTime);          /* 5CBBA8, static of IN_Move */
GLOBAL(int, s_AimEdgeTimeInit);
GLOBAL(byte, g_bFastLookEnabled);            /* 380920: a controller option of the profile */
/* the menus drawn over the game */
typedef struct { byte _pad[0xC0]; byte m_bGameInput; } ui_screen_t;      /* C0: the game goes on getting the controller */
GLOBAL(ui_screen_t *, g_pActiveScreen);      /* 5523D4 */
GLOBAL(unsigned, g_iUIButtons); GLOBAL(unsigned, g_iUIOldButtons);       /* 5523C0, 5523C4 */
GLOBAL(byte, g_bUIButtonUpArmed);            /* 37ABA0 */
GLOBAL(byte, g_bInputBlocked);               /* 5619E4: only ever cleared */
GLOBAL(int, g_isCareerMode);
typedef struct { int _x0; int walkButtons; int _x8[2]; int axis[4]; } joystick_config_t;    /* axis: what fX1, fY1, fX2, fY2 do (Axis...) */
GLOBAL(joystick_config_t *, g_pJoystickConfig);
void UI_ButtonsDown(unsigned buttons); void UI_ButtonsUp(unsigned buttons); void UI_SetLeftStick(float x, float y);
float JoystickConfig_GetForward(joystick_config_t *self, const gamepad_t *pad); float JoystickConfig_GetLook(joystick_config_t *self, const gamepad_t *pad); float JoystickConfig_GetSide(joystick_config_t *self, const gamepad_t *pad); float JoystickConfig_GetTurn(joystick_config_t *self, const gamepad_t *pad);
void CStopwatch_Construct(stopwatch_t *self); void CStopwatch_Start(stopwatch_t *self); xreal CStopwatch_GetSeconds(stopwatch_t *self);

/* 19DE80: IN_SetSensitivityLevel (the five steps of the option menu) */
void IN_SetSensitivityLevel(int level)
{
    switch ((signed char)level) {
    case 0: aim_rate->value = 50; break;
    case 1: aim_rate->value = 75; break;
    case 2: aim_rate->value = 100; break;
    case 3: aim_rate->value = 125; break;
    case 4: aim_rate->value = 150; break;
    }
}

/* 19DEF0: Force_CenterView_f */
void Force_CenterView_f(void)
{
    vec3_t viewangles;
    if (iMouseInUse)
        return;
    gEngfuncs.GetViewAngles(viewangles);
    viewangles[PITCH] = 0;
    gEngfuncs.SetViewAngles(viewangles);
}

/* 19DF20: IN_StartupJoystick */
void IN_StartupJoystick(void)
{
    joy_numbuttons = 8;
    joy_haspov = 1;
    joy_oldbuttonstate = joy_oldpovstate = 0;
    gEngfuncs.Con_Printf("joystick found\n\n");
    joy_avail = 1;
    joy_advancedinit = 0;                    /* the advanced initialization needs the variables: done later */
}

/* 19DF70: Joy_AdvancedUpdate_f */
void Joy_AdvancedUpdate_f(void)
{
    for (int i = 0; i < JOY_MAX_AXES; i++) {
        dwControlMap[i] = 0;                 /* JOY_ABSOLUTE_AXIS */
        pdwRawValue[i] = NULL;
    }
    dwAxisMap[0] = AxisSide;
    dwAxisMap[1] = AxisForward;
    dwAxisMap[2] = AxisTurn;
    dwAxisMap[3] = AxisLook;
}

/* 19DFD0: IN_Commands (the buttons of the controller: to the menu and, as key events, to the game) */
void IN_Commands(int bActive)
{
    const gamepad_t *pad = &g_Gamepads[g_iActiveGamepad];
    unsigned buttonstate = 0;
    for (int i = 0; i < 8; i++)
        if (pad->bLastAnalogButtons[i])
            buttonstate |= 1 << i;
    buttonstate |= pad->wLastButtons << 8;
    joy_numbuttons = 16;
    if (!g_bInputBlocked && (bActive & 0xFF)) {
        g_bUIButtonUpArmed = TRUE;
        for (int i = 0; i < joy_numbuttons; i++) {
            unsigned mask = 1 << i;
            int key = (i < 4 ? K_JOY1 : K_AUX1) + i;
            if ((buttonstate & mask) && !(joy_oldbuttonstate & mask)) {
                if (g_pActiveScreen) {
                    UI_ButtonsDown(mask);
                    if (g_pActiveScreen && !g_pActiveScreen->m_bGameInput)
                        continue;
                }
                if (!g_bInputBlocked && !g_isCareerMode)
                    gEngfuncs.Key_Event(key, 1);
            } else if (!(buttonstate & mask) && (joy_oldbuttonstate & mask)) {
                if (g_pActiveScreen)
                    UI_ButtonsUp(mask);
                if (!g_isCareerMode)
                    gEngfuncs.Key_Event(key, 0);
            }
        }
    }
    joy_oldbuttonstate = buttonstate;
}

/* the sticks answer to the square of the deflection: fine near the centre, fast at the edge */
static inline xreal SquareKeepSign(float x) { return x < 0 ? -((xreal)x * x) : (xreal)x * x; }

/* 19E160: IN_Move (the sticks move the player: left stick walking, right stick looking, unless the profile says otherwise) */
void IN_Move(float frametime, usercmd_t *cmd)
{
    vec3_t viewangles;
    gEngfuncs.GetViewAngles(viewangles);
    float zoom = gHUD.m_iFOV * (1 / 90.0f);
    const gamepad_t *pad = &g_Gamepads[g_iActiveGamepad];
    if (!g_bInputBlocked && g_pActiveScreen) {
        UI_SetLeftStick(pad->fX1, pad->fY1);
        g_iUIOldButtons = g_iUIButtons;
        g_iUIButtons = joy_oldbuttonstate;
    }
    if (g_pActiveScreen && !g_pActiveScreen->m_bGameInput)
        return;
    if (g_bInputBlocked || g_isCareerMode)
        return;

    float pitchspeed = (xreal)aim_pitch_ratio->value * aim_rate->value * zoom;
    float yawspeed = -((xreal)zoom * aim_rate->value);
    float turn = pad->fX2, look = pad->fY2;
    if (g_pJoystickConfig) {
        turn = JoystickConfig_GetTurn(g_pJoystickConfig, pad);
        look = JoystickConfig_GetLook(g_pJoystickConfig, pad);
    }
    float turn2 = SquareKeepSign(turn), look2 = SquareKeepSign(look);
    float magnitude = xsqrt((xreal)turn * turn + (xreal)look * look);

    /* the longer the stick is held at its edge, the faster the view turns */
    if (!(s_AimEdgeTimeInit & 1)) {
        s_AimEdgeTimeInit |= 1;
        CStopwatch_Construct(&s_AimEdgeTime);
    }
    xreal boost = 1;
    if (magnitude > aim_edge->value) {
        if (!s_bAimEdge)
            CStopwatch_Start(&s_AimEdgeTime);
        s_bAimEdge = TRUE;
        float t = CStopwatch_GetSeconds(&s_AimEdgeTime);
        if (t > aim_edge_settle_time->value) {
            s_bAimEdgeSettled = TRUE;
            boost = aim_edge_x_min->value;
            if (t > aim_edge_accel_delay->value) {
                xreal accelerating = (xreal)t - aim_edge_accel_delay->value;
                if (accelerating < aim_edge_accel_time->value)
                    boost = ((xreal)aim_edge_x_max->value - aim_edge_x_min->value) / aim_edge_accel_time->value * accelerating + aim_edge_x_min->value;
                else
                    boost = aim_edge_x_max->value;
            }
        }
    } else {
        s_bAimEdge = FALSE;
        s_bAimEdgeSettled = FALSE;
    }

    /* a stick thrown sideways turns with full speed until it slows down or comes back */
    float speed = ((xreal)magnitude - s_flOldAimMagnitude) / frametime;
    if (aim_use_snap->value > 0) {
        if (__builtin_fabsf(speed) > aim_snap_rate->value && __builtin_fabsf(turn) > 0.7f)
            s_bAimSnap = TRUE;
        if (!s_bAimEdge && ((xreal)s_flOldAimSpeed * speed < 0 || speed < 0.1f))
            s_bAimSnap = FALSE;
    }

    xreal invert = joypitchinvert->value != 0 ? 1.0 : -1.0;
    xreal turnboost = boost;
    if ((s_bAimEdgeSettled && s_bAimSnap) || (g_bFastLookEnabled && (in_fastlook.state & 1)))
        turnboost = aim_edge_x_max->value;
    g_flAimYaw = turnboost * turn2 * yawspeed * frametime + g_flAimYaw;
    g_flAimPitch = invert * boost * look2 * pitchspeed * frametime + g_flAimPitch;
    if (g_flAimPitch > cl_pitchdown->value)
        g_flAimPitch = cl_pitchdown->value;
    else if (g_flAimPitch < -cl_pitchup->value)
        g_flAimPitch = -cl_pitchup->value;
    viewangles[PITCH] = g_flAimPitch;
    viewangles[YAW] = g_flAimYaw;
    s_flOldAimMagnitude = magnitude;
    s_flOldAimSpeed = speed;

    pad = &g_Gamepads[g_iActiveGamepad];
    float side = pad->fX1, forward = pad->fY1;
    if (g_pJoystickConfig) {
        side = JoystickConfig_GetSide(g_pJoystickConfig, pad);
        forward = JoystickConfig_GetForward(g_pJoystickConfig, pad);
    }
    cmd->forwardmove = cmd->forwardmove - (xreal)cl_forwardspeed->value * joy_forwardsensitivity->value * SquareKeepSign(forward);
    cmd->sidemove = cmd->sidemove - (xreal)cl_sidespeed->value * joy_sidesensitivity->value * SquareKeepSign(side);
    int walk = g_pJoystickConfig ? g_pJoystickConfig->walkButtons : XINPUT_GAMEPAD_LEFT_THUMB;
    if (walk & g_Gamepads[g_iActiveGamepad].wLastButtons) {
        cmd->forwardmove *= 0.33f;
        cmd->sidemove *= 0.33f;
    }
    gEngfuncs.SetViewAngles(viewangles);
}

/* 19E660: IN_Init */
void IN_Init(void)
{
    m_filter = gEngfuncs.pfnRegisterVariable("m_filter", "0", FCVAR_ARCHIVE);
    sensitivity = gEngfuncs.pfnRegisterVariable("sensitivity", "3", FCVAR_ARCHIVE);
    in_joystick = gEngfuncs.pfnRegisterVariable("joystick", "0", FCVAR_ARCHIVE);
    joy_name = gEngfuncs.pfnRegisterVariable("joyname", "joystick", 0);
    joy_advanced = gEngfuncs.pfnRegisterVariable("joyadvanced", "0", 0);
    joy_advaxisx = gEngfuncs.pfnRegisterVariable("joyadvaxisx", "0", 0);
    joy_advaxisy = gEngfuncs.pfnRegisterVariable("joyadvaxisy", "0", 0);
    joy_advaxisz = gEngfuncs.pfnRegisterVariable("joyadvaxisz", "0", 0);
    joy_advaxisr = gEngfuncs.pfnRegisterVariable("joyadvaxisr", "0", 0);
    joy_advaxisu = gEngfuncs.pfnRegisterVariable("joyadvaxisu", "0", 0);
    joy_advaxisv = gEngfuncs.pfnRegisterVariable("joyadvaxisv", "0", 0);
    joy_forwardthreshold = gEngfuncs.pfnRegisterVariable("joyforwardthreshold", "0.01", 0);
    joy_sidethreshold = gEngfuncs.pfnRegisterVariable("joysidethreshold", "0.01", 0);
    joy_pitchthreshold = gEngfuncs.pfnRegisterVariable("joypitchthreshold", "0.01", 0);
    joy_yawthreshold = gEngfuncs.pfnRegisterVariable("joyyawthreshold", "0.01", 0);
    joy_forwardsensitivity = gEngfuncs.pfnRegisterVariable("joyforwardsensitivity", "-1.0", 0);
    joy_sidesensitivity = gEngfuncs.pfnRegisterVariable("joysidesensitivity", "-1.0", 0);
    joy_pitchsensitivity = gEngfuncs.pfnRegisterVariable("joypitchsensitivity", "1.0", 0);
    joypitchinvert = gEngfuncs.pfnRegisterVariable("joypitchinvert", "0", FCVAR_ARCHIVE);
    joy_yawsensitivity = gEngfuncs.pfnRegisterVariable("joyyawsensitivity", "-1.0", 0);
    joy_wwhack1 = gEngfuncs.pfnRegisterVariable("joywwhack1", "0.0", 0);
    joy_wwhack2 = gEngfuncs.pfnRegisterVariable("joywwhack2", "0.0", 0);
    aim_friction = gEngfuncs.pfnRegisterVariable("aim_friction", "0.4", FCVAR_ARCHIVE);
    aim_pitchyaw = gEngfuncs.pfnRegisterVariable("aim_pitchyaw", "0.5", FCVAR_ARCHIVE);
    aim_fastturn = gEngfuncs.pfnRegisterVariable("aim_fastturn", "2.5", FCVAR_ARCHIVE);
    aim_walkthreshold = gEngfuncs.pfnRegisterVariable("aim_walkthreshold", "0.9", FCVAR_ARCHIVE);
    aim_acceltime = gEngfuncs.pfnRegisterVariable("aacceltime", "1.0", FCVAR_ARCHIVE);
    aim_edge = gEngfuncs.pfnRegisterVariable("aim_edge", "0.975", FCVAR_ARCHIVE);
    aim_edge_x_min = gEngfuncs.pfnRegisterVariable("aim_edge_x_min", "1.5", FCVAR_ARCHIVE);
    aim_edge_x_max = gEngfuncs.pfnRegisterVariable("aim_edge_x_max", "3.5", FCVAR_ARCHIVE);
    aim_edge_accel_time = gEngfuncs.pfnRegisterVariable("aim_edge_accel_time", "1.0", FCVAR_ARCHIVE);
    aim_edge_accel_delay = gEngfuncs.pfnRegisterVariable("aim_edge_accel_delay", "0.25", FCVAR_ARCHIVE);
    aim_rate = gEngfuncs.pfnRegisterVariable("aim_rate", "100.0", FCVAR_ARCHIVE);
    aim_spin_time = gEngfuncs.pfnRegisterVariable("aim_spin_time", "0.2", FCVAR_ARCHIVE);
    aim_pitch_ratio = gEngfuncs.pfnRegisterVariable("aim_pitch_ratio", "0.6", FCVAR_ARCHIVE);
    aim_snap_rate = gEngfuncs.pfnRegisterVariable("aim_snap_rate", "17.5", FCVAR_ARCHIVE);
    aim_use_spin = gEngfuncs.pfnRegisterVariable("aim_use_spin", "1.0", FCVAR_ARCHIVE);
    aim_use_snap = gEngfuncs.pfnRegisterVariable("aim_use_snap", "1.0", FCVAR_ARCHIVE);
    aim_magnet_angle = gEngfuncs.pfnRegisterVariable("aim_magnet_angle", "15.0", FCVAR_ARCHIVE);
    aim_magnet_power = gEngfuncs.pfnRegisterVariable("aim_magnet_power", "1.5", FCVAR_ARCHIVE);
    aim_near_clip = gEngfuncs.pfnRegisterVariable("aim_near_clip", "8192.0f", FCVAR_ARCHIVE);
    aim_edge_settle_time = gEngfuncs.pfnRegisterVariable("aim_edge_settle_time", "0.0", FCVAR_ARCHIVE);
    mouse_oldbuttonstate = 0;
    s_bAimEdge = FALSE;
    s_bAimEdgeSettled = FALSE;
    s_flOldAimMagnitude = 0;
    s_flOldAimSpeed = 0;
    g_flAimYaw = 0;
    g_flAimPitch = 0;
    gEngfuncs.pfnAddCommand("force_centerview", Force_CenterView_f);
    gEngfuncs.pfnAddCommand("joyadvancedupdate", Joy_AdvancedUpdate_f);
    IN_StartupJoystick();
}
