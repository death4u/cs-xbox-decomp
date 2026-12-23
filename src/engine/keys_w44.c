/* keys_w44.c - keys.c rest (agent w44): binding queries, the config writer and Key_Event */
#include "w44.h"

/* 0661A0: Key_CountBindings - the number of keys with a non-empty binding */
int Key_CountBindings(void)
{
    int i, c = 0;
    for (i = 0; i < 256; i++) {
        if (keybindings[i] && keybindings[i][0])
            c++;
    }
    return c;
}

/* 0661F0: Key_WriteBindings (edi = f) - the bindings as "bind" commands for config.cfg */
void Key_WriteBindings(w20_FileHandle_t f)
{
    int i;
    for (i = 0; i < 256; i++) {
        if (keybindings[i] && keybindings[i][0])
            FS_FPrintf(f, "bind \"%s\" \"%s\"\n", Key_KeynumToString(i), keybindings[i]);
    }
}

/* 066230: Key_NameForBinding - the name of the first key bound to pBinding (a "+command" binding matches without its
 * '+'); NULL when none.  (The original first passes &pBinding to an empty hook, [3785E4] = 1141E0.) */
const char *Key_NameForBinding(const char *pBinding)
{
    int i;
    const char *b;
    g_pfnKeyHook3785E4(&pBinding);
    for (i = 0; i < 256; i++) {
        b = keybindings[i];
        if (!b || !b[0])
            continue;
        if (b[0] == '+')
            b++;
        if (!Q_strncasecmp(pBinding, b, (int)strlen(pBinding)))
            return Key_KeynumToString(i);
    }
    return 0;
}

/* builds "<binding with ';' -> ' <key>;'> <key>[;]" into buf; up: a leading '+' becomes '-' (the button release) */
static void Key_BuildButtonCmd(char *out, const char *kb, int key, int up)
{
    int semi = 0;
    for (; *kb; kb++) {
        if (up && *kb == '+') {
            *out++ = '-';
        } else if (*kb == ';') {
            *out++ = ' ';
            semi = 1;
            _itoa(key, out, 10);
            out += strlen(out);
            *out++ = ';';
        } else {
            *out++ = *kb;
        }
    }
    *out++ = ' ';
    _itoa(key, out, 10);
    out += strlen(out);
    if (semi)
        *out++ = ';';
    *out = 0;
}

/* 066510: Key_Event - a key went down or up.  The client DLL sees game keys first (HUD_Key_Event: 0 swallows the key).
 * Most keys do not repeat (backspace, pause and the keys 149, 150, 162, 168 do).  "+button" bindings send "+button key"
 * on the press and "-button key" on the release (also for the shifted key's binding); other bindings run on the press.
 * The Xbox build has no console / menu key handling: key_menu (2) without a menubound key is a "Bad key_dest". */
void Key_Event(int key, int down)
{
    char cmd[1024];
    const char *kb;
    int kn;

    keydown[key] = down;
    if (key_dest == w44_key_game && cl_funcs_pKeyEvent) {
        if (!cl_funcs_pKeyEvent(down != 0, key, keybindings[key]))
            return;
    }
    if (!down) {
        key_repeats[key] = 0;
    } else {
        key_repeats[key]++;
        if (key != 127 && key != 255 && key != 150 && key != 162 && key != 149 && key != 168 && key_repeats[key] > 1)
            return;   /* ignore most autorepeats */
        if (key >= 200 && !keybindings[key])
            Con_Printf("%s is unbound.\n", Key_KeynumToString(key));
    }
    if (key == W44_K_SHIFT)
        shift_down = down;

    if (!down) {
        /* key up events only generate commands if the binding is a button command (leading '+') */
        kb = keybindings[key];
        if (kb && kb[0] == '+') {
            Key_BuildButtonCmd(cmd, kb, key, 1);
            Cbuf_AddText(cmd);
            Cbuf_AddText("\n");
        }
        kn = keyshift[key];
        if (kn != key) {
            kb = keybindings[kn];
            if (kb && kb[0] == '+') {
                _snprintf(cmd, sizeof(cmd), "-%s %i\n", kb + 1, key);
                Cbuf_AddText(cmd);
            }
        }
        return;
    }

    if ((giSubState5EF188 & 0x10) && key != W44_K_ESCAPE)
        return;

    /* during demo playback, most keys bring up the menu */
    if (cls_demoplayback && !cls_spectator && consolekeys[key] && key_dest == w44_key_game) {
        key_menuactive = !key_menuactive;
        return;
    }

    if ((key_dest == w44_key_menu && menubound[key])
        || (key_dest == w44_key_game && (!con_forcedup || !consolekeys[key]))) {
        kb = keybindings[key];
        if (!kb)
            return;
        if (kb[0] == '+') {
            Key_BuildButtonCmd(cmd, kb, key, 0);
            Cbuf_AddText(cmd);
        } else {
            Cbuf_AddText(kb);
        }
        Cbuf_AddText("\n");
        return;
    }

    if (shift_down)
        key = keyshift[key];
    switch (key_dest) {
    case w44_key_game:
        break;
    case w44_key_message:
        Key_Message(key);
        break;
    default:
        Sys_Error("Bad key_dest");
        break;
    }
}
