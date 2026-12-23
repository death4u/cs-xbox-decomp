/* gl_screen_w36.c - the screen (GoldSrc gl_screen.c; Xbox: centre, radio and chat texts localised to wide strings
 * for the UI), agent w36 */
#define W36_DEFINES_SCR_DrawCenterLines
#define W36_DEFINES_SCR_DrawCenterString
#define W36_DEFINES_SCR_DrawRadioText
#define W36_DEFINES_SCR_DrawChatText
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

/* 0552B0: SCR_DrawCenterLines (eax = str): the localised centre text line by line (up to 80 characters each) from
 * y down, typed out at scr_printspeed during an intermission */
void SCR_DrawCenterLines(const wchar16 *str, int x, int y, int r, int g, int b, int a)
{
    int remaining, l, key;
    float fy, width, height;

    if (cl_intermission)
        remaining = Q_ftol((cl_time - scr_centertime_start) * scr_printspeed_value);
    else
        remaining = 99999;
    for (;;) {
        for (l = 0; l < 80; l++) {
            if (!remaining || str[l] == '\n' || !str[l])
                break;
            remaining--;
            scr_centerline[l] = str[l];
        }
        if (!l)
            return;
        scr_centerline[l] = 0;
        fy = y;
        XFont_DrawText(scr_centerline, 8, x, fy, r, g, b, a, 0x220, 2);
        if (!g_bFontsLoaded)
            LoadFonts();
        key = 2;
        Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), scr_centerline, &width, &height, 1);
        y = Q_ftol(fy + height);
        if (!remaining)
            return;
        str += l;
        if (!*str)
            return;
        while (*str == '\n')
            str++;
    }
}

/* 055490: SCR_DrawCenterString: the previous centre text (black) and the current one (blue, fading out over its
 * last two seconds), centred */
void SCR_DrawCenterString(void)
{
    float alpha = scr_centertime_off * 0.5f;
    xreal w;

    if (alpha > 1.0f)
        alpha = 1.0f;
    else if (alpha <= 0)
        return;
    if (scr_centerstringW_prev) {
        w = XFont_TextWidth(1, scr_centerstringW_prev);
        if (w > 544.0f)
            w = 544.0f;
        SCR_DrawCenterLines(scr_centerstringW_prev, Q_ftol((640.0f - w) * 0.5f), 0x99, 0, 0, 0, 0xFF);
    }
    if (scr_centerstringW) {
        w = XFont_TextWidth(1, scr_centerstringW);
        if (w > 544.0f)
            w = 544.0f;
        SCR_DrawCenterLines(scr_centerstringW, Q_ftol((640.0f - w) * 0.5f), 0x74, 0, 0x58, 0x80, Q_ftol(alpha * 255.0f));
    }
}

/* 0555A0: SCR_DrawRadioText: the last radio message's sender (2.5 s) and text (5 s), fading out */
void SCR_DrawRadioText(void)
{
    xreal f;

    f = 1.0 - (cl_time - ui_radioTime) * 0.4;
    if (f >= 0)
        XFont_DrawText(ui_radioName, 8, 50.0f, 355.0f, 200, 200, 50, Q_ftol(f * 255.0f), 0x220, 1);
    f = 1.0 - (cl_time - ui_radioTime) * 0.2;
    if (f >= 0)
        XFont_DrawText(ui_radioText, 8, 50.0f, 380.0f, 50, 200, 50, Q_ftol(f * 255.0f), 0x220, 1);
}

/* 055670: SCR_DrawChatText: "sender text" of the last chat message, fading out over 5 s, in the small font;
 * centred, or from x 72 when wider than 496 */
void SCR_DrawChatText(void)
{
    wchar16 text[120];
    float alpha;
    xreal w, f;

    swprintf(text, u"%s %s", ui_chatName, ui_chatText);
    alpha = f = 1.0 - (cl_time - ui_chatTime) * 0.2;
    if (!(f >= 0))
        return;
    XFont_SetScale(1, 0.875f);
    w = XFont_TextWidth(1, text);
    if (w > 496.0f)
        XFont_DrawText(text, 8, 72.0f, 176.0f, 0, 0x58, 0x80, Q_ftol(alpha * 255.0f), 0x220, 1);
    else
        XFont_DrawText(text, 8, 320.0 - w * 0.5, 176.0f, 0, 0x58, 0x80, Q_ftol(alpha * 255.0f), 0x220, 1);
    XFont_SetScale(1, 1.0f);
}

/* 0559F0: SCR_Init */
void SCR_Init(void)
{
    Cvar_RegisterVariable(&scr_viewsize);
    Cvar_RegisterVariable(&scr_showpause);
    Cvar_RegisterVariable(&scr_conspeed);
    Cvar_RegisterVariable(&scr_centertime);
    Cvar_RegisterVariable(&scr_printspeed);
    Cvar_RegisterVariable(&scr_graphheight);
    Cvar_RegisterVariable(&scr_connectmsg);
    Cvar_RegisterVariable(&scr_connectmsg1);
    Cvar_RegisterVariable(&scr_connectmsg2);
    Cmd_AddCommand("screenshot", SCR_ScreenShot_f);
    Cmd_AddCommand("sizeup", SCR_SizeUp_f);
    Cmd_AddCommand("sizedown", SCR_SizeDown_f);
    scr_initialized = 1;
}
