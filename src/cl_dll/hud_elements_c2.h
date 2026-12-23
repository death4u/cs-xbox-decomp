#ifndef HUD_ELEMENTS_C2_H
#define HUD_ELEMENTS_C2_H
/* hud_elements_c2.h: the elements of the HUD (hlsdk cl_dll/hud.h).  Class layouts in src/dlls/fields_c24.txt */
#include "hud_c2.h"
#include "../ui/xboxui_c2.h"
#define gHudHealth ((CHudHealth *)&gHUD.m_Health)
#define gHudMessage ((CHudMessage *)&gHUD.m_Message)
#define gHudTrain ((CHudTrain *)&gHUD.m_Train)
#define gHudUseIcon ((CHudUseIcon *)&gHUD.m_UseIcon)
#define WEAPON_SUIT 31
#define MIN_ALPHA 100                        /* of a number that is not fading */
#define FADE_TIME 100
#define HUD_FADE_SPEED 20                    /* per second */
#define GREEN_R 40                           /* the texts of the Xbox are green */
#define GREEN_G 255
#define GREEN_B 40
#define DMG_IMAGE_LIFE 2                     /* seconds that image is up */
GLOBAL(byte, g_bFontsLoaded); GLOBAL(char, g_FontMap[]);
GLOBAL(int, giDmgHeight); GLOBAL(int, giDmgWidth);   /* 548F34, 548F38 */
void LoadFonts(void); void **FontMap_Index(void *map, const int *key); int LoadSprite(const char *pszName);
const wchar16 *UI_LocalizeText(const char *text);
int Font_GetTextExtent(void *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
float XFont_DrawText(const wchar16 *text, int flags, float x, float y, int r, int g, int b, int a, int width, int bShadow);
int CHud_DrawHudNumberString(CHud *self, int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b);
int CHud_DrawHudString(const char *szText, int xpos, int ypos, int r, int g, int b);
int CHud_DrawHudStringReverse(const char *szString, int xpos, int ypos, int iMinX, int r, int g, int b);
float READ_COORD(void);
int rand(void);
float *Vector_Normalize(const float *v, float *result);
#define HOOK_MESSAGE(x) gEngfuncs.pfnHookUserMsg(#x, MsgFunc_##x)
#define SpriteWidth(rc) ((rc)->right - (rc)->left)
#define SpriteHeight(rc) ((rc)->bottom - (rc)->top)
/* the number of a fading element: 100 to 228 while m_fFade runs from 100 down to 0 */
static inline int FadeAlpha(float *fade)
{
    if (*fade != 0) {
        xreal f = *fade - gHUD.m_flTimeDelta * HUD_FADE_SPEED;

        *fade = f;
        if (f <= 0)
            *fade = 0;
        return (int)((xreal)*fade * 0.01f * 128 + MIN_ALPHA);
    }
    return MIN_ALPHA;
}
#endif
