/* xboxui_reader_c2.c - reading the menu files: loading, comments, words; the simple parts of a screen */
#include "../engine/xbox_memory_c2.h"
#include "../engine/com_loadfile_c2.h"
#include "xboxui_frame_c2.h"
int isalnum(int c);

/* 0CD9A0: UI_LoadFile */
char *UI_LoadFile(const char *file)
{
    return (char *)COM_LoadFile_inl(file, LOADFILE_MALLOC, NULL);
}

/* 0CDB40: UI_StripComments - of C and C++; a comment over several lines keeps its line ends */
void UI_StripComments(char *text)
{
    char *out = text;
    while (*text) {
        if (text[0] == '/' && text[1] == '/') {
            while (*text != '\n' && *text != '\r')
                if (!*++text) {
                    *out = 0;
                    return;
                }
        } else if (text[0] == '/' && text[1] == '*') {
            text += 2;
            if (!*text) break;
            while (text[1]) {
                if (text[0] == '*' && text[1] == '/') {
                    text += 2;
                    break;
                }
                if (*text == '\n' || *text == '\r') *out++ = *text;
                text++;
            }                                   /* sic: the last letter of a file with an open comment stays */
        } else *out++ = *text++;
    }
    *out = 0;
}

/* 0CDBC0: UI_SkipSpace */
void UI_SkipSpace(void)
{
    for (; isspace(*(const signed char *)g_pszUIParse); g_pszUIParse++) if (*g_pszUIParse == '\n') g_iUIParseLine++;
}

/* 0CDC00: UI_ParseName */
void UI_ParseName(char *name)
{
    const char *end;
    int length;
    UI_SkipSpace();
    for (end = g_pszUIParse; isalnum(*(const signed char *)end) || *end == '_'; end++) ;
    length = end - g_pszUIParse;
    if (length <= 0) UI_ParseError("XBoxUIClient_ParseName: expected name token; found '%c' instead.\n", *(const signed char *)g_pszUIParse);
    strncpy(name, g_pszUIParse, length);
    g_pszUIParse = end;
    name[length] = 0;
}

static void UI_ParseExpectedToken(char token)
{
    UI_SkipSpace();
    if (*g_pszUIParse != token) UI_ParseError("XBoxUIClient_ParseExpectedToken: expected token '%c'; found '%c' instead.\n", token, *(const signed char *)g_pszUIParse);
}

/* 0CDC70: UI_ParseQuotedString */
void UI_ParseQuotedString(char *text)
{
    const char *end;
    int length;
    UI_SkipSpace();
    UI_ParseExpectedToken('"');
    for (end = ++g_pszUIParse; *end != '"'; end++) {
        if (*end == '\n' || *end == '\r') UI_ParseError("XBoxUIClient_ParseQuotedString: unexpected EOL while parsing quoted string\n");
        if (!*end) UI_ParseError("XBoxUIClient_ParseQuotedString: unexpected EOF while parsing quoted string\n");
    }
    length = end - g_pszUIParse;
    if (length < 0) UI_FatalError("XBoxUIClient_ParseQuotedString: quoted string had NEGATIVE length!\n");
    strncpy(text, g_pszUIParse, length);
    text[length] = 0;
    g_pszUIParse = end;
    UI_ParseExpectedToken('"');
    g_pszUIParse++;
}

/* 0CDD40: UIDialog_AddBackgroundImage */
void UIDialog_AddBackgroundImage(UIDialog *self, const char *text)
{
    UIImageBox *image;
    if (self->backgroundImageCount >= UISCREEN_IMAGES) {
        UI_ParseError("Exceeded maximum number (%d) of background images for pie \"%s\"!\n", UISCREEN_IMAGES, self->name);
        return;
    }
    image = malloc(sizeof *image);
    self->backgroundImages[self->backgroundImageCount] = image ? UIImageBox_Construct(image, text) : NULL;
    self->backgroundImageCount++;
}

/* 0CDDD0: UIDialog_AddBackgroundText */
void UIDialog_AddBackgroundText(UIDialog *self, const char *layout, const char *text)
{
    UIText *box;
    if (self->backgroundTextCount >= UISCREEN_TEXTS) {
        UI_ParseError("Exceeded maximum number (%d) of background text strings for pie \"%s\"!\n", UISCREEN_TEXTS, self->name);
        return;
    }
    box = malloc(sizeof *box);
    self->backgroundText[self->backgroundTextCount] = box ? UIText_Construct(box, layout, text) : NULL;
    self->backgroundTextCount++;
}

/* 0CDE70: UIStatusBox_Construct */
UIStatusBox *UIStatusBox_Construct(UIStatusBox *self)
{
    self->style.rect.left = self->style.rect.top = self->style.rect.right = self->style.rect.bottom = 0;
    self->style.textColor[0] = self->style.textColor[1] = self->style.textColor[2] = self->style.textColor[3] = 1;
    self->style.boxColor[0] = self->style.boxColor[1] = self->style.boxColor[2] = 0;
    self->style.boxColor[3] = 1;
    self->style.scale = 1.9f;
    WString_Init(&self->text);
    return self;
}

/* 0CDEB0: UIDialog_AddStatusBox - colours of text and box (0 to 255), place, size, text size */
void UIDialog_AddStatusBox(UIDialog *self, const char *text)
{
    int color[8], i;
    float width = 640, height = 480;
    UIStatusBox *box;
    if (self->statusBox) {
        UI_ParseError("Can't do two status boxes at once!\n");
        return;
    }
    box = malloc(sizeof *box);
    if (box) UIStatusBox_Construct(box);
    for (i = 0; i < 8; i++) color[i] = 255;
    self->statusBox = box;
    sscanf(text, "%d %d %d %d %d %d %d %d %f %f %f %f %f", &color[0], &color[1], &color[2], &color[3], &color[4], &color[5], &color[6], &color[7],
        &box->style.rect.left, &box->style.rect.top, &width, &height, &box->style.scale);
    box->style.rect.right = width + box->style.rect.left;
    box->style.rect.bottom = height + box->style.rect.top;
    for (i = 0; i < 4; i++) {
        box->style.textColor[i] = color[i] * (1 / 255.0f);
        box->style.boxColor[i] = color[4 + i] * (1 / 255.0f);
    }
}

/* 0CE030: UIDialog_DrawStatusBox */
void UIDialog_DrawStatusBox(UIDialog *self)
{
    UIStatusBox *box = self->statusBox;
    WString text;
    float scale;
    if (!box) return;
    WString_Init(&text);
    WString_AssignSub(&text, &box->text, 0, ~0u);
    UI_DrawFrame(box->style.boxColor, box->style.rect.left, box->style.rect.top, box->style.rect.right, box->style.rect.bottom);
    scale = g_flUITextScale * (xreal)box->style.scale;
    UI_DrawText(&text, g_pUIFont, box->style.rect.left, box->style.rect.top, *(const UIColor *)box->style.textColor, scale, scale, UIALIGN_LEFT,
        box->style.rect.right - box->style.rect.left);
    WString_Free(&text);
}
