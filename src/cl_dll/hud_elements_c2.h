#ifndef HUD_ELEMENTS_C2_H
#define HUD_ELEMENTS_C2_H
/* hud_elements_c2.h: the elements of the HUD (hlsdk cl_dll/hud.h).  Class layouts in src/dlls/fields_c24.txt */
#include "hud_c2.h"
char *strstr(const char *, const char *);
#include "../ui/xboxui_c2.h"
#define gHudHealth ((CHudHealth *)&gHUD.m_Health)
#define gHudMessage ((CHudMessage *)&gHUD.m_Message)
#define gHudTrain ((CHudTrain *)&gHUD.m_Train)
#define gHudUseIcon ((CHudUseIcon *)&gHUD.m_UseIcon)
#define gHudBattery ((CHudBattery *)&gHUD.m_Battery)
#define gHudAmmoSecondary ((CHudAmmoSecondary *)&gHUD.m_AmmoSecondary)
#define gHudGeiger ((CHudGeiger *)&gHUD.m_Geiger)
#define gHudStatusIcons ((CHudStatusIcons *)&gHUD.m_StatusIcons)
#define gHudMenu ((CHudMenu *)&gHUD.m_Menu)
#define gHudSayText ((CHudSayText *)&gHUD.m_SayText)
#define gHudStatusBar ((CHudStatusBar *)&gHUD.m_StatusBar)
#define gHudTimer ((CHudTimer *)&gHUD.m_RoundTimer)
#define gHudProgressBar ((CHudProgressBar *)&gHUD.m_ProgressBar)
#define gHudDeathNotice ((CHudDeathNotice *)&gHUD.m_DeathNotice)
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
GLOBAL(int, g_iPlayerClass);                 /* 54873C */
GLOBAL(char, g_szLocalisedText[1024]);       /* 5C9870 */
void SetLocalisedText(const char *msg, char *dst_buffer, int buffer_size);
char *BufferedLocaliseText(const char *msg);
void CHudStatusIcons_EnableIcon(CHudStatusIcons *self, const char *pszIconName, byte red, byte green, byte blue, byte flash);
void CHudStatusIcons_DisableIcon(CHudStatusIcons *self, const char *pszIconName);
/* a menu covers the texts: a menu of the types 2, 3, 5, 6 before the player has chosen a class */
static inline int MenuHidesTexts(void)
{
    const CMenuPanel *menu = gViewPort->m_pCurrentMenu;
    int id;

    if (!menu || g_iPlayerClass != 0)
        return FALSE;
    id = menu->m_iMenuID;
    return id == 2 || id == 3 || id == 5 || id == 6;
}
#endif
