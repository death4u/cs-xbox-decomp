/* xboxui_data_c2.c - constructors, destructors and small functions of the menu data (xboxui_c2.h) */
#include "xboxui_parse_c2.h"
#include "ui_c2.h"

/* --- places, colours, images, texts */

/* 0DA360: UIPoint_Parse */
float *UIPoint_Parse(float *point, const char *text)
{
    point[0] = point[1] = 0;
    sscanf(text, "%f %f", &point[0], &point[1]);
    return point;
}

/* 0DA390: UIPoint_Add */
float *UIPoint_Add(float *sum, const float *a, const float *b)
{
    float x = a[0] + b[0], y = a[1] + b[1];
    sum[0] = x;
    sum[1] = y;
    return sum;
}

/* 0DA3C0: UIColor_Parse */
float *UIColor_Parse(float *color, const char *text)
{
    sscanf(text, "%f %f %f %f", &color[0], &color[1], &color[2], &color[3]);
    return color;
}

static inline void UIColor_Set(float *color, float red, float green, float blue, float alpha)
{
    color[0] = red;
    color[1] = green;
    color[2] = blue;
    color[3] = alpha;
}

static inline void UIColor_SetBytes(float *color, const int *bytes)
{
    int i;
    for (i = 0; i < 4; i++) color[i] = bytes[i] * (1 / 255.0f);
}

static inline UIImage *UIImage_New(void)
{
    UIImage *image = malloc(sizeof(UIImage));
    if (!image) return NULL;
    image->texture = -1;
    UIColor_Set(image->color, 1, 1, 1, 1);
    image->name = NULL;
    return image;
}

/* 0DA3F0: UIImage_Construct ("name red green blue alpha", colours up to 255) */
UIImage *UIImage_Construct(UIImage *self, const char *text)
{
    char name[256] = "";                       /* not cleared in the original */
    int color[4] = { 255, 255, 255, 255 };
    UIColor_Set(self->color, 1, 1, 1, 1);
    sscanf(text, "%s %d %d %d %d", name, &color[0], &color[1], &color[2], &color[3]);
    UIColor_SetBytes(self->color, color);
    self->name = UI_CopyString(name);
    self->texture = -1;
    return self;
}

/* 0DA4F0: UIImageBox_ConstructDefault */
UIImageBox *UIImageBox_ConstructDefault(UIImageBox *self)
{
    self->image = UIImage_New();
    self->rect.left = self->rect.top = 0;
    self->rect.right = 640;
    self->rect.bottom = 480;
    return self;
}

/* 0DA540: UIImageBox_Construct ("name red green blue alpha left top width height") */
UIImageBox *UIImageBox_Construct(UIImageBox *self, const char *text)
{
    char name[256] = "";                       /* not cleared in the original */
    int color[4] = { 255, 255, 255, 255 };
    float width = 640, height = 480;
    self->rect.left = self->rect.top = 0;
    sscanf(text, "%s %d %d %d %d %f %f %f %f", name, &color[0], &color[1], &color[2], &color[3], &self->rect.left, &self->rect.top, &width, &height);
    self->rect.right = width + self->rect.left;
    self->rect.bottom = height + self->rect.top;
    self->image = UIImage_New();
    self->image->name = UI_CopyString(name);
    UIColor_SetBytes(self->image->color, color);
    return self;
}

/* 0DA6E0: UIText_Construct ("red green blue alpha left top width height scale") */
UIText *UIText_Construct(UIText *self, const char *layout, const char *text)
{
    int color[4] = { 255, 255, 255, 255 };
    float width = 640, height = 480;
    self->rect.left = self->rect.top = 0;
    self->align = UIALIGN_LEFT;
    self->scale = 1;
    WString_Init(&self->text);
    sscanf(layout, "%d %d %d %d %f %f %f %f %f", &color[0], &color[1], &color[2], &color[3], &self->rect.left, &self->rect.top, &width, &height, &self->scale);
    self->rect.right = width + self->rect.left;
    self->rect.bottom = height + self->rect.top;
    WString_Set(&self->text, UI_LocalizeText(text));
    UIColor_SetBytes(self->color, color);
    return self;
}

/* 0D7F80: UIText_Destroy */
void UIText_Destroy(UIText *self) { WString_Free(&self->text); }

/* --- pieces and screens */

/* 0DA830: UIPiece_Construct */
UIPiece *UIPiece_Construct(UIPiece *self)
{
    self->commandSelect = self->commandHighlight = NULL;
    self->disabled = FALSE;
    self->image.left = self->image.top = 0;
    self->image.right = 640;
    self->image.bottom = 480;
    self->normal.texture = -1;
    UIColor_Set(self->normal.color, 1, 1, 1, 1);
    self->normal.name = NULL;
    self->highlight.texture = -1;
    UIColor_Set(self->highlight.color, 1, 1, 1, 1);
    self->highlight.name = NULL;
    self->background = NULL;
    self->highlightTextCount = 0;
    return self;
}

/* 0DABE0: UIDialog_Construct */
UIDialog *UIDialog_Construct(UIDialog *self)
{
    int i;
    self->name = self->menuType = NULL;
    self->enterSound = self->selectSound = self->highlightSound = self->errorSound = self->buySuccessSound = self->buyFailureSound = NULL;
    self->commandSimulate1 = self->commandSimulate2 = self->commandSelect = self->commandHighlight = NULL;
    for (i = 0; i < UIBUTTONS; i++) self->onButtonDown[i] = self->onButtonUp[i] = NULL;
    self->onEntry = NULL;
    self->pieceOffset = 0;
    self->pieceCount = 0;
    self->modal = 0;
    self->controlPassThrough = FALSE;
    self->backgroundImageCount = self->backgroundTextCount = self->highlightTextCount = self->cachedImageCount = 0;
    self->next = self->below = NULL;
    self->table = self->passiveTable = NULL;
    self->profileList = NULL;
    self->keyboard = NULL;
    self->editBox = NULL;
    self->statusBox = NULL;
    for (i = 0; i < UISCREEN_IMAGES; i++) self->cachedImages[i] = NULL;
    for (i = 0; i < UISCREEN_SELECTBOXES; i++) self->selectBoxes[i] = NULL;
    for (i = 0; i < UISCREEN_IMAGES; i++) self->pieces[i] = NULL;
    return self;
}

static inline void UI_Free(void *p) { if (p) free(p); }

/* 0D7AF0: UIPiece_Delete */
void UIPiece_Delete(UIPiece *self)
{
    if (self->background) {
        UI_Free(self->background->image->name);
        UI_Free(self->background->image);
        UI_Free(self->background);
    }
    UI_Free(self->normal.name);
    UI_Free(self->highlight.name);
    UI_Free(self->name);
    UI_Free(self->commandSelect);
    UI_Free(self->commandHighlight);
    free(self);
}

/* 0D7B90: UIDialog_Delete (the names of the images and the tables are leaked) */
void UIDialog_Delete(UIDialog *self)
{
    int i;
    for (i = 0; i < self->pieceCount; i++) UIPiece_Delete(self->pieces[i]);
    for (i = 0; i < self->backgroundImageCount; i++) {
        UI_Free(self->backgroundImages[i]->image);
        UI_Free(self->backgroundImages[i]);
    }
    for (i = 0; i < self->backgroundTextCount; i++) {
        UIText *text = self->backgroundText[i];
        if (text) {
            UIText_Destroy(text);
            free(text);
        }
    }
    for (i = 0; i < self->cachedImageCount; i++) UI_Free(self->cachedImages[i]);
    for (i = 0; i < UISCREEN_SELECTBOXES; i++) UI_Free(self->selectBoxes[i]);
    UI_Free(self->name);
    UI_Free(self->menuType);
    UI_Free(self->enterSound);
    UI_Free(self->selectSound);
    UI_Free(self->highlightSound);
    UI_Free(self->errorSound);
    UI_Free(self->buySuccessSound);
    UI_Free(self->buyFailureSound);
    UI_Free(self->commandSimulate1);
    UI_Free(self->commandSimulate2);
    UI_Free(self->commandSelect);
    UI_Free(self->commandHighlight);
    for (i = 0; i < UIBUTTONS; i++) UI_Free(self->onButtonUp[i]);
    for (i = 0; i < UIBUTTONS; i++) UI_Free(self->onButtonDown[i]);
    free(self);
}

/* --- cells and rows */

/* 0DBF80: UICell_Construct */
UICell *UICell_Construct(UICell *self)
{
    self->choice = self->defaultChoice = 0;
    self->labels.begin = self->labels.end = self->labels.capacity = NULL;
    self->values.begin = self->values.end = self->values.capacity = NULL;
    UIColor_Set(self->foreground, -1, -1, -1, -1);
    UIColor_Set(self->background, -1, -1, -1, -1);
    self->glow = FALSE;
    memset(self->enabled, TRUE, sizeof(self->enabled));
    return self;
}

static inline void WString_ConstructLocalized(WString *self, const WString *text)
{
    WString copy;
    WString_Init(&copy);
    WString_Copy(&copy, text);
    WString_Init(self);
    WString_Set(self, UI_LocalizeWide(copy));           /* takes over the copy */
}

/* 0DC010: UICell_ConstructLabel (a cell with one text; the original does not use the colours) */
UICell *UICell_ConstructLabel(UICell *self, const WString *label, UIColor foreground, UIColor background, byte localize)
{
    CString value;
    self->choice = self->defaultChoice = 0;
    self->labels.begin = self->labels.end = self->labels.capacity = NULL;
    self->values.begin = self->values.end = self->values.capacity = NULL;
    UIColor_Set(self->foreground, -1, -1, -1, -1);
    UIColor_Set(self->background, -1, -1, -1, -1);
    self->glow = FALSE;
    if (localize) {
        WString text;
        WString_ConstructLocalized(&text, label);
        WStringVector_PushBack(&self->labels, &text);
        WString_Free(&text);
    } else {
        WStringVector_PushBack(&self->labels, label);
    }
    CString_Init(&value);
    StdString_Assign(&value, "", 0);
    CStringVector_PushBack(&self->values, &value);
    CString_Free(&value);
    memset(self->enabled, TRUE, sizeof(self->enabled));
    return self;
}

/* 0DC190: UICell_AddChoice */
void UICell_AddChoice(UICell *self, const WString *label, const CString *value, byte isDefault, byte localize)
{
    if (isDefault) self->defaultChoice = UICell_ChoiceCount(self);
    if (localize) {
        WString text;
        WString_ConstructLocalized(&text, label);
        WStringVector_PushBack(&self->labels, &text);
        WString_Free(&text);
    } else {
        WStringVector_PushBack(&self->labels, label);
    }
    CStringVector_PushBack(&self->values, value);
}

/* 0DC2B0: UIRow_Construct */
UIRow *UIRow_Construct(UIRow *self)
{
    self->command = NULL;
    self->flags = 0;
    self->cells.begin = self->cells.end = self->cells.capacity = NULL;
    self->table = NULL;
    self->highlightImage = NULL;
    return self;
}

/* 0DC2E0: UIRow_AppendCell */
void UIRow_AppendCell(UIRow *self, const UICell *cell)
{
    UICell copy;
    UICell_CopyConstruct(&copy, cell);
    if (g_bUINextCellGlow) copy.glow = TRUE;
    UICellVector_PushBack(&self->cells, &copy);
    g_bUINextCellGlow = FALSE;
    UICell_Destroy(&copy);
}

static inline UICell *UIRow_AddNewCell(UIRow *self, const float *foreground, const WString *label, const float *background, byte localize)
{
    UICell cell;
    UICell_ConstructLabel(&cell, label, *(const UIColor *)foreground, *(const UIColor *)background, localize);
    cell.column = UIRow_CellCount(self);
    UIRow_AppendCell(self, &cell);
    {
        UICell *added = &self->cells.begin[cell.column];
        UICell_Destroy(&cell);
        return added;
    }
}

/* 0DC440: UIRow_AddLabel */
UICell *UIRow_AddLabel(UIRow *self, const float *foreground, const WString *label, const float *background) { return UIRow_AddNewCell(self, foreground, label, background, TRUE); }

/* 0DC540: UIRow_AddText (not translated) */
UICell *UIRow_AddText(UIRow *self, const float *foreground, const WString *text, const float *background) { return UIRow_AddNewCell(self, foreground, text, background, FALSE); }

/* 0DC640: UIRow_SetForeground */
void UIRow_SetForeground(UIRow *self, const float *color)
{
    UICell *cell;
    for (cell = self->cells.begin; cell != self->cells.end; cell++) memcpy(cell->foreground, color, sizeof(cell->foreground));
}

/* 0DC680: UIRow_SetBackground */
void UIRow_SetBackground(UIRow *self, const float *color)
{
    UICell *cell;
    for (cell = self->cells.begin; cell != self->cells.end; cell++) memcpy(cell->background, color, sizeof(cell->background));
}

/* --- tables */

/* 0DC6C0: UITable_Clear */
void UITable_Clear(UITable *self)
{
    UIRowVector_Destroy(&self->rows);
    self->selection = 0;
    self->firstVisible = 0;
}

/* 0DC6E0: UITable_Construct */
UITable *UITable_Construct(UITable *self, const UIRect *frame, const CString *name)
{
    CString_Init(&self->name);
    MStr_AssignSub(&self->name, name, 0, ~0u);
    self->frame = *frame;
    self->inner = *frame;
    UIRow_Construct(&self->header);
    self->rows.begin = self->rows.end = self->rows.capacity = NULL;
    self->columnWidths.begin = self->columnWidths.end = self->columnWidths.capacity = NULL;
    self->columnMargins.begin = self->columnMargins.end = self->columnMargins.capacity = NULL;
    self->columnJustify.begin = self->columnJustify.end = self->columnJustify.capacity = NULL;
    self->selection = 0;
    UIColor_Set(self->highlightFG, 0.3f, 1, 0.3f, 1);
    UIColor_Set(self->disableFG, 0.3f, 0.3f, 0.3f, 1);
    UIColor_Set(self->selectFG, 1, 1, 1, 1);
    UIColor_Set(self->nonSelectFG, 0.69f, 0.66f, 0.21f, 1);
    UIColor_Set(self->selectBG, 0.5f, 0.5f, 0.5f, 0.5f);
    UIColor_Set(self->nonSelectBG, 0, 0, 0, 0);
    UIColor_Set(self->headerFG, 1, 1, 1, 1);
    UIColor_Set(self->headerBG, 1, 0.3f, 0.3f, 0.3f);
    self->firstVisible = 0;
    self->verticalWrap = self->resetRow = FALSE;
    self->rowSpacing = 2;
    self->textScale = 1;
    UIImageBox_Construct(&self->highlightImage, "");
    UIImageBox_Construct(&self->nonHighlightImage, "");
    self->highlightImage.image->name = NULL;
    self->nonHighlightImage.image->name = NULL;
    return self;
}

/* 0DC8F0: UITable_UpdateInner */
void UITable_UpdateInner(UITable *self)
{
    self->inner.left = self->frame.left + 8;
    self->inner.top = self->frame.top + 8;
    self->inner.right = self->frame.right - 8;
    self->inner.bottom = self->frame.bottom - 8;
}

/* 0DC950: UITable_GetVisibleRows (count: how many rows fit; last: the last one that shows) */
void UITable_GetVisibleRows(UITable *self, int fontHeight, float scale, int *last, int *count)
{
    int rowHeight = (int)(fontHeight * scale) + self->rowSpacing;
    int rows;
    *count = (int)(self->inner.bottom - self->inner.top) / rowHeight;
    rows = UITable_RowCount(self);
    *last = *count + self->firstVisible;
    if (*last >= rows) *last = rows - 1;
}

/* 0DC9B0: UITable_AddColumnWidth */
void UITable_AddColumnWidth(UITable *self, float width)
{
    FloatVector *v = &self->columnWidths;
    if (v->begin && v->end < v->capacity) *v->end++ = width;
    else PtrVector_InsertN(v, v->end, 1, &width);
}

/* 0DCA10: UITable_AddColumnMargin */
void UITable_AddColumnMargin(UITable *self, float margin)
{
    FloatVector *v = &self->columnMargins;
    if (v->begin && v->end < v->capacity) *v->end++ = margin;
    else PtrVector_InsertN(v, v->end, 1, &margin);
}

/* 0DCA70: UITable_AddColumnJustify */
void UITable_AddColumnJustify(UITable *self, int justify)
{
    IntVector *v = &self->columnJustify;
    if (v->begin && v->end < v->capacity) *v->end++ = justify;
    else PtrVector_InsertN(v, v->end, 1, &justify);
}

/* 0DCAD0: UITable_NextChoice */
void UITable_NextChoice(UITable *self, int row)
{
    UIRow *r = &self->rows.begin[row];
    int i, cells = UIRow_CellCount(r);
    for (i = 0; i < cells; i++) {
        UICell *cell = &r->cells.begin[i];
        int choices = UICell_ChoiceCount(cell);
        if (choices <= 1) continue;
        do {
            if (++cell->choice > choices - 1) cell->choice = 0;
        } while (!cell->enabled[cell->choice]);
    }
}

/* 0DCB60: UITable_PreviousChoice */
void UITable_PreviousChoice(UITable *self, int row)
{
    UIRow *r = &self->rows.begin[row];
    int i, cells = UIRow_CellCount(r);
    for (i = 0; i < cells; i++) {
        UICell *cell = &r->cells.begin[i];
        int choices = UICell_ChoiceCount(cell);
        if (choices <= 1) continue;
        do {
            if (--cell->choice < 0) cell->choice = choices - 1;
        } while (!cell->enabled[cell->choice]);
    }
}

/* 0DCBE0: UITable_ResetChoices */
void UITable_ResetChoices(UITable *self)
{
    UIRow *row;
    UICell *cell;
    for (row = self->rows.begin; row != self->rows.end; row++)
        for (cell = row->cells.begin; cell != row->cells.end; cell++) cell->choice = cell->defaultChoice;
}

/* 0DCC20: UITable_RunCommands (the values of all chosen labels are commands: the settings of a menu) */
void UITable_RunCommands(UITable *self)
{
    UIRow *row;
    UICell *cell;
    for (row = self->rows.begin; row != self->rows.end; row++)
        for (cell = row->cells.begin; cell != row->cells.end; cell++) {
            char message[1024];
            CString label;
            const CString *value = &cell->values.begin[cell->choice];
            WString_ToString(&label, &cell->labels.begin[cell->choice]);
            sprintf(message, "Executing: VALUE(%s), COMMAND(%s)\n", CString_Text(&label), CString_Text(value));     /* not shown */
            ClientUI_Command(CString_Text(value));
            CString_Free(&label);
        }
}

/* 0DCD40: UITable_CollectValues (the values of a column with a space behind each; of the rows that can be picked, or of all) */
char *UITable_CollectValues(UITable *self, int column, byte all)
{
    CString values;
    unsigned i;
    CString_Init(&values);
    for (i = 0; self->rows.begin && i < (unsigned)(self->rows.end - self->rows.begin); i++) {
        const UICell *cell;
        if (!all && (self->rows.begin[i].flags & UIROW_DISABLED)) continue;
        cell = &self->rows.begin[i].cells.begin[column];
        MStr_AppendSub(&values, &cell->values.begin[cell->choice], 0, ~0u);
        MStr_AppendPtr(&values, " ", 1);
    }
    if (g_pszUIValues) free(g_pszUIValues);
    g_pszUIValues = UI_CopyString(CString_Text(&values));
    if (values.reserve >= 16 && values.pointer) free(values.pointer);
    return g_pszUIValues;
}
