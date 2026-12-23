/* in_camera_c2.c: the third person camera of the client DLL (hlsdk cl_dll/in_camera.cpp): commands and registration */
#include "cl_dll_c2.h"
GLOBAL(kbutton_t, cam_pitchup);              /* 5432D8 */
GLOBAL(kbutton_t, cam_pitchdown);
GLOBAL(kbutton_t, cam_yawleft);
GLOBAL(kbutton_t, cam_yawright);
GLOBAL(kbutton_t, cam_in);
GLOBAL(kbutton_t, cam_out);
GLOBAL(cvar_t *, cam_command);
GLOBAL(cvar_t *, cam_snapto);
GLOBAL(cvar_t *, cam_idealyaw);
GLOBAL(cvar_t *, cam_idealpitch);
GLOBAL(cvar_t *, cam_idealdist);
GLOBAL(cvar_t *, cam_contain);
GLOBAL(cvar_t *, c_maxpitch);
GLOBAL(cvar_t *, c_minpitch);
GLOBAL(cvar_t *, c_maxyaw);
GLOBAL(cvar_t *, c_minyaw);
GLOBAL(cvar_t *, c_maxdistance);
GLOBAL(cvar_t *, c_mindistance);
GLOBAL(vec3_t, cam_ofs);                     /* 563FB8: pitch, yaw, distance */
GLOBAL(int, cam_thirdperson);                /* 5432C8 */
GLOBAL(int, cam_mousemove);                  /* true while the camera is moved with the mouse */
GLOBAL(int, iMouseInUse);
GLOBAL(int, cam_distancemove);
GLOBAL(int, cam_old_mouse_x);
GLOBAL(int, cam_old_mouse_y);
typedef struct { int x, y; } point_t;
GLOBAL(point_t, cam_mouse);
#define CAM_DIST_DEFAULT 30.0f
void CAM_PitchUpDown(void); void CAM_PitchUpUp(void);

/* 18C000: CAM_PitchDownDown */
void CAM_PitchDownDown(void) { KeyDown(&cam_pitchdown); }
/* 18C010: CAM_PitchDownUp */
void CAM_PitchDownUp(void) { KeyUp(&cam_pitchdown); }
/* 18C020: CAM_YawLeftDown */
void CAM_YawLeftDown(void) { KeyDown(&cam_yawleft); }
/* 18C030: CAM_YawLeftUp */
void CAM_YawLeftUp(void) { KeyUp(&cam_yawleft); }
/* 18C040: CAM_YawRightDown */
void CAM_YawRightDown(void) { KeyDown(&cam_yawright); }
/* 18C050: CAM_YawRightUp */
void CAM_YawRightUp(void) { KeyUp(&cam_yawright); }
/* 18C060: CAM_InDown */
void CAM_InDown(void) { KeyDown(&cam_in); }
/* 18C070: CAM_InUp */
void CAM_InUp(void) { KeyUp(&cam_in); }
/* 18C080: CAM_OutDown */
void CAM_OutDown(void) { KeyDown(&cam_out); }
/* 18C090: CAM_OutUp */
void CAM_OutUp(void) { KeyUp(&cam_out); }

/* 18C0A0: CAM_ToThirdPerson (single player only) */
void CAM_ToThirdPerson(void)
{
    vec3_t viewangles;
    if (gEngfuncs.GetMaxClients() > 1)
        return;
    gEngfuncs.GetViewAngles(viewangles);
    if (!cam_thirdperson) {
        cam_thirdperson = 1;
        cam_ofs[YAW] = viewangles[YAW];
        cam_ofs[PITCH] = viewangles[PITCH];
        cam_ofs[2] = CAM_DIST_DEFAULT;
    }
    gEngfuncs.Cvar_SetValue("cam_command", 0);
}

/* 18C100: CAM_ToFirstPerson */
void CAM_ToFirstPerson(void)
{
    cam_thirdperson = 0;
    gEngfuncs.Cvar_SetValue("cam_command", 0);
}

/* 18C120: CAM_ToggleSnapto */
void CAM_ToggleSnapto(void) { cam_snapto->value = !cam_snapto->value; }

/* 18C3B0: CAM_StartMouseMove (+cammousemove: the user moves the camera around the player with the mouse) */
void CAM_StartMouseMove(void)
{
    if (!cam_thirdperson) {
        cam_mousemove = 0;
        iMouseInUse = 0;
        return;
    }
    if (cam_mousemove)
        return;
    cam_mousemove = 1;
    iMouseInUse = 1;
    cam_mouse.x = 320;                       /* no cursor on the Xbox: the middle of the screen */
    cam_mouse.y = 240;
    if (gHUD.m_flMouseSensitivity != 0) {
        cam_old_mouse_x = (int)((xreal)gHUD.m_flMouseSensitivity * 320.0f);
        cam_old_mouse_y = (int)((xreal)gHUD.m_flMouseSensitivity * 240.0f);
    } else {
        cam_old_mouse_x = 320;
        cam_old_mouse_y = 240;
    }
}

/* 18C440: CAM_EndMouseMove */
void CAM_EndMouseMove(void)
{
    cam_mousemove = 0;
    iMouseInUse = 0;
}

/* 18C450: CAM_StartDistance (+camdistance: the mouse zooms the camera) */
void CAM_StartDistance(void)
{
    if (!cam_thirdperson) {
        cam_distancemove = 0;
        cam_mousemove = 0;
        iMouseInUse = 0;
        return;
    }
    if (cam_distancemove)
        return;
    cam_distancemove = 1;
    cam_mousemove = 1;
    iMouseInUse = 1;
    cam_mouse.x = 320;
    cam_mouse.y = 240;
    cam_old_mouse_x = (int)((xreal)gHUD.m_flMouseSensitivity * 320.0f);
    cam_old_mouse_y = (int)((xreal)gHUD.m_flMouseSensitivity * 240.0f);
}

/* 18C4D0: CAM_EndDistance */
void CAM_EndDistance(void)
{
    cam_distancemove = 0;
    cam_mousemove = 0;
    iMouseInUse = 0;
}

/* 18C150: CAM_Init */
void CAM_Init(void)
{
    gEngfuncs.pfnAddCommand("+campitchup", CAM_PitchUpDown);
    gEngfuncs.pfnAddCommand("-campitchup", CAM_PitchUpUp);
    gEngfuncs.pfnAddCommand("+campitchdown", CAM_PitchDownDown);
    gEngfuncs.pfnAddCommand("-campitchdown", CAM_PitchDownUp);
    gEngfuncs.pfnAddCommand("+camyawleft", CAM_YawLeftDown);
    gEngfuncs.pfnAddCommand("-camyawleft", CAM_YawLeftUp);
    gEngfuncs.pfnAddCommand("+camyawright", CAM_YawRightDown);
    gEngfuncs.pfnAddCommand("-camyawright", CAM_YawRightUp);
    gEngfuncs.pfnAddCommand("+camin", CAM_InDown);
    gEngfuncs.pfnAddCommand("-camin", CAM_InUp);
    gEngfuncs.pfnAddCommand("+camout", CAM_OutDown);
    gEngfuncs.pfnAddCommand("-camout", CAM_OutUp);
    gEngfuncs.pfnAddCommand("thirdperson", CAM_ToThirdPerson);
    gEngfuncs.pfnAddCommand("firstperson", CAM_ToFirstPerson);
    gEngfuncs.pfnAddCommand("+cammousemove", CAM_StartMouseMove);
    gEngfuncs.pfnAddCommand("-cammousemove", CAM_EndMouseMove);
    gEngfuncs.pfnAddCommand("+camdistance", CAM_StartDistance);
    gEngfuncs.pfnAddCommand("-camdistance", CAM_EndDistance);
    gEngfuncs.pfnAddCommand("snapto", CAM_ToggleSnapto);
    cam_command = gEngfuncs.pfnRegisterVariable("cam_command", "0", 0);
    cam_snapto = gEngfuncs.pfnRegisterVariable("cam_snapto", "0", 0);
    cam_idealyaw = gEngfuncs.pfnRegisterVariable("cam_idealyaw", "90", 0);
    cam_idealpitch = gEngfuncs.pfnRegisterVariable("cam_idealpitch", "0", 0);
    cam_idealdist = gEngfuncs.pfnRegisterVariable("cam_idealdist", "64", 0);
    cam_contain = gEngfuncs.pfnRegisterVariable("cam_contain", "0", 0);
    c_maxpitch = gEngfuncs.pfnRegisterVariable("c_maxpitch", "90.0", 0);
    c_minpitch = gEngfuncs.pfnRegisterVariable("c_minpitch", "0.0", 0);
    c_maxyaw = gEngfuncs.pfnRegisterVariable("c_maxyaw", "135.0", 0);
    c_minyaw = gEngfuncs.pfnRegisterVariable("c_minyaw", "-135.0", 0);
    c_maxdistance = gEngfuncs.pfnRegisterVariable("c_maxdistance", "200.0", 0);
    c_mindistance = gEngfuncs.pfnRegisterVariable("c_mindistance", "30.0", 0);
}

float SmoothYaw(float from, float to);
void CAM_ToThirdPerson(void);
/* float -> int as MSVC's _ftol2 (22EB94) without reloading the x87 control word (src/engine/engine_w4.h) */
#ifdef XREAL_X87
static inline int CAM_ftol(xreal x)
{
    long long n;
    __asm__("fistpll %0" : "=m"(n) : "t"(x) : "st");
    if (x >= 0 ? (xreal)n > x : (xreal)n < x) n += x >= 0 ? -1 : 1;
    return (int)n;
}
#else
#define CAM_ftol(x) ((int)(x))
#endif

/* 18BA60: CAM_Think (agent p4) - the third person camera of the Xbox: no mouse cursor (the "mouse" stays in the middle
 * of the 640x480 screen), the distance is always 150 (+camin / +camout only nudge it by one for a frame), and the
 * angles move towards the ideal with SmoothYaw instead of MoveToward */
void CAM_Think(void)
{
    vec3_t camAngles, viewangles;
    float dist;
    xreal v;
    switch (CAM_ftol(cam_command->value)) {
    case 1:
        CAM_ToThirdPerson();
        break;
    case 2:
        cam_thirdperson = 0;   /* CAM_ToFirstPerson */
        gEngfuncs.Cvar_SetValue("cam_command", 0);
        break;
    }
    if (!cam_thirdperson)
        return;
    camAngles[PITCH] = cam_idealpitch->value;
    camAngles[YAW] = cam_idealyaw->value;
    dist = 150.0f;
    if (cam_mousemove) {
        cam_mouse.x = 320;
        cam_mouse.y = 240;
        if (!cam_distancemove) {
            if (cam_mouse.x > gEngfuncs.GetWindowCenterX()) {
                if (camAngles[YAW] < c_maxyaw->value)
                    camAngles[YAW] += 0.5 * ((cam_mouse.x - gEngfuncs.GetWindowCenterX()) / 2);
                if (camAngles[YAW] > c_maxyaw->value)
                    camAngles[YAW] = c_maxyaw->value;
            } else if (cam_mouse.x < gEngfuncs.GetWindowCenterX()) {
                v = camAngles[YAW];
                if (v > c_minyaw->value) {
                    v = (double)camAngles[YAW] - 0.5 * ((gEngfuncs.GetWindowCenterX() - cam_mouse.x) / 2);
                    camAngles[YAW] = v;
                }
                if (v < c_minyaw->value)
                    camAngles[YAW] = c_minyaw->value;
            }
            if (cam_mouse.y > gEngfuncs.GetWindowCenterY()) {
                if (camAngles[PITCH] < c_maxpitch->value)
                    camAngles[PITCH] += 0.5 * ((cam_mouse.y - gEngfuncs.GetWindowCenterY()) / 2);
                if (camAngles[PITCH] > c_maxpitch->value)
                    camAngles[PITCH] = c_maxpitch->value;
            } else if (cam_mouse.y < gEngfuncs.GetWindowCenterY()) {
                v = camAngles[PITCH];
                if (v > c_minpitch->value) {
                    v = (double)camAngles[PITCH] - 0.5 * ((gEngfuncs.GetWindowCenterY() - cam_mouse.y) / 2);
                    camAngles[PITCH] = v;
                }
                if (v < c_minpitch->value)
                    camAngles[PITCH] = c_minpitch->value;
            }
            if (gHUD.m_flMouseSensitivity != 0) {
                cam_old_mouse_x = CAM_ftol(cam_mouse.x * (xreal)gHUD.m_flMouseSensitivity);
                cam_old_mouse_y = CAM_ftol(cam_mouse.y * (xreal)gHUD.m_flMouseSensitivity);
            } else {
                cam_old_mouse_x = cam_mouse.x;
                cam_old_mouse_y = cam_mouse.y;
            }
            gEngfuncs.GetWindowCenterY();   /* SetCursorPos(GetWindowCenterX(), GetWindowCenterY()), without the cursor */
            gEngfuncs.GetWindowCenterX();
        }
    }
    if (CL_KeyState(&cam_pitchup) != 0)
        camAngles[PITCH] += 2.5;
    else if (CL_KeyState(&cam_pitchdown) != 0)
        camAngles[PITCH] -= 2.5;
    if (CL_KeyState(&cam_yawleft) != 0)
        camAngles[YAW] -= 2.5;
    else if (CL_KeyState(&cam_yawright) != 0)
        camAngles[YAW] += 2.5;
    if (CL_KeyState(&cam_in) != 0)
        dist = 149.0f;
    else if (CL_KeyState(&cam_out) != 0)
        dist = 151.0f;
    if (cam_distancemove) {
        if (cam_mouse.y > gEngfuncs.GetWindowCenterY()) {
            if (dist < c_maxdistance->value)
                dist += (cam_mouse.y - gEngfuncs.GetWindowCenterY()) / 2;
            if (dist > c_maxdistance->value)
                dist = c_maxdistance->value;
        } else if (cam_mouse.y < gEngfuncs.GetWindowCenterY()) {
            v = dist;
            if (v > c_mindistance->value) {
                v = (double)dist - (gEngfuncs.GetWindowCenterY() - cam_mouse.y) / 2;
                dist = v;
            }
            if (v < c_mindistance->value)
                dist = c_mindistance->value;
        }
        cam_old_mouse_x = CAM_ftol(cam_mouse.x * (xreal)gHUD.m_flMouseSensitivity);
        cam_old_mouse_y = CAM_ftol(cam_mouse.y * (xreal)gHUD.m_flMouseSensitivity);
        gEngfuncs.GetWindowCenterY();
        gEngfuncs.GetWindowCenterX();
    }
    cam_idealpitch->value = camAngles[PITCH];
    cam_idealyaw->value = camAngles[YAW];
    cam_idealdist->value = 150.0f;
    camAngles[PITCH] = cam_ofs[PITCH];
    camAngles[YAW] = cam_ofs[YAW];
    gEngfuncs.GetViewAngles(viewangles);
    if (cam_snapto->value != 0) {
        camAngles[YAW] = (xreal)viewangles[YAW] + cam_idealyaw->value;
        camAngles[PITCH] = (xreal)viewangles[PITCH] + cam_idealpitch->value;
    } else {
        if ((xreal)camAngles[YAW] - viewangles[YAW] != cam_idealyaw->value)
            camAngles[YAW] = SmoothYaw(camAngles[YAW], (xreal)viewangles[YAW] + cam_idealyaw->value);
        if ((xreal)camAngles[PITCH] - viewangles[PITCH] != cam_idealpitch->value)
            camAngles[PITCH] = SmoothYaw(camAngles[PITCH], (xreal)viewangles[PITCH] + cam_idealpitch->value);
    }
    cam_ofs[PITCH] = camAngles[PITCH];
    cam_ofs[YAW] = camAngles[YAW];
    cam_ofs[2] = dist;
}
