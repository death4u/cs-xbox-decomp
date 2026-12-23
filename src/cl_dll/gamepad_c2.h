#ifndef GAMEPAD_C2_H
#define GAMEPAD_C2_H
/* gamepad_c2.h - the state of the four controllers: XBGAMEPAD of the XDK samples with additions of the game; only the fields used so far */
typedef struct {
    unsigned short wButtons;
    unsigned char bAnalogButtons[8];   /* pressure; more than XINPUT_GAMEPAD_MAX_CROSSTALK (30): pressed */
    char m_xA[0xA];
    float fX1, fY1, fX2, fY2;          /* the thumb sticks, -1..1 */
    unsigned short wLastButtons, wPressedButtons;      /* 24: digital buttons held; pressed in this frame */
    int bLastAnalogButtons[8];         /* 28: A B X Y black white, triggers: held */
    char m_x48[0xD4 - 0x48];
    void *hDevice;                     /* D4 */
    int bInserted, bRemoved;           /* in this frame */
} gamepad_t;
_Static_assert(sizeof(gamepad_t) == 0xE0, "gamepad_t");
enum { XINPUT_GAMEPAD_START = 0x10, XINPUT_GAMEPAD_LEFT_THUMB = 0x40 };
GLOBAL(gamepad_t, g_Gamepads[4]);            /* 384F78 */
GLOBAL(int, g_iActiveGamepad);               /* 3852F8 */
#endif
