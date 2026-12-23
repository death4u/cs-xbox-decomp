/* xboxui_parse_c2.c - reading the text files that describe the menus (FrontEndUI*.txt, InGameUI*.txt):
 *     MainMenu { MenuType "generic"  OnButtonDownB "back"  BackgroundText "255 255 255 255 100 80" "#Title"  Table { ... }  Play { ... } }
 * Mistakes in the files end the game (UI_ParseError), so the functions do not have to clean up after them. */
#include "xboxui_parse_c2.h"
#include "ui_c2.h"

/* what comes after the white space, without moving on (the line counter only counts consumed lines) */
static inline char UI_PeekChar(void)
{
    const char *p = g_pszUIParse;
    while (isspace(*p)) p++;
    return *p;
}

static inline void UI_ParseExpected(char expected)
{
    UI_SkipSpace();
    if (*g_pszUIParse != expected) UI_ParseError("XBoxUIClient_ParseExpectedToken: expected token '%c'; found '%c' instead.\n", expected, *g_pszUIParse);
    g_pszUIParse++;
}

/* the text up to the closing quote, for the two functions that report the attribute it belongs to */
#define PARSE_ATTRIBUTE_TEXT(text, function, where, ...) do { \
    const char *end; \
    UI_SkipSpace(); \
    UI_ParseExpected('"'); \
    for (end = g_pszUIParse; *end != '"'; end++) { \
        if (*end == '\n' || *end == '\r') UI_ParseError(function ": unexpected EOL while parsing attribute \"%s\" in " where ".\n", __VA_ARGS__); \
        if (!*end) UI_ParseError(function ": unexpected EOF while parsing attribute \"%s\" in " where ".\n", __VA_ARGS__); \
    } \
    if (end - g_pszUIParse <= 0) UI_ParseError(function ": found empty string value for attribute \"%s\" in " where " \n", __VA_ARGS__); \
    strncpy(text, g_pszUIParse, end - g_pszUIParse); \
    text[end - g_pszUIParse] = 0; \
    next = end; \
} while (0)

/* 0D4460: UIPiece_AddHighlightText */
void UIPiece_AddHighlightText(UIPiece *self, UIDialog *dialog, const char *layout, const char *text)
{
    if (self->highlightTextCount >= UISCREEN_TEXTS) {
        UI_ParseError("Exceeded maximum number (%d) of background text strings for piece \"%s\" in pie \"%s\"!\n", UISCREEN_TEXTS, self->name, dialog->name);
        return;
    }
    self->highlightText[self->highlightTextCount] = UIText_Construct(malloc(sizeof(UIText)), layout, text);
    self->highlightTextCount++;
}

/* 0D44F0: UIDialog_AddHighlightText (the original checks the number of background texts) */
void UIDialog_AddHighlightText(UIDialog *self, const char *layout, const char *text)
{
    if (self->backgroundTextCount >= UISCREEN_TEXTS) {
        UI_ParseError("Exceeded maximum number (%d) of highlight text strings for pie \"%s\"!\n", UISCREEN_TEXTS, self->name);
        return;
    }
    self->highlightText[self->highlightTextCount] = UIText_Construct(malloc(sizeof(UIText)), layout, text);
    self->highlightTextCount++;
}

/* 0D4590: UIDialog_AddCachedImage */
void UIDialog_AddCachedImage(UIDialog *self, const char *text)
{
    if (self->cachedImageCount >= UISCREEN_IMAGES) {
        UI_ParseError("Exceeded maximum number (%d) of cached images for pie \"%s\"!\n", UISCREEN_IMAGES, self->name);
        return;
    }
    self->cachedImages[self->cachedImageCount] = UIImage_Construct(malloc(sizeof(UIImage)), text);
    self->cachedImageCount++;
}

/* 0D4620: UIPiece_SetBackgroundImage */
void UIPiece_SetBackgroundImage(UIPiece *self, UIDialog *dialog, const char *text)
{
    if (self->background) {
        UI_ParseError("Piece \"%s\" in pie \"%s\" specified more than one BackgroundImage (\"%s\") - this is only legal at the root pie menu level.\n", self->name, dialog->name, text);
        return;
    }
    self->background = UIImageBox_Construct(malloc(sizeof(UIImageBox)), text);
}

/* 0D46B0: UIDialog_SetDoubleAttribute (attributes with two texts) */
void UIDialog_SetDoubleAttribute(UIDialog *self, const char *name, const char *layout, const char *text)
{
    if (!stricmp(name, "HighlightText")) UIDialog_AddHighlightText(self, layout, text);
    else if (!stricmp(name, "BackgroundText")) UIDialog_AddBackgroundText(self, layout, text);
    else if (!stricmp(name, "EditBox")) UIDialog_AddEditBox(self, layout, text);
    else UI_ParseError("XBoxUIClient_SetPieDoubleAttributeStrings: pie \"%s\" : \"%s\" is not a valid pie double-attribute name!\n", self->name, name);
}

/* the commands of A and Start, and those of B and Back, stand in for each other */
static inline void UIDialog_SetSharedCommand(char **command, char **other, const char *text)
{
    if (*command) free(*command);
    if (!*other) *other = UI_CopyString(text);
    *command = UI_CopyString(text);
}

/* 0D4740: UIDialog_SetAttribute */
void UIDialog_SetAttribute(UIDialog *self, const char *name, const char *text)
{
    static const struct { const char *name; int offset; } strings[] = {
#define STRING_ATTRIBUTE(name, field) { name, __builtin_offsetof(UIDialog, field) }
        STRING_ATTRIBUTE("EnterSound", enterSound), STRING_ATTRIBUTE("SelectSound", selectSound), STRING_ATTRIBUTE("HighlightSound", highlightSound),
        STRING_ATTRIBUTE("ErrorSound", errorSound), STRING_ATTRIBUTE("BuySuccessSound", buySuccessSound), STRING_ATTRIBUTE("BuyFailureSound", buyFailureSound),
        STRING_ATTRIBUTE("CommandSimulate1", commandSimulate1), STRING_ATTRIBUTE("CommandSimulate2", commandSimulate2),
        STRING_ATTRIBUTE("CommandSelect", commandSelect), STRING_ATTRIBUTE("CommandHighlight", commandHighlight),
        STRING_ATTRIBUTE("OnButtonUpX", onButtonUp[UIBUTTON_X]), STRING_ATTRIBUTE("OnButtonUpY", onButtonUp[UIBUTTON_Y]),
        STRING_ATTRIBUTE("OnButtonUpBlack", onButtonUp[UIBUTTON_BLACK]), STRING_ATTRIBUTE("OnButtonUpWhite", onButtonUp[UIBUTTON_WHITE]),
        STRING_ATTRIBUTE("OnButtonUpLT", onButtonUp[UIBUTTON_LT]), STRING_ATTRIBUTE("OnButtonUpRT", onButtonUp[UIBUTTON_RT]),
        STRING_ATTRIBUTE("OnButtonUpDPad_N", onButtonUp[UIBUTTON_DPAD_N]), STRING_ATTRIBUTE("OnButtonUpDPad_S", onButtonUp[UIBUTTON_DPAD_S]),
        STRING_ATTRIBUTE("OnButtonUpDPad_W", onButtonUp[UIBUTTON_DPAD_W]), STRING_ATTRIBUTE("OnButtonUpDPad_E", onButtonUp[UIBUTTON_DPAD_E]),
        STRING_ATTRIBUTE("OnButtonUpLStick", onButtonUp[UIBUTTON_LSTICK]), STRING_ATTRIBUTE("OnButtonUpRStick", onButtonUp[UIBUTTON_RSTICK]),
        STRING_ATTRIBUTE("OnButtonDownX", onButtonDown[UIBUTTON_X]), STRING_ATTRIBUTE("OnButtonDownY", onButtonDown[UIBUTTON_Y]),
        STRING_ATTRIBUTE("OnButtonDownBlack", onButtonDown[UIBUTTON_BLACK]), STRING_ATTRIBUTE("OnButtonDownWhite", onButtonDown[UIBUTTON_WHITE]),
        STRING_ATTRIBUTE("OnButtonDownLT", onButtonDown[UIBUTTON_LT]), STRING_ATTRIBUTE("OnButtonDownRT", onButtonDown[UIBUTTON_RT]),
        STRING_ATTRIBUTE("OnButtonDownDPad_N", onButtonDown[UIBUTTON_DPAD_N]), STRING_ATTRIBUTE("OnButtonDownDPad_S", onButtonDown[UIBUTTON_DPAD_S]),
        STRING_ATTRIBUTE("OnButtonDownDPad_W", onButtonDown[UIBUTTON_DPAD_W]), STRING_ATTRIBUTE("OnButtonDownDPad_E", onButtonDown[UIBUTTON_DPAD_E]),
        STRING_ATTRIBUTE("OnButtonDownLStick", onButtonDown[UIBUTTON_LSTICK]), STRING_ATTRIBUTE("OnButtonDownRStick", onButtonDown[UIBUTTON_RSTICK]),
        STRING_ATTRIBUTE("OnEntry", onEntry),
#undef STRING_ATTRIBUTE
    };
    static const struct { const char *name; byte up, button, other; } shared[] = {
        { "OnButtonUpA", 1, UIBUTTON_A, UIBUTTON_START }, { "OnButtonUpB", 1, UIBUTTON_B, UIBUTTON_BACK },
        { "OnButtonUpStart", 1, UIBUTTON_START, UIBUTTON_A }, { "OnButtonUpBack", 1, UIBUTTON_BACK, UIBUTTON_B },
        { "OnButtonDownA", 0, UIBUTTON_A, UIBUTTON_START }, { "OnButtonDownB", 0, UIBUTTON_B, UIBUTTON_BACK },
        { "OnButtonDownStart", 0, UIBUTTON_START, UIBUTTON_A }, { "OnButtonDownBack", 0, UIBUTTON_BACK, UIBUTTON_B },
    };
    unsigned i;
    if (!stricmp(name, "MenuType")) {
        self->menuType = UI_CopyString(text);
        if (FStrEq(self->menuType, "buymenu")) {            /* the defaults; not on the heap */
            self->onButtonDown[UIBUTTON_LSTICK] = "!BuyButtonDown";
            self->onButtonUp[UIBUTTON_LSTICK] = "!BuyButtonUp";
        }
        return;
    }
    for (i = 0; i < sizeof(strings) / sizeof(strings[0]); i++)
        if (!stricmp(name, strings[i].name)) {
            *(char **)((byte *)self + strings[i].offset) = UI_CopyString(text);
            return;
        }
    for (i = 0; i < sizeof(shared) / sizeof(shared[0]); i++)
        if (!stricmp(name, shared[i].name)) {
            char **commands = shared[i].up ? self->onButtonUp : self->onButtonDown;
            UIDialog_SetSharedCommand(&commands[shared[i].button], &commands[shared[i].other], text);
            return;
        }
    if (!stricmp(name, "PieceOffsetDegrees")) self->pieceOffset = atof(text) * 0.017453292f;
    else if (!stricmp(name, "BackgroundImage")) UIDialog_AddBackgroundImage(self, text);
    else if (!stricmp(name, "CachedImage")) UIDialog_AddCachedImage(self, text);
    else if (!stricmp(name, "SelectBox0")) UIDialog_AddSelectBox(self, 0, text);
    else if (!stricmp(name, "SelectBox1")) UIDialog_AddSelectBox(self, 1, text);
    else if (!stricmp(name, "SelectBox2")) UIDialog_AddSelectBox(self, 2, text);
    else if (!stricmp(name, "SelectBox3")) UIDialog_AddSelectBox(self, 3, text);
    else if (!stricmp(name, "SelectBox4")) UIDialog_AddSelectBox(self, 4, text);
    else if (!stricmp(name, "VirtualKeyboard")) UIDialog_AddKeyboard(self, text);
    else if (!stricmp(name, "StatusBox")) UIDialog_AddStatusBox(self, text);
    else if (!stricmp(name, "modal")) self->modal = atoi(text);
    else if (!stricmp(name, "ControlPassThrough")) self->controlPassThrough = atoi(text) != 0;
    else UI_ParseError("XBoxUIClient_SetPieAttributeString: pie \"%s\" : \"%s\" is not a valid pie attribute name!\n", self->name, name);
}

/* --- tables */

/* 0D4FD0: UICell_ParseListItem: ListOption "label" "value" */
void UICell_ParseListItem(const char *word, UIDialog *dialog, UICell *cell)
{
    char text[1024], valueText[1024];
    CString labelText, value;
    WString label;
    if (stricmp(word, "ListOption") && stricmp(word, "ListDefault")) {
        UI_ParseError("XBoxUIClient_ParseTableCellListItem : unknown cell list item \"%s\" for pie \"%s\"\n", word, dialog->name);
        return;
    }
    UI_ParseQuotedString(text);
    CString_Init(&labelText);
    StdString_Assign(&labelText, text, strlen_(text));
    UI_LocalizeString(&label, &labelText);
    CString_Free(&labelText);
    UI_ParseQuotedString(valueText);
    CString_Init(&value);
    StdString_Assign(&value, valueText, strlen_(valueText));
    UICell_AddChoice(cell, &label, &value, !stricmp(word, "ListDefault"), TRUE);
    CString_Free(&value);
    WString_Free(&label);
}

/* 0D51A0: UICell_ParseList */
void UICell_ParseList(UICell *cell, UIDialog *dialog)
{
    char word[256];
    UI_ParseExpected('{');
    while (UI_PeekChar() != '}') {
        if (!UI_PeekChar()) UI_ParseError("XBoxUIClient_ParseCellBlock: unexpected EOF while parsing table cell in pie \"%s\".\n", dialog->name);
        UI_ParseName(word);
        UICell_ParseListItem(word, dialog, cell);
    }
    UI_ParseExpected('}');
}

/* 0D52B0: UIRow_ParseElement */
void UIRow_ParseElement(UIDialog *dialog, const char *word, UIRow *row)
{
    char text[1024];
    if (!stricmp(word, "CellGlow")) {
        UI_ParseQuotedString(text);
        g_bUINextCellGlow = atoi(text) != 0;
    } else if (!stricmp(word, "CellFixed")) {
        CString labelText;
        WString label;
        UI_ParseQuotedString(text);
        CString_Init(&labelText);
        StdString_Assign(&labelText, text, strlen_(text));
        UI_LocalizeString(&label, &labelText);
        CString_Free(&labelText);
        UIRow_AddLabel(row, g_UIWhite, &label, g_UITransparent);
        WString_Free(&label);
    } else if (!stricmp(word, "CellList")) {
        UICell cell;
        UICell_Construct(&cell);
        UICell_ParseList(&cell, dialog);
        cell.column = UIRow_CellCount(row);
        UIRow_AppendCell(row, &cell);
        UICell_Destroy(&cell);
    } else if (!stricmp(word, "CommandSelect")) {
        UI_ParseQuotedString(text);
        row->command = UI_CopyString(text);
    } else if (!stricmp(word, "Table")) {
        UIDialog_ParseRowTable(dialog, row);
    } else if (!stricmp(word, "highlightImage")) {
        UI_ParseQuotedString(text);
        row->highlightImage = UIImageBox_Construct(malloc(sizeof(UIImageBox)), text);
    } else {
        UI_ParseError("XBoxUIClient_ParseTableRowElement: \"%s\" row directive not supported\n", word);
    }
}

/* image name, its colour and the size it is drawn with; the image is loaded at once */
static inline void UIImageBox_Parse(UIImageBox *box, const char *text)
{
    char name[80];
    sscanf(text, "%s %f %f %f %f %f %f %f %f", name, &box->image->color[0], &box->image->color[1], &box->image->color[2], &box->image->color[3],
        &box->rect.left, &box->rect.top, &box->rect.right, &box->rect.bottom);
    box->image->name = UI_CopyString(name);
    box->image->texture = UI_LoadTexture(name);
}

/* 0D55C0: UITable_ParseLayoutElement */
void UITable_ParseLayoutElement(UITable *table, const char *word)
{
    static const struct { const char *name; int offset; } colors[] = {
        { "HighlightFG", __builtin_offsetof(UITable, highlightFG) }, { "DisableFG", __builtin_offsetof(UITable, disableFG) },
        { "SelectFG", __builtin_offsetof(UITable, selectFG) }, { "NonSelectFG", __builtin_offsetof(UITable, nonSelectFG) },
        { "SelectBG", __builtin_offsetof(UITable, selectBG) }, { "NonSelectBG", __builtin_offsetof(UITable, nonSelectBG) },
        { "HeaderFG", __builtin_offsetof(UITable, headerFG) }, { "HeaderBG", __builtin_offsetof(UITable, headerBG) },
    };
    char text[1024];
    float point[2], size[2];
    unsigned i;
    for (i = 0; i < sizeof(colors) / sizeof(colors[0]); i++)
        if (!stricmp(word, colors[i].name)) {
            float color[4];
            UI_ParseQuotedString(text);
            UIColor_Parse(color, text);
            memcpy((byte *)table + colors[i].offset, color, sizeof(color));
            return;
        }
    if (!stricmp(word, "ColumnWidthPercentage")) {
        UI_ParseQuotedString(text);
        UITable_AddColumnWidth(table, atof(text) * 0.01f);
    } else if (!stricmp(word, "ColumnWidthTextMargin")) {
        UI_ParseQuotedString(text);
        UITable_AddColumnMargin(table, atof(text));
    } else if (!stricmp(word, "ColumnJustify")) {
        UI_ParseQuotedString(text);
        UITable_AddColumnJustify(table, stricmp(text, "center") ? UIALIGN_LEFT : UIALIGN_LEFT | UIALIGN_CENTER);
    } else if (!stricmp(word, "TableLocation")) {           /* the size stays */
        UI_ParseQuotedString(text);
        table->frame.right -= table->frame.left;
        table->frame.bottom -= table->frame.top;
        UIPoint_Parse(point, text);
        table->frame.left = point[0];
        table->frame.top = point[1];
        table->frame.right += table->frame.left;
        table->frame.bottom += table->frame.top;
    } else if (!stricmp(word, "TableSize")) {
        UI_ParseQuotedString(text);
        UIPoint_Parse(point, text);
        UIPoint_Add(size, point, &table->frame.left);
        table->frame.right = size[0];
        table->frame.bottom = size[1];
    } else if (!stricmp(word, "TableVerticalWrap")) {
        table->verticalWrap = TRUE;
    } else if (!stricmp(word, "TableResetRow")) {
        table->resetRow = TRUE;
    } else if (!stricmp(word, "TableRowSpacing")) {
        UI_ParseQuotedString(text);
        sscanf(text, "%d", &table->rowSpacing);
    } else if (!stricmp(word, "TableTextScale")) {
        UI_ParseQuotedString(text);
        sscanf(text, "%f", &table->textScale);
    } else if (!stricmp(word, "HighlightImage")) {
        UI_ParseQuotedString(text);
        UIImageBox_Parse(&table->highlightImage, text);
    } else if (!stricmp(word, "NonHighlightImage")) {
        UI_ParseQuotedString(text);
        UIImageBox_Parse(&table->nonHighlightImage, text);
    } else {
        UI_ParseError("XBoxUIClient_ParseTableLayoutElement: \"%s\" layout directive not supported\n", word);
    }
}

/* The next six are the layout elements of the list of profiles: they read the value and return true if the word is the one they
 * look for. */

/* 0D5CE0: UI_ParseJustifyElement */
byte UI_ParseJustifyElement(const char *word, int *justify)
{
    char text[1024];
    if (stricmp(word, "ColumnJustify")) return FALSE;
    UI_ParseQuotedString(text);
    *justify = stricmp(text, "center") ? UIALIGN_LEFT : UIALIGN_CENTER;
    return TRUE;
}

/* 0D5D70: UI_ParsePointElement */
byte UI_ParsePointElement(const char *word, const char *name, float *point)
{
    char text[1024];
    float x = 0, y = 0;
    if (stricmp(word, name)) return FALSE;
    UI_ParseQuotedString(text);
    sscanf(text, "%f %f", &x, &y);
    point[0] = x;
    point[1] = y;
    return TRUE;
}

/* 0D5E10: UI_ParseColorElement */
byte UI_ParseColorElement(const char *word, const char *name, float *color)
{
    char text[1024];
    float value[4];
    if (stricmp(word, name)) return FALSE;
    UI_ParseQuotedString(text);
    sscanf(text, "%f %f %f %f", &value[0], &value[1], &value[2], &value[3]);
    memcpy(color, value, sizeof(value));
    return TRUE;
}

/* 0D5EB0: UI_ParseIntElement */
byte UI_ParseIntElement(const char *word, int *value, const char *name)
{
    char text[1024];
    if (stricmp(word, name)) return FALSE;
    UI_ParseQuotedString(text);
    sscanf(text, "%d", value);
    return TRUE;
}

/* 0D5F30: UI_ParseFloatElement */
byte UI_ParseFloatElement(const char *word, float *value, const char *name)
{
    char text[1024];
    if (stricmp(word, name)) return FALSE;
    UI_ParseQuotedString(text);
    sscanf(text, "%f", value);
    return TRUE;
}

/* 0D5FB0: UI_ParseImageElement */
byte UI_ParseImageElement(const char *word, const char *name, UIImageBox *box)
{
    char text[1024];
    if (stricmp(word, name)) return FALSE;
    UI_ParseQuotedString(text);
    UIImageBox_Parse(box, text);
    return TRUE;
}

/* 0D6060: UITable_ParseRow */
void UITable_ParseRow(UITable *table, UIDialog *dialog, byte header)
{
    char word[256];
    UIRow row;
    row.command = NULL;
    row.flags = 0;
    row.cells.begin = row.cells.end = row.cells.capacity = NULL;
    row.table = NULL;
    row.highlightImage = NULL;
    UI_ParseExpected('{');
    while (UI_PeekChar() != '}') {
        if (!UI_PeekChar()) UI_ParseError("XBoxUIClient_ParseTableRowBlock: unexpected EOF while parsing table row in pie \"%s\".\n", dialog->name);
        UI_ParseName(word);
        UIRow_ParseElement(dialog, word, &row);
    }
    UI_ParseExpected('}');
    if (header) {
        row.flags |= UIROW_HEADER;
        table->header.command = row.command;
        table->header.flags = row.flags;
        UICellVector_Assign(&table->header.cells, &row.cells);
        table->header.table = row.table;
        table->header.highlightImage = row.highlightImage;
    } else {
        UIRowVector_PushBack(&table->rows, &row);
    }
    UICellVector_Destroy(&row.cells);
}

/* 0D6220: UITable_ParseLayout */
void UITable_ParseLayout(UITable *table, UIDialog *dialog)
{
    char word[256];
    UI_ParseExpected('{');
    while (UI_PeekChar() != '}') {
        if (!UI_PeekChar()) UI_ParseError("XBoxUIClient_ParseTableLayoutBlock: unexpected EOF while parsing table layout in pie \"%s\".\n", dialog->name);
        UI_ParseName(word);
        UITable_ParseLayoutElement(table, word);
    }
    UI_ParseExpected('}');
}

/* 0D6330: UITable_ParseElement */
void UITable_ParseElement(UITable *table, UIDialog *dialog, const char *word)
{
    if (!stricmp(word, "Row")) UITable_ParseRow(table, dialog, FALSE);
    else if (!stricmp(word, "Header")) UITable_ParseRow(table, dialog, TRUE);
    else if (!stricmp(word, "Layout")) UITable_ParseLayout(table, dialog);
    else UI_ParseError("XBoxUIClient_ParseTableElement : unknown table element \"%s\" in pie \"%s\"\n", word, dialog->name);
}

/* 0D63B0: UITable_ParseBlock */
void UITable_ParseBlock(UIDialog *dialog, UITable *table)
{
    char word[256];
    UI_ParseExpected('{');
    while (UI_PeekChar() != '}') {
        if (!UI_PeekChar()) UI_ParseError("XBoxUIClient_ParseTableBlock: unexpected EOF while parsing table in pie \"%s\".\n", dialog->name);
        UI_ParseName(word);
        UITable_ParseElement(table, dialog, word);
    }
    UI_ParseExpected('}');
}

/* a table with the name of its screen */
static inline UITable *UITable_New(UIDialog *dialog)
{
    UIRect frame = { 40, 100, 600, 300 };
    UITable *table = malloc(sizeof(UITable));
    CString name;
    CString_Init(&name);
    StdString_Assign(&name, dialog->name, strlen_(dialog->name));
    UITable_Construct(table, &frame, &name);
    CString_Free(&name);
    return table;
}

/* 0D64D0: UIDialog_ParseTable */
void UIDialog_ParseTable(UIDialog *self, byte active)
{
    UITable *table;
    if (active) {
        if (self->table) UI_ParseError("XBoxUIClient_ParseTable: pie \"%s\" : Only one active table definition (\"Table\") per pie is allowed!\n", self->name);
    } else {
        if (self->passiveTable) UI_ParseError("XBoxUIClient_ParseTable: pie \"%s\" : Only one passive table definition (\"PassiveTable\") per pie is allowed!\n", self->name);
    }
    table = UITable_New(self);
    if (active) self->table = table;
    else self->passiveTable = table;
    UITable_ParseBlock(self, table);
    UITable_UpdateInner(table);
    UITable_ResetChoices(table);
}

/* 0D6630: UIDialog_ParseRowTable (a table inside a row) */
void UIDialog_ParseRowTable(UIDialog *self, UIRow *row)
{
    UITable *table = UITable_New(self);
    UITable_ParseBlock(self, table);
    UITable_UpdateInner(table);
    UITable_ResetChoices(table);
    row->table = table;
}

/* --- the screens and their pieces */

/* 0D6750: UIDialog_ParseAttribute */
void UIDialog_ParseAttribute(UIDialog *self, const char *name)
{
    char text[1024];
    const char *next;
    PARSE_ATTRIBUTE_TEXT(text, "XBoxUIClient_ParsePieAttribute", "pie \"%s\"", name, self->name);
    UIDialog_SetAttribute(self, name, text);
    g_pszUIParse = next;
    UI_ParseExpected('"');
}

/* 0D6880: UIPiece_ParseDoubleAttribute */
void UIPiece_ParseDoubleAttribute(UIPiece *self, UIDialog *dialog, const char *name)
{
    char layout[1024], text[1024];
    UI_ParseQuotedString(layout);
    UI_ParseQuotedString(text);
    if (!stricmp(name, "HighlightText")) UIPiece_AddHighlightText(self, dialog, layout, text);
    else UI_ParseError("XBoxUIClient_SetPiePieceDoubleAttributeStrings: pie \"%s\", piece \"%s\" : \"%s\" is not a valid pie piece double-attribute name!\n", dialog->name, self->name, name);
}

/* 0D6920: UIPiece_SetAttribute */
void UIPiece_SetAttribute(UIPiece *self, UIDialog *dialog, const char *name, const char *text)
{
    float point[2];
    UIImage image;
    if (!stricmp(name, "CommandSelect")) {
        self->commandSelect = UI_CopyString(text);
    } else if (!stricmp(name, "Disable")) {
        if (!stricmp(text, "true")) self->disabled = TRUE;
    } else if (!stricmp(name, "CommandHighlight")) {
        self->commandHighlight = UI_CopyString(text);
    } else if (!stricmp(name, "ImageLocation")) {
        UIPoint_Parse(point, text);
        self->image.left = point[0];
        self->image.top = point[1];
    } else if (!stricmp(name, "ImageSize")) {
        UIPoint_Parse(point, text);
        self->image.right = point[0];
        self->image.bottom = point[1];
    } else if (!stricmp(name, "ImageNormal")) {
        UIImage_Copy(&self->normal, UIImage_Construct(&image, text));
    } else if (!stricmp(name, "ImageHighlight")) {
        UIImage_Copy(&self->highlight, UIImage_Construct(&image, text));
    } else if (!stricmp(name, "BackgroundImage")) {
        UIPiece_SetBackgroundImage(self, dialog, text);
    } else {
        UI_ParseError("XBoxUIClient_SetPiePieceAttributeString: pie \"%s\", piece \"%s\" : \"%s\" is not a valid pie attribute name!\n", dialog->name, self->name, name);
    }
}

/* 0D6AB0: UIImage_Copy */
void UIImage_Copy(UIImage *self, const UIImage *from) { *self = *from; }

/* 0D6AE0: UIPiece_ParseAttribute */
void UIPiece_ParseAttribute(UIDialog *dialog, UIPiece *self, const char *name)
{
    char text[1024];
    const char *next;
    PARSE_ATTRIBUTE_TEXT(text, "XBoxUIClient_ParsePiePieceAttribute", "piece \"%s\" in pie \"%s\"", name, self->name, dialog->name);
    UIPiece_SetAttribute(self, dialog, name, text);
    g_pszUIParse = next;
    UI_ParseExpected('"');
}

static inline int UI_IsListed(const char *const *names, const char *word)
{
    for (; *names; names++)
        if (!stricmp(word, *names)) return TRUE;
    return FALSE;
}

/* 0D6C30: UIPiece_ParseBlock */
void UIPiece_ParseBlock(UIDialog *dialog, UIPiece *self)
{
    char word[256];
    UI_ParseExpected('{');
    while (UI_PeekChar() != '}') {
        if (!UI_PeekChar()) UI_ParseError("XBoxUIClient_ParsePiePieceBlock: unexpected EOF while parsing piece block \"%s\" in pie \"%s\".\n", self->name, dialog->name);
        UI_ParseName(word);
        if (UI_IsListed(g_UIDoubleAttributeNames, word)) UIPiece_ParseDoubleAttribute(self, dialog, word);
        else if (UI_IsListed(g_UIAttributeNames, word)) UIPiece_ParseAttribute(dialog, self, word);
        else UI_ParseError("XBoxUIClient_ParsePiePieceBlock: unknown pie piece attribute name \"%s\" in piece \"%s\" in pie \"%s\".\n", word, self->name, dialog->name);
    }
    UI_ParseExpected('}');
}

/* 0D6DF0: UIDialog_ParsePiece */
void UIDialog_ParsePiece(UIDialog *self, const char *name)
{
    UIPiece *piece = UIPiece_Construct(malloc(sizeof(UIPiece)));
    piece->name = UI_CopyString(name);
    UIPiece_ParseBlock(self, piece);
    self->pieces[self->pieceCount] = piece;
    self->pieceCount++;
}

/* 0D6E80: UIDialog_ParseBlock */
void UIDialog_ParseBlock(UIDialog *self)
{
    char word[256], layout[1024], text[1024];
    UI_ParseExpected('{');
    while (UI_PeekChar() != '}') {
        if (!UI_PeekChar()) UI_ParseError("XBoxUIClient_ParsePieBlock: unexpected EOF while parsing pie block \"%s\".\n", self->name);
        UI_ParseName(word);
        if (UI_IsListed(g_UIDoubleAttributeNames, word)) {
            UI_ParseQuotedString(layout);
            UI_ParseQuotedString(text);
            UIDialog_SetDoubleAttribute(self, word, layout, text);
        } else if (UI_IsListed(g_UIAttributeNames, word)) UIDialog_ParseAttribute(self, word);
        else if (!stricmp(word, "Table")) UIDialog_ParseTable(self, TRUE);
        else if (!stricmp(word, "PassiveTable")) UIDialog_ParseTable(self, FALSE);
        else if (!stricmp(word, "ProfileList")) UIDialog_ParseProfileList(self);
        else UIDialog_ParsePiece(self, word);
    }
    UI_ParseExpected('}');
}

/* 0D70B0: UI_ParseScreen */
void UI_ParseScreen(void)
{
    char name[256];
    UIDialog *screen = UIDialog_Construct(malloc(sizeof(UIDialog)));
    UI_ParseName(name);
    screen->name = UI_CopyString(name);
    UIDialog_ParseBlock(screen);
    screen->next = g_pScreens;
    g_pScreens = screen;
}

/* 0D7160: UI_ParseScreens */
void UI_ParseScreens(const char *text)
{
    g_pszUIParse = text;
    g_iUIParseLine = 1;
    while (UI_PeekChar()) UI_ParseScreen();
}

/* 0D71B0: UI_LoadScreens */
void UI_LoadScreens(const char *file)
{
    char *text = UI_LoadFile(file);
    if (!text) return;
    UI_StripComments(text);
    UI_ParseScreens(text);
    free(text);
}
