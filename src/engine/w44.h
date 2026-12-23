/* w44.h - agent w44: keys.c rest (0x066000-0x066900), the Xbox GL layer (XGL_*, 0x06D770-0x0739FF), event playback
 * and edict parsing.  Builds on w32's header (w8 / w14 / w20 / w26 / w32 types). */
#ifndef W44_H
#define W44_H
#include "w32.h"
/* functions w44 defines that earlier redirect headers rename in the test image */
#undef Key_WriteBindings
#undef Key_CountBindings
#include "w44_test_redirect.h"

/* callees, declared again after the test redirect (which may have renamed them) */
const char *Key_KeynumToString(int keynum);                /* 065CD0 (ecx = keynum) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
void Cbuf_AddText(const char *text);                       /* 03B970 (edi = text) */
void Key_Message(int key);                                 /* 065B90 (eax = key) */
void FS_FPrintf(void *f, const char *fmt, ...);            /* 0468A0 */
void Con_Printf(const char *fmt, ...);                     /* 040790 */
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */
char *_itoa(int value, char *buf, int radix);              /* 22D7ED (CRT) */

/* ---- keys.c */
#define W44_K_ESCAPE 27
#define W44_K_SHIFT 134
enum { w44_key_game = 0, w44_key_message = 1, w44_key_menu = 2 };
typedef int (*w44_keyeventfn_t)(int down, int keynum, const char *pszCurrentBinding);
GLOBAL(int, keydown[256]);                                 /* 6CAFE0 */
GLOBAL(int, key_repeats[256]);                             /* 6CDBE0 */
GLOBAL(int, shift_down);                                   /* 551DE4 */
GLOBAL(int, con_forcedup);                                 /* 55190C */
GLOBAL(int, key_menuactive);                               /* 551910 (toggled by keys during demo playback) */
GLOBAL(w44_keyeventfn_t, cl_funcs_pKeyEvent);              /* 7D6D28 cl_funcs.pKeyEvent (HUD_Key_Event) */
typedef void (*w44_keyhookfn_t)(const char **);
GLOBAL(w44_keyhookfn_t, g_pfnKeyHook3785E4);       /* 3785E4 (an empty hook, 1141E0) */

int Key_CountBindings(void);
void Key_WriteBindings(w20_FileHandle_t f);
const char *Key_NameForBinding(const char *pBinding);
void Key_Event(int key, int down);

#endif
