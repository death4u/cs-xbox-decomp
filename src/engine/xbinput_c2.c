/* xbinput_c2.c - reading the controllers: XBInput of the Xbox SDK samples (xbinput.cpp) with changes of the game; Input_Init is in
 * startup_w13.c */
#include "startup_w13.h"
#define STICK_DEAD_ZONE 0.24f
#define STICK_MOVED 0.1f
#define NUM_PADS 4
#define NUM_ANALOG_BUTTONS 8
#ifndef FALSE
#define FALSE 0
#define TRUE 1
#endif
#define INPUT_ACTIVITY(input) (*(int *)((byte *)(input) + 0x104))         /* something was touched in this frame; startup_w13.h has padding there */
#define INPUT_X4E4(input) (((byte *)(input))[0x4E4])
#define PAD_RELEASED(pad) (*(unsigned short *)(pad)->m_x6C)               /* 6C */
GLOBAL(byte, g_bInputBlocked);                   /* 5619E4 */
GLOBAL(byte, g_bInputWasBlocked);                /* 5BD984 */
GLOBAL(byte, g_bInputSeenIdle);                  /* 5BD985: nothing was held since the last change of g_bInputBlocked */
int XGetDeviceChanges_xb(XPP_DEVICE_TYPE *type, DWORD *inserted, DWORD *removed);
void XInputClose_xb(HANDLE device);              /* 31948C */
void XBInput_UpdateDevices(XBInput *self);

/* 0BD930: XBInput_UpdateDevices - controllers that were pulled out or plugged in */
void XBInput_UpdateDevices(XBInput *self)
{
    DWORD inserted, removed;
    XGetDeviceChanges_xb(XDEVICE_TYPE_GAMEPAD, &inserted, &removed);
    for (int i = 0; i < NUM_PADS; i++) {
        XBGAMEPAD *pad = &self->gamepads[i];
        pad->bRemoved = (removed & 1 << i) != 0;
        if (pad->bRemoved) {
            if (pad->hDevice) XInputClose_xb(pad->hDevice);
            memset(pad, 0, sizeof(XBGAMEPAD));
            pad->bRemoved = TRUE;
        }
        pad->bInserted = (inserted & 1 << i) != 0;
        if (pad->bInserted) {
            pad->hDevice = XInputOpen(XDEVICE_TYPE_GAMEPAD, i, XDEVICE_NO_SLOT, &self->poll);
            if (pad->hDevice) {
                XInputGetCapabilities(pad->hDevice, &pad->caps);
                XInputGetState(pad->hDevice, &self->states[i]);
            }
        }
    }
}

/* -1 .. 1, 0 in the middle fourth */
static inline xreal stickValue(short position)
{
    float value = (position + 0.5f) * (1 / 32767.5f);
    xreal size = ((value < 0 ? -(xreal)value : (xreal)value) - STICK_DEAD_ZONE) * (1.0f / (1.0f - STICK_DEAD_ZONE));
    if (size < 0) size = 0;
    return size * (value >= 0 ? 1.0f : -1.0f);
}

/* 0BDA30: XBInput_GetInput */
void XBInput_GetInput(XBInput *self)
{
    byte held = FALSE;
    INPUT_X4E4(self) = 0;
    INPUT_ACTIVITY(self) = FALSE;
    XBInput_UpdateDevices(self);
    if (g_bInputWasBlocked != g_bInputBlocked) g_bInputSeenIdle = FALSE;
    g_bInputWasBlocked = g_bInputBlocked;
    for (int i = 0; i < NUM_PADS; i++) {
        XBGAMEPAD *pad = &self->gamepads[i];
        unsigned short buttons, last;
        xreal x;
        if (!pad->hDevice) continue;
        XInputGetState(pad->hDevice, &self->states[i]);
        pad->pad = self->states[i].Gamepad;
        x = stickValue(pad->pad.sThumbLX);
        pad->fX1 = x;
        pad->fY1 = stickValue(pad->pad.sThumbLY);
        pad->fX2 = stickValue(pad->pad.sThumbRX);
        pad->fY2 = stickValue(pad->pad.sThumbRY);
        if (x > STICK_MOVED || x < -STICK_MOVED) INPUT_ACTIVITY(self) = TRUE;
        if (pad->fY1 > STICK_MOVED || pad->fY1 < -STICK_MOVED) INPUT_ACTIVITY(self) = TRUE;
        if (pad->fX2 > STICK_MOVED || pad->fY2 < -STICK_MOVED) INPUT_ACTIVITY(self) = TRUE;       /* sic: fY2 */
        if (pad->fY2 > STICK_MOVED || pad->fY2 < -STICK_MOVED) INPUT_ACTIVITY(self) = TRUE;
        buttons = pad->pad.wButtons;
        last = pad->wLastButtons;
        pad->wLastButtons = buttons;
        pad->wPressedButtons = (last ^ buttons) & buttons;
        PAD_RELEASED(pad) = (last ^ buttons) & ~buttons;
        if (buttons) {
            INPUT_ACTIVITY(self) = TRUE;
            held = TRUE;
        }
        for (int b = 0; b < NUM_ANALOG_BUTTONS; b++) {
            int pressed = pad->pad.bAnalogButtons[b] > XINPUT_GAMEPAD_MAX_CROSSTALK;
            pad->bPressedAnalogButtons[b] = pressed && !pad->bLastAnalogButtons[b];
            if (pressed) {
                INPUT_ACTIVITY(self) = TRUE;
                held = TRUE;
            }
            pad->bLastAnalogButtons[b] = pressed;
        }
    }
    if (g_bInputSeenIdle) return;
    for (int i = 0; i < NUM_PADS; i++) {            /* what is still held from before does not count */
        XBGAMEPAD *pad = &self->gamepads[i];
        self->states[i].Gamepad.wButtons = 0;
        pad->wPressedButtons = 0;
        PAD_RELEASED(pad) = 0;
        pad->wLastButtons = 0;
        for (int b = 0; b < NUM_ANALOG_BUTTONS; b++) {
            self->states[i].Gamepad.bAnalogButtons[b] = 0;
            pad->pad.bAnalogButtons[b] = 0;
            pad->bPressedAnalogButtons[b] = 0;
            pad->bLastAnalogButtons[b] = 0;
        }
    }
    if (!held) g_bInputSeenIdle = TRUE;
}
