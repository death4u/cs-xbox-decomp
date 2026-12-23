/* gl_screen_w36.c - the screen (GoldSrc gl_screen.c; Xbox: centre, radio and chat texts localised to wide strings
 * for the UI), agent w36 */
#include "r_w36.h"
#undef SCR_CenterPrint          /* (w24's redirect: defined here) */

/* 055180: SCR_CenterPrint (esi = str): the centre text for scr_centertime seconds (kept, while it shows, when a
 * vote count is up and the new text is only another vote) */
void SCR_CenterPrint(const char *str)
{
    const wchar16 *localized = UI_LocalizeText(str);

    if (str && strstr(scr_centerstring, "Required number of votes") && strstr(str, "A player cast a vote for map change")
        && scr_centertime_off > 0)
        return;
    strncpy(scr_centerstring, str, sizeof(scr_centerstring) - 1);
    scr_centertime_start = cl_time;
    scr_centertime_off = scr_centertime_value;
    if (scr_centerstringW && scr_centerstringW_prev && wcscmp(scr_centerstringW, scr_centerstringW_prev))
        scr_centerstringW_prev = scr_centerstringW;
    scr_centerstringW = localized;
}

/* 055230: UI_SetRadioText (ebx = name): the radio message and its sender, localised, shown from now */
void UI_SetRadioText(const char *name, const char *text)
{
    wcscpy(ui_radioName, UI_Localize(name));
    wcscpy(ui_radioText, UI_LocalizeText(text));
    ui_radioTime = cl_time;
}

/* 055270: UI_SetChatText (ebx = name): the chat message and its sender, localised, shown from now */
void UI_SetChatText(const char *name, const char *text)
{
    wcscpy(ui_chatName, UI_Localize(name));
    wcscpy(ui_chatText, UI_LocalizeText(text));
    ui_chatTime = cl_time;
}
