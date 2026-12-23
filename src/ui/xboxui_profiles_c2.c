/* xboxui_profiles_c2.c - the list of the player profiles and the summary of the selected one */
#include "xboxui_frame_c2.h"
typedef struct { WString title; WStringVector lines; } WStringList;     /* "lines" fill in %0, %1 ... of the title */
typedef struct { wchar16 name[32]; char m_x40[0x4C - 0x40]; } SoundtrackEntry;
typedef struct { int allocator; SoundtrackEntry *begin, *end, *capacity; } SoundtrackVector;
GLOBAL(SoundtrackVector, g_Soundtracks);        /* 553F5C */
WStringList *WStringList_Append(WStringList *self, const WString *text);
void WStringVector_DestroyRange(WString *first, WString *last);
WString *WString_AssignSub(WString *self, const WString *from, unsigned position, unsigned count);
WString *WString_AppendSub(WString *self, const WString *from, unsigned position, unsigned count);
WString *WString_AppendChars(WString *self, int count, wchar16 character);
WString *WStr_Erase(WString *self, int position, int count);
WString *WString_Concat(WString *result, const WString *first, const WString *second);
WString *WString_ConcatText(WString *result, const wchar16 *first, const WString *second);
int swprintf_xb(wchar16 *to, const wchar16 *format, ...);
void UIProfileList_ShowSelected(UIProfileList *self, UIDialog *dialog);
void UIProfileList_Select(UIProfileList *self, UIDialog *dialog, const wchar16 *name);
void UIProfileList_ReadNames(UIProfileList *self, UIDialog *dialog);

static const wchar16 *UI_LocalizeWideText(const wchar16 *english)
{
    WString text;
    WString_Init(&text);
    WString_Set(&text, english);
    return UI_LocalizeWide(text);
}

/* 0CE150: UIProfileList_Construct */
UIProfileList *UIProfileList_Construct(UIProfileList *self)
{
    self->align = 0;
    self->rect.left = 40;
    self->rect.top = 100;
    self->rect.right = 540;
    self->rect.bottom = 280;
    self->selectFG[0] = self->selectFG[1] = self->selectFG[2] = self->selectFG[3] = 1;
    self->nonSelectFG[0] = self->nonSelectFG[1] = self->nonSelectFG[2] = 0;
    self->nonSelectFG[3] = 1;
    self->rowSpacing = 0;
    self->textScale = 1;
    UIImageBox_ConstructDefault(&self->highlightImage);
    self->count = 0;
    self->selection = self->current = 0;
    self->firstVisible = 0;
    return self;
}

/* 0CE1C0: UIProfileList_MoveUp */
void UIProfileList_MoveUp(UIProfileList *self)
{
    if (!self->count || !self->selection) return;
    self->selection--;
    UIProfileList_ShowSelected(self, g_pActiveScreen);
}

/* 0CE1F0: UIProfileList_MoveDown */
void UIProfileList_MoveDown(UIProfileList *self)
{
    if (!self->count || self->selection + 1 >= self->count) return;
    self->selection++;
    UIProfileList_ShowSelected(self, g_pActiveScreen);
}

/* 0CE220: UIProfileList_LoadSelected - false: the selected profile is damaged */
byte UIProfileList_LoadSelected(UIProfileList *self, UIProfile *profile)
{
    if (!self->count || !*(const int *)g_wszProfileName) return TRUE;
    if (g_bUIAllProfilesCorrupt) return FALSE;
    *profile = *(const UIProfile *)self->selectedName;
    self->current = self->selection;
    return TRUE;
}

/* 0CE270: UIProfileList_FindUsable - the selected profile or the next one that is not damaged; the defaults if there is none */
void UIProfileList_FindUsable(UIProfileList *self)
{
    if (self->count) {
        unsigned first;
        if (self->selection == self->count) {
            self->selection--;
            UIProfileList_ShowSelected(self, g_pActiveScreen);
        }
        first = self->selection;
        if (!g_bUIAllProfilesCorrupt) return;
        do {
            if (!g_bUIAllProfilesCorrupt) break;
            self->selection = (self->selection + 1) % self->count;
            UIProfileList_ShowSelected(self, g_pActiveScreen);
        } while (self->selection != first);
        if (self->selection != first) return;
    }
    g_ProfileState = g_DefaultProfile;
}

/* 0CE300: UIProfileList_DeleteSelected */
byte UIProfileList_DeleteSelected(UIProfileList *self)
{
    if (!self->count || Profile_Delete((UIProfile *)self->selectedName)) return FALSE;
    UIProfileList_ReadNames(self, g_pActiveScreen);
    if (self->selection < self->current) self->current--;
    if (self->selection == self->current) {
        UIProfileList_FindUsable(self);
        if (!g_bUIAllProfilesCorrupt) UIProfileList_LoadSelected(self, &g_ProfileState);
    }
    return TRUE;
}

/* 0CE370: UIProfileList_ReadNames */
void UIProfileList_ReadNames(UIProfileList *self, UIDialog *dialog)
{
    self->count = Profile_ListNames(self->names, 50);
    if (!self->count) {
        const wchar16 *text = UI_LocalizeWideText(u"You have no profiles.");
        WString_Set(&dialog->statusBox->text, text);
        return;
    }
    if (self->selection >= self->count) self->selection = self->count - 1;
    UIProfileList_ShowSelected(self, dialog);
}

/* --- the texts of the summary */
/* 0CE400: WString_FromWide */
WString *WString_FromWide(WString *self, const wchar16 *text)
{
    wchar16 copy[4096];
    copy[0] = 0;
    swprintf_xb(copy, u"%s", text);
    WString_Init(self);
    WString_Set(self, copy);
    return self;
}

/* 0CE480: WString_FromText */
WString *WString_FromText(WString *self, const WString *text)
{
    return WString_FromWide(self, WString_Text(text));
}

/* 0CE4C0: WStringList_Construct */
WStringList *WStringList_Construct(WStringList *self, const WString *title)
{
    WString_Init(&self->title);
    WString_AssignSub(&self->title, title, 0, ~0u);
    self->lines.begin = self->lines.end = self->lines.capacity = NULL;
    return self;
}

/* 0CE520: WStringList_Format - %0, %1 ... are the lines, %% is a percent sign */
WString *WStringList_Format(const WStringList *self, WString *result)
{
    WString text;
    const wchar16 *p = WString_Text(&self->title), *end = p + self->title.size;
    WString_Init(&text);
    for (; p != end; p++) {
        unsigned index = 0;
        signed char c;
        if (*p != '%') {
            WString_AppendChars(&text, 1, *p);
            continue;
        }
        if (++p == end) {
            WString_AppendChars(&text, 1, '%');
            break;
        }
        c = *p;
        if (c == '%') {
            WString_AppendChars(&text, 1, '%');
            continue;
        }
        while (c >= '0' && c <= '9') {
            index = index * 10 + (c - '0');
            if (++p == end) break;
            c = *p;
        }
        p--;
        if (self->lines.begin && index < (unsigned)(self->lines.end - self->lines.begin)) WString_AppendSub(&text, &self->lines.begin[index], 0, ~0u);
    }
    WString_Init(result);
    WString_AssignSub(result, &text, 0, ~0u);
    WString_Free(&text);
    return result;
}

/* static texts, translated on first use (their destructors at the end of the program are left out) */
static int NeedsText(byte *init, int bit)
{
    if (*init & bit) return FALSE;
    *init |= bit;
    return TRUE;
}
static void SetText(WString *text, const char *english)
{
    const wchar16 *wide = UI_LocalizeText(english);
    WString_Init(text);
    WString_Set(text, wide);
}
/* all of an array at once; a choice outside is the first */
static const WString *ChooseText(WString *texts, byte *init, const char *const *english, int count, signed char choice)
{
    int i;
    if (NeedsText(init, 1)) for (i = 0; i < count; i++) SetText(&texts[i], english[i]);
    return &texts[choice >= 0 && choice < count ? choice : 0];
}
GLOBAL(byte, s_OnOffInit); GLOBAL(WString, s_On); GLOBAL(WString, s_Off);                       /* 5D1170, 5D1154, 5D1138 */
GLOBAL(byte, s_AutoInit); GLOBAL(WString, s_On2); GLOBAL(WString, s_Off2); GLOBAL(WString, s_Auto);     /* 5D1134, 5D1118, 5D10FC, 5D10E0 */
GLOBAL(byte, s_LevelsInit); GLOBAL(WString, s_Levels[5]);                                       /* 5D10DC, 5D1050 */
GLOBAL(byte, s_DigitsInit); GLOBAL(WString, s_Digits[10]);                                      /* 5D1048, 5D0F30 */
GLOBAL(byte, s_VolumeOffInit); GLOBAL(WString, s_VolumeOff);                                    /* 5D1494, 5D1478 */
GLOBAL(byte, s_OrderInit); GLOBAL(WString, s_Standard); GLOBAL(WString, s_Random);              /* 5D0F28, 5D0F0C, 5D0EF0 */
GLOBAL(byte, s_NoneInit); GLOBAL(WString, s_None);                                              /* 5D0EEC, 5D0ED0 */
GLOBAL(byte, s_AppearInit); GLOBAL(WString, s_AppearOffline); GLOBAL(WString, s_AppearOnline);  /* 5D0ECC, 5D0EB0, 5D0E94 */
GLOBAL(byte, s_HandsInit); GLOBAL(WString, s_Hands[4]);                                         /* 5D0E90, 5D0E20 */
GLOBAL(byte, s_SummaryInit); GLOBAL(WString, s_Summary);                                        /* 5D14C0, 5D14A4 */

/* 0CE6A0: UI_GetOnOffText */
const WString *UI_GetOnOffText(byte choice)
{
    if (NeedsText(&s_OnOffInit, 1)) SetText(&s_On, "On");
    if (NeedsText(&s_OnOffInit, 2)) SetText(&s_Off, "Off");
    return choice ? &s_On : &s_Off;
}

/* 0CE7A0: UI_GetAutoText */
const WString *UI_GetAutoText(byte choice)
{
    if (NeedsText(&s_AutoInit, 1)) SetText(&s_On2, "On");
    if (NeedsText(&s_AutoInit, 2)) SetText(&s_Off2, "Off");
    if (NeedsText(&s_AutoInit, 4)) SetText(&s_Auto, "Auto");
    return choice == 2 ? &s_Auto : choice ? &s_On2 : &s_Off2;
}

/* 0CE930: UI_GetLevelText */
const WString *UI_GetLevelText(byte choice)
{
    static const char *const levels[] = { "Very Low", "Low", "Medium", "High", "Very High" };
    return ChooseText(s_Levels, &s_LevelsInit, levels, 5, choice);
}

/* 0CEAE0: UI_GetDigitText */
const WString *UI_GetDigitText(byte digit)
{
    static const char *const digits[] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };
    return ChooseText(s_Digits, &s_DigitsInit, digits, 10, digit);
}

/* 0CEDB0: UI_GetVolumeText - 0 to 99, 255: off */
const WString *UI_GetVolumeText(byte volume)
{
    signed char v = volume;
    if (NeedsText(&s_VolumeOffInit, 1)) SetText(&s_VolumeOff, "Off");
    if (v == -1) return &s_VolumeOff;
    return UI_GetDigitText(v >= 0 && v < 100 ? v / 10 : 0);
}

/* 0CEE90: UI_GetOrderText */
const WString *UI_GetOrderText(byte choice)
{
    if (NeedsText(&s_OrderInit, 1)) SetText(&s_Standard, "Standard");
    if (NeedsText(&s_OrderInit, 2)) SetText(&s_Random, "Random");
    return choice ? &s_Random : &s_Standard;
}

/* 0CEF90: UI_GetSoundtrackText */
WString *UI_GetSoundtrackText(WString *result, byte track)
{
    if (track == 255) {
        if (NeedsText(&s_NoneInit, 1)) SetText(&s_None, "None");
        WString_Init(result);
        WString_AssignSub(result, &s_None, 0, ~0u);
    } else {
        WString_Init(result);
        WString_Set(result, g_Soundtracks.begin[track].name);
    }
    return result;
}

/* 0CF0A0: UI_GetAppearText */
const WString *UI_GetAppearText(byte choice)
{
    if (NeedsText(&s_AppearInit, 1)) SetText(&s_AppearOffline, "Appear Offline");
    if (NeedsText(&s_AppearInit, 2)) SetText(&s_AppearOnline, "Appear Online");
    return choice ? &s_AppearOnline : &s_AppearOffline;
}

/* 0CF1A0: UI_GetHandsText */
const WString *UI_GetHandsText(byte choice)
{
    static const char *const hands[] = { "Right-Handed", "Left-Handed", "Right-Handed Mixed", "Left-Handed Mixed" };
    return ChooseText(s_Hands, &s_HandsInit, hands, 4, choice);
}

/* 0CF7C0: WStringList_Destruct */
void WStringList_Destruct(WStringList *self)
{
    if (self->lines.begin) {
        WStringVector_DestroyRange(self->lines.begin, self->lines.end);
        if (self->lines.begin) free(self->lines.begin);
    }
    self->lines.begin = self->lines.end = self->lines.capacity = NULL;
    WString_Free(&self->title);
}

/* 0CF310: UIProfileList_ShowSelected - reads the selected profile and describes it in the status box; the settings behind the buttons
 * are collected as well, but the text does not use them any more */
void UIProfileList_ShowSelected(UIProfileList *self, UIDialog *dialog)
{
    UIProfile *profile = (UIProfile *)self->selectedName;
    lstrcpynW(self->selectedName, self->names[self->selection], 16);
    if (Profile_LoadData(profile)) {
        if (dialog->statusBox) {
            const wchar16 *text = UI_LocalizeWideText(u"This profile is damaged.");
            WString_Set(&dialog->statusBox->text, text);
        }
        g_bUIAllProfilesCorrupt = TRUE;
    } else {
        if (dialog->statusBox) {
            enum { SETTINGS = 19 };
            const WString *settings[SETTINGS];
            WString menuTrack, gameTrack, result, text;
            WStringList list;
            const wchar16 *wide;
            int i;
            if (NeedsText(&s_SummaryInit, 1)) {
                wide = UI_LocalizeWideText(u"Inverted Look: %0\r\nLook Sensitivity: %1\r\nFast Look: %2\r\nLeft-Hand Weapons: %3\r\nDamage Vibration: %4\r\n"
                    u"Automatic Hints: %5\r\nThumbsticks: %6\r\nButtons: %7\r\n");
                WString_Init(&s_Summary);
                WString_Set(&s_Summary, wide);
            }
            settings[14] = UI_GetSoundtrackText(&gameTrack, profile->soundtrackGame);
            settings[13] = UI_GetSoundtrackText(&menuTrack, profile->soundtrackMenu);
            WStringList_Construct(&list, &s_Summary);
            settings[18] = UI_GetVolumeText(profile->online[3]);
            settings[17] = UI_GetAutoText(profile->online[1]);
            settings[16] = UI_GetOnOffText(profile->online[0]);
            settings[15] = UI_GetAppearText(profile->online[2]);
            settings[12] = UI_GetOrderText(profile->soundRow4);
            settings[11] = UI_GetVolumeText(profile->musicVolume);
            settings[10] = UI_GetVolumeText(profile->ambientVolume);
            settings[9] = UI_GetVolumeText(profile->voiceVolume);
            settings[8] = UI_GetVolumeText(profile->effectsVolume);
            settings[7] = UI_GetHandsText(profile->buttonLayout);
            settings[6] = UI_GetHandsText(profile->stickLayout);
            settings[5] = UI_GetOnOffText(profile->showHints);
            settings[4] = UI_GetOnOffText(profile->controller[4]);
            settings[3] = UI_GetOnOffText(profile->controller[3]);
            settings[2] = UI_GetOnOffText(profile->controller[2]);
            settings[1] = UI_GetLevelText(profile->controller[1]);
            settings[0] = UI_GetOnOffText(profile->controller[0]);
            for (i = 0; i < SETTINGS; i++) WStringList_Append(&list, settings[i]);
            WStringList_Format(&list, &result);
            WString_Init(&text);
            WString_AssignSub(&text, &result, 0, ~0u);
            wide = WString_Text(&text);
            WString_Set(&dialog->statusBox->text, wide);
            WString_Free(&text);
            WString_Free(&result);
            WStringList_Destruct(&list);
            WString_Free(&menuTrack);
            WString_Free(&gameTrack);
        }
        g_bUIAllProfilesCorrupt = FALSE;
    }
    lstrcpynW(g_wszProfileName, self->names[self->selection], 32);      /* sic: also the start of the next name if this one is full */
}

/* 0CF820: UIProfileList_Select - the first one if there is no such profile */
void UIProfileList_Select(UIProfileList *self, UIDialog *dialog, const wchar16 *name)
{
    unsigned i;
    self->selection = 0;
    if (!self->count) return;
    for (i = 0; i < self->count; i++)
        if (!wcscmp(name, self->names[i])) {
            self->selection = i;
            break;
        }
    UIProfileList_ShowSelected(self, dialog);
}

/* 0CF890: UIDialog_ParseProfileList */
byte UI_ParseJustifyElement(const char *word, int *justify);
byte UI_ParsePointElement(const char *word, const char *name, float *point);
byte UI_ParseColorElement(const char *word, const char *name, float *color);
byte UI_ParseIntElement(const char *word, int *value, const char *name);
byte UI_ParseFloatElement(const char *word, float *value, const char *name);
byte UI_ParseImageElement(const char *word, const char *name, UIImageBox *box);
static void UI_ParseExpectedToken(char token)
{
    UI_SkipSpace();
    if (*g_pszUIParse != token) UI_ParseError("XBoxUIClient_ParseExpectedToken: expected token '%c'; found '%c' instead.\n", token, *(const signed char *)g_pszUIParse);
    g_pszUIParse++;
}
void UIDialog_ParseProfileList(UIDialog *self)
{
    char word[256];
    UIProfileList *list;
    const char *p;
    if (self->profileList) {
        UI_ParseError("Can't do two profile lists at once!\n");
        return;
    }
    list = malloc(sizeof *list);
    self->profileList = list ? UIProfileList_Construct(list) : NULL;
    UI_ParseExpectedToken('{');
    for (;;) {
        /* the lines are counted by UI_ParseName */
        for (p = g_pszUIParse; isspace(*(const signed char *)p); p++) ;
        if (*p == '}') break;
        for (p = g_pszUIParse; isspace(*(const signed char *)p); p++) ;
        if (!*p) UI_ParseError("XBoxUIClient_ParseProfileList: unexpected EOF while parsing layout \"%s\".\n", self->name);
        UI_ParseName(word);
        list = self->profileList;
        if (UI_ParseJustifyElement(word, &list->align) || UI_ParsePointElement(word, "Location", &list->rect.left) || UI_ParsePointElement(word, "Size", &list->rect.right)
            || UI_ParseColorElement(word, "SelectFG", list->selectFG) || UI_ParseColorElement(word, "NonSelectFG", list->nonSelectFG)
            || UI_ParseIntElement(word, &list->rowSpacing, "RowSpacing") || UI_ParseFloatElement(word, &list->textScale, "TextScale")
            || UI_ParseImageElement(word, "HighlightImage", &list->highlightImage)) continue;
        UI_ParseError("XBoxUIClient_ParseLayout_XXXX: \"%s\" layout directive not supported\n", word);
    }
    UI_ParseExpectedToken('}');
    list = self->profileList;
    list->rect.right += list->rect.left;        /* until now the size */
    list->rect.bottom = list->rect.top + list->rect.bottom;
}

/* 0CFB20: UIDialog_ResetProfileList - the screen opens: select the profile in use */
void UIDialog_ResetProfileList(UIDialog *self)
{
    UIProfileList *list = self->profileList;
    if (!list) return;
    list->count = 0;
    list->selection = 0;
    list->firstVisible = 0;
    list->repeatTime = 0;
    list->wasUp = list->wasDown = TRUE;
    UIProfileList_ReadNames(list, self);
    if (list->count) {
        UIProfileList_Select(list, self, g_ProfileState.name);
        list->current = list->selection;
    }
    g_bUIProfileListChanged = FALSE;
    g_wszUIProfileToSelect[0] = 0;
}

/* a name that is too wide loses its last letters and gets "..." */
static void UIProfileList_FitName(const UIProfileList *self, WString *name, WString *dots, unsigned maxWidth)
{
    while (name->size) {
        WString both;
        float width = 0, height = 0;
        WString_Concat(&both, name, dots);
        g_pUIFont->scaleX = g_pUIFont->scaleY = g_flUITextScale * (xreal)self->textScale;
        Font_GetTextExtent(g_pUIFont, WString_Text(&both), &width, &height, TRUE);
        g_pUIFont->scaleX = g_pUIFont->scaleY = 1;
        WString_Free(&both);
        if (width <= (float)maxWidth) break;
        WString_Set(dots, u"...");
        WStr_Erase(name, name->size - 1, -1);
    }
}

/* 0CFB90: UIDialog_DrawProfileList */
void UIDialog_DrawProfileList(UIDialog *self)
{
    UIProfileList *list = self->profileList;
    unsigned rowHeight, rows, width, i;
    float rowHeightF, x, y;
    if (!list) return;
    if (g_bUIProfileListChanged) {
        unsigned selection, current;
        UIProfileList_ReadNames(list, self);
        selection = list->selection;
        UIProfileList_Select(list, self, g_ProfileState.name);
        current = list->selection;
        list->selection = selection;
        list->current = current;
        g_bUIProfileListChanged = FALSE;
    }
    if (g_wszUIProfileToSelect[0]) {
        UIProfileList_Select(list, self, g_wszUIProfileToSelect);
        g_wszUIProfileToSelect[0] = 0;
    }
    rowHeight = (int)(g_iUIFontHeight * (xreal)list->textScale + list->rowSpacing);
    rowHeightF = rowHeight;
    rows = (int)(((xreal)list->rect.bottom - list->rect.top) / rowHeightF);
    if (list->firstVisible > list->selection) list->firstVisible = list->selection;
    else if (list->firstVisible + rows <= list->selection) list->firstVisible = list->selection - rows + 1;
    if (list->firstVisible + rows > list->count) list->firstVisible = list->count > rows ? list->count - rows : 0;
    x = list->rect.left;
    y = list->rect.top;
    width = (int)((xreal)list->rect.right - list->rect.left);
    /* arrows: there is more above, below */
    self->backgroundImages[1]->image->color[3] = list->firstVisible ? 1 : 0;
    self->backgroundImages[2]->image->color[3] = list->firstVisible + rows < list->count ? 1 : 0;
    for (i = 0; i < rows && list->firstVisible + i < list->count; i++) {
        WString name, dots;
        const UIColor *color;
        float scale = g_flUITextScale * (xreal)list->textScale;
        int selected = list->firstVisible + i == list->selection;
        if (selected) {
            UIImageBox *box = &list->highlightImage;
            float topLeft[2] = { x + box->rect.left, y + box->rect.top }, bottomRight[2];
            bottomRight[0] = topLeft[0] + box->rect.right;
            bottomRight[1] = topLeft[1] + box->rect.bottom;
            UI_DrawImage(box->image, box->image->color, topLeft, bottomRight);
        }
        WString_Init(&name);
        WString_Set(&name, list->names[list->firstVisible + i]);
        WString_Init(&dots);
        WString_Set(&dots, u"");
        UIProfileList_FitName(list, &name, &dots, width);
        WString_AppendSub(&name, &dots, 0, ~0u);
        color = (const UIColor *)(selected ? list->selectFG : list->nonSelectFG);
        UI_DrawText(&name, g_pUIFont, width / 2 + (xreal)x, y, *color, scale, scale, list->align | UIALIGN_LEFT, width);
        y += rowHeightF;
        WString_Free(&dots);
        WString_Free(&name);
    }
    if (list->current < list->count) {
        static const UIColor grey = { 0.24f, 0.29f, 0.33f, 1.0f };
        WString name, label, text;
        float scale = g_flUITextScale * 0.75;
        WString_Init(&name);
        WString_Set(&name, list->names[list->current]);
        WString_Init(&label);
        WString_Set(&label, u"Current profile selected: ");
        WString_ConcatText(&text, UI_LocalizeWide(label), &name);
        UI_DrawText(&text, g_pUIFont, 83, 370, grey, scale, scale, UIALIGN_LEFT, 492);
        WString_Free(&text);
        WString_Free(&name);
    }
}
