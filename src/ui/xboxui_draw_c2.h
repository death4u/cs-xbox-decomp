#ifndef XBOXUI_DRAW_C2_H
#define XBOXUI_DRAW_C2_H
/* xboxui_draw_c2.h - what the menus draw with, and the state of the controller */
#include "xboxui_c2.h"
typedef struct { char m_x0[0x10]; float scaleX, scaleY; } UIFont;        /* CXBFont of the Xbox SDK samples */
enum { UIFONT_RIGHT = 1, UIFONT_CENTER_X = 2, UIFONT_CENTER_Y = 4, UIFONT_TRUNCATED = 8 };
typedef struct { float angle, length, deadZone; } UIStick;               /* angle in radians, counterclockwise from the right */
enum { UIPAD_A = 1 };
GLOBAL(UIFont *, g_pUIFont);                    /* 5523E8 */
GLOBAL(float, g_flUITextScale);                 /* 37AA98 */
GLOBAL(UIStick, g_UIStick);                     /* 385424 */
GLOBAL(int, g_iUIButtons);                      /* 5523C0 */
GLOBAL(byte, g_bUITimeRuns);                    /* 552358 */
GLOBAL(int, g_iUIFrameTime);                    /* 552368: milliseconds */
GLOBAL(float, g_flTwoPi);                       /* 554200 */
enum { UI_REPEAT_FIRST = 500, UI_REPEAT_NEXT = 400 };     /* a direction that is held repeats every 100 ms after half a second */
int Font_GetTextExtent(UIFont *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
void Font_DrawText(UIFont *font, float x, float y, unsigned color, const wchar16 *text, int flags, float maxWidth);
void UI_DrawText(const WString *text, UIFont *font, float x, float y, UIColor color, float scaleX, float scaleY, int flags, float maxWidth);
void UI_DrawFrame(const float *color, float left, float top, float right, float bottom);
void UI_DrawImage(UIImage *image, const float *color, const float *topLeft, const float *bottomRight);
void UI_NormalizeAngle(float *angle);           /* to 0 .. 2 pi */
void S_Play2D(const char *name, int unused);
int GetLanguage_xb(void);
#endif
