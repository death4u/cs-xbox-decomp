#ifndef LOADSCREEN_C2_H
#define LOADSCREEN_C2_H
/* loadscreen_c2.h - the picture with the bar that is shown while a map loads */
GLOBAL(int, g_iLevelPicture);                   /* 37A5BC: texture "levelloadscreen", -1: not loaded */
GLOBAL(int, g_iLoadPicture);                    /* 37A5C0: texture "loadscreen" */
GLOBAL(int, g_x5520A4);                         /* the loading screen is shown */
#define g_bLoadScreenActive g_x5520A4
GLOBAL(int, g_iLoadBarX); GLOBAL(int, g_iLoadBarParam);     /* 5520AC, 5520B0: what the bar was drawn with last; the second is not used */
void LoadScreen_Draw(void);
void LoadScreen_DrawBar(int x, int param);
#endif
