/* xboxui_drawscreen_c2.c - draws the open screen and lets the stick move through it, once in each frame */
#include "xboxui_frame_c2.h"
#include "../engine/d3d_types_c2.h"
GLOBAL(int, g_x37CA8C);                         /* 37CA8C: milliseconds until the match can be restarted (again) */
double sin(double); double cos(double); double atan2(double, double); double floor(double);
enum { GL_LINES = 1, GL_QUADS = 7, GL_ONE = 1, GL_FRONT_AND_BACK = 0x408, GL_BLEND = 0xBE2, GL_TEXTURE_2D = 0xDE1, GL_LINE = 0x1B01, GL_FILL = 0x1B02,
    GL_TEXTURE_ENV = 0x2300, GL_TEXTURE_ENV_MODE = 0x2200, GL_MODULATE = 0x2100, GL_SRC_ALPHA = 0x302, GL_ONE_MINUS_SRC_ALPHA = 0x303 };
typedef void (STDCALL *GLint1)(int); typedef void (STDCALL *GLint2)(int, int); typedef void (STDCALL *GLvoid0)(void);
typedef void (STDCALL *GLfloat2)(float, float); typedef void (STDCALL *GLfloat3)(float, float, float); typedef void (STDCALL *GLfloat4)(float, float, float, float);
typedef void (STDCALL *GLtexenv)(int, int, float);
GLOBAL(GLint1, qglEnable); GLOBAL(GLint1, qglDisable); GLOBAL(GLint2, qglBlendFunc); GLOBAL(GLint2, qglBindTexture); GLOBAL(GLfloat4, qglColor4f);
GLOBAL(GLfloat3, qglColor3f); GLOBAL(GLint2, qglPolygonMode); GLOBAL(GLtexenv, qglTexEnvf); GLOBAL(GLint1, qglBegin); GLOBAL(GLvoid0, qglEnd); GLOBAL(GLfloat2, qglVertex2f);
void Draw_TexturedQuad(float left, float top, float right, float bottom, float s0, float t0, float s1, float t1);

GLOBAL(float, g_UIPieRect[2][2]);               /* 3853F0: two corners */
GLOBAL(cvar_t, xbui_threshold);                 /* 37A910: the dead zone of the stick */
GLOBAL(cvar_t, cl_aimrate);                     /* 380938 */
GLOBAL(UIImageBox, s_UIRowImage);               /* 5D350C: static in UITable_DrawRow */
GLOBAL(int, s_iUIRowImageInit);                 /* 5D3520 */
GLOBAL(int, s_iUIPickTime);                     /* 5BD99C: milliseconds that the stick points at the same piece */
GLOBAL(int, s_iUILastPiece);                    /* 37AA94 */
GLOBAL(UIDialog *, s_pUILastScreen);            /* 5523DC */
GLOBAL(int, s_iUILastMoney);                    /* 552350 */
GLOBAL(int, s_iUIPauseMismatch);                /* 5BD998: frames */
GLOBAL(byte, g_bIntermission);                  /* 5523F9 */
GLOBAL(int, cls_state);                         /* 7812E0 */
void ShowFinalScoreBoard(void);
void UI_RunDelayedCommand(void);
void UI_DrawPassCode(void);
void UIDialog_DrawEditBox(UIDialog *dialog);
void UIDialog_DrawKeyboard(UIDialog *dialog);
void UIDialog_KeyboardInput(UIDialog *dialog);
void UIDialog_ProfileListInput(UIDialog *dialog);
WString *WString_AssignSub(WString *self, const WString *from, unsigned position, unsigned count);
enum { ca_active = 5 };
static const float s_UIGrey[4] = { 0.5f, 0.5f, 0.5f, 1.0f };

/* --- the pie, for debugging */
/* 0CB840: UI_GetPieRect */
void UI_GetPieRect(float *left, float *top, float *right, float *bottom)
{
    float from[2], to[2];
    UI_ScaleToScreen(from, g_UIPieRect[0]);
    UI_ScaleToScreen(to, g_UIPieRect[1]);
    *left = from[0];
    *top = from[1];
    *right = to[0];
    *bottom = to[1];
}

/* 0CB8B0: UI_NormalizeAngle */
void UI_NormalizeAngle(float *angle)
{
    xreal a;
    if (*angle >= g_flTwoPi) {
        a = *angle;
        do a -= g_flTwoPi; while (a >= g_flTwoPi);
        *angle = a;
    }
    if (*angle < 0) {
        a = *angle;
        do a += g_flTwoPi; while (a < 0);
        *angle = a;
    }
}

/* the corners of one step of a slice: at the dead zone (inner) and at the rim, for both angles */
typedef struct { float inner[2][2], outer[2][2]; } UIPieStep;
static void UIPieStep_Init(UIPieStep *step, const float *center, const float *size, xreal angle, float stepAngle)
{
    int i, k;
    for (i = 0; i < 2; i++) {
        float direction[2] = { cos(angle), -sin(angle) };
        for (k = 0; k < 2; k++) {
            float radius = direction[k] * size[k];
            radius = radius * 0.5f;
            step->outer[i][k] = radius + center[k];
            radius = radius * g_UIStick.deadZone;
            step->inner[i][k] = radius + center[k];
        }
        angle += stepAngle;
    }
}
static void UI_SetPieColor(byte picked, float alpha)
{
    if (picked) qglColor4f(1, 1, 1, alpha);
    else if (g_UIPie.mayPick) qglColor4f(0, 1, 0, alpha);
    else qglColor4f(1, 0, 0, alpha);
}

/* 0CB910: UI_DrawPieSlice */
void UI_DrawPieSlice(const float *size, const float *center, int index, byte picked)
{
    enum { CIRCLE_STEPS = 32 };
    float first = index * (xreal)g_UIPie.sliceAngle + g_UIPie.firstAngle, stepAngle;
    int steps = 1.0f / (xreal)g_flTwoPi * g_UIPie.sliceAngle * CIRCLE_STEPS, i;
    UIPieStep step;
    stepAngle = (xreal)g_UIPie.sliceAngle / steps;
    UI_SetPieColor(picked, 0.8f);
    qglPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    qglBegin(GL_LINES);
    for (i = 0; i < steps; i++) {
        UIPieStep_Init(&step, center, size, i * (xreal)stepAngle + first, stepAngle);
        qglVertex2f(step.inner[0][0], step.inner[0][1]);
        qglVertex2f(step.inner[1][0], step.inner[1][1]);
        qglVertex2f(step.outer[1][0], step.outer[1][1]);
        qglVertex2f(step.outer[0][0], step.outer[0][1]);
        if (i == 0) {
            qglVertex2f(step.inner[0][0], step.inner[0][1]);
            qglVertex2f(step.outer[0][0], step.outer[0][1]);
        }
    }
    qglEnd();
    UI_SetPieColor(picked, 0.1f);
    qglPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    qglBegin(GL_QUADS);
    for (i = 0; i < steps; i++) {
        UIPieStep_Init(&step, center, size, i * (xreal)stepAngle + first, stepAngle);
        qglVertex2f(step.inner[0][0], step.inner[0][1]);
        qglVertex2f(step.inner[1][0], step.inner[1][1]);
        qglVertex2f(step.outer[1][0], step.outer[1][1]);
        qglVertex2f(step.outer[0][0], step.outer[0][1]);
    }
    qglEnd();
}

/* 0CC0A0: UIDialog_DrawPie */
void UIDialog_DrawPie(UIDialog *self)
{
    float left = 0, top = 0, right = 0, bottom = 0, center[2], size[2];
    int i;
    if (!g_bUIDebug) return;
    UI_GetPieRect(&left, &top, &right, &bottom);
    center[0] = (float)(right + left) * 0.5f;
    center[1] = (float)(bottom + top) * 0.5f;
    size[0] = right - left;
    size[1] = bottom - top;
    for (i = 0; i < self->pieceCount; i++) UI_DrawPieSlice(size, center, i, i == g_iUIPickedPiece);
}

/* --- images and texts */
/* 0CC1C0: UI_DrawImage */
void UI_DrawImage(UIImage *image, const float *color, const float *topLeft, const float *bottomRight)
{
    float from[2], to[2];
    if (image->texture == -1) return;
    UI_ScaleToScreen(from, topLeft);
    UI_ScaleToScreen(to, bottomRight);
    qglEnable(GL_TEXTURE_2D);
    qglEnable(GL_BLEND);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglBindTexture(GL_TEXTURE_2D, image->texture);
    qglColor4f(color[0], color[1], color[2], color[3]);
    Draw_TexturedQuad(from[0], from[1], to[0], to[1], 0, 0, 1, 1);
}

/* 0CC260: UI_CanBuy */
GLOBAL(int, gHUD_m_iArmor); GLOBAL(int, gHUD_m_iHelmet);                /* 5636F4, 5636FC: 1 = with helmet */
GLOBAL(byte, gHUD_m_bHasDefuser); GLOBAL(byte, gHUD_m_bMapHasBomb);     /* 563F94, 563F95 */
byte HUD_HasGun(int iId);
byte HUD_HasAmmoInSlot(int iSlot, int iSlotPos, int iCount);
int HUD_GetWeaponInSlot(int iSlot);
int HUD_NeedsAmmo(int iSlot);
enum { WEAPON_HEGRENADE = 4, WEAPON_SMOKEGRENADE = 9, WEAPON_FLASHBANG = 25, BUY_99991 = 99991, BUY_KEVLAR = 99993, BUY_KEVLAR_HELMET, BUY_DEFUSER, BUY_NIGHTVISION };
byte UI_CanBuy(const UIBuyItem *item)
{
    int team = g_iTrainingTeam == 1 ? 2 : g_iTrainingTeam == 2 ? 1 : 0;     /* bits of item->teams */
    if (g_iLocalMoney < item->price || !(item->teams & team)) return FALSE;
    switch (item->id) {
    case BUY_99991: case BUY_NIGHTVISION: return FALSE;
    case BUY_KEVLAR: return gHUD_m_iArmor < 100;
    case BUY_KEVLAR_HELMET: return gHUD_m_iHelmet != 1;          /* sic: also with a damaged vest */
    case BUY_DEFUSER: return gHUD_m_bMapHasBomb && !gHUD_m_bHasDefuser;
    case WEAPON_HEGRENADE: return !HUD_HasAmmoInSlot(4, 1, 1);
    case WEAPON_FLASHBANG: return !HUD_HasAmmoInSlot(4, 2, 2);
    case WEAPON_SMOKEGRENADE: return !HUD_HasAmmoInSlot(4, 3, 1);
    }
    return (item->isPrimary != 1 && item->isPrimary != 2) || !HUD_HasGun(item->id);
}

/* 0CC350: UI_CanBuyAmmo - enough money for a clip, and room for it */
byte UI_CanBuyAmmo(int slot)
{
    int price;
    if (slot < 1 || slot > 2) return FALSE;
    switch (HUD_GetWeaponInSlot(slot)) {
    case 1: case 2: case 11: case 30: price = 50; break;
    case 3: case 24: case 28: price = 80; break;
    case 5: case 21: price = 65; break;
    case 7: case 12: case 16: price = 25; break;
    case 8: case 13: case 14: case 15: case 20: case 22: case 27: price = 60; break;
    case 10: case 17: case 19: case 23: price = 20; break;
    case 18: price = 125; break;
    case 26: price = 40; break;
    default: return FALSE;
    }
    return g_iLocalMoney >= price && HUD_NeedsAmmo(slot) != 0;
}

/* 0CC440: UIPiece_IsGreyedOut */
int isspace(int c);
byte UIPiece_IsGreyedOut(const UIPiece *piece)
{
    const char *name;
    const UIBuyItem *item;
    if (!piece) return FALSE;
    if (piece->disabled) return TRUE;
    if (!piece->commandSelect || strnicmp(piece->commandSelect, "buy ", 4)) return FALSE;
    for (name = piece->commandSelect + 3; isspace(*(const signed char *)name); name++) ;
    item = UI_FindBuyItem(name);
    if (item) return !UI_CanBuy(item);
    UI_FatalError("XBoxUIClient_IsPieceGreyedOut: piece \"%s\" had malformed buy command: \"%s\" (no such item \"%s\")\n", piece->name, piece->commandSelect, name);
    return FALSE;
}

/* 0CC4D0: UIDialog_DrawPiece */
void UIDialog_DrawPiece(UIDialog *self, int index, byte picked)
{
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    UIPiece *piece = self->pieces[index];
    float bottomRight[2];
    const float *color;
    if (!piece) return;
    color = UIPiece_IsGreyedOut(piece) ? s_UIGrey : white;
    bottomRight[0] = piece->image.right + piece->image.left;
    bottomRight[1] = piece->image.bottom + piece->image.top;
    UI_DrawImage(picked ? &piece->highlight : &piece->normal, color, &piece->image.left, bottomRight);
}

/* 0CC580: UIDialog_DrawPieces */
void UIDialog_DrawPieces(UIDialog *self)
{
    int i;
    for (i = 0; i < self->pieceCount; i++) UIDialog_DrawPiece(self, i, i == g_iUIPickedPiece);
}

/* 0CC5D0: UIText_Draw */
void UIText_Draw(UIText *self)
{
    float width = self->rect.right - self->rect.left, x = self->rect.left;
    UIColor color = *(UIColor *)self->color;
    if (self->align & UIALIGN_CENTER) x = width * 0.5 + x;
    UI_DrawText(&self->text, g_pUIFont, x, self->rect.top, color, self->scale, self->scale, self->align, width);
}

/* 0CC690: UIDialog_DrawHighlightTexts - of the picked piece; piece -1: those that explain the screen */
void UIDialog_DrawHighlightTexts(UIDialog *self, int piece)
{
    int i;
    if (piece == -1) for (i = 0; i < self->highlightTextCount; i++) UIText_Draw(self->highlightText[i]);
    else for (i = 0; i < self->pieces[piece]->highlightTextCount; i++) UIText_Draw(self->pieces[piece]->highlightText[i]);
}

/* 0CC700: UIDialog_DrawAimRate - a blue bar in the old main menu */
void UIDialog_DrawAimRate(UIDialog *self)
{
    static const float blue[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
    float topLeft[2], bottomRight[2] = { 452, 286 };
    xreal rate;
    if (!self->cachedImages[0]) return;
    rate = (cl_aimrate.value - 0.5f) * (xreal)0.6666667f;
    topLeft[0] = 428;
    topLeft[1] = rate * 186.0f + (1.0f - rate) * 286.0f;
    UI_DrawImage(self->cachedImages[0], blue, topLeft, bottomRight);
}

/* 0CC790: UIDialog_DrawBackgroundImage */
void UIDialog_DrawBackgroundImage(UIDialog *self, int index)
{
    UIImageBox *box = self->backgroundImages[index];
    UI_DrawImage(box->image, box->image->color, &box->rect.left, &box->rect.right);
}

/* 0CC7E0: UIDialog_DrawBackgroundImageGrey */
void UIDialog_DrawBackgroundImageGrey(UIDialog *self, int index)
{
    UIImageBox *box = self->backgroundImages[index];
    UI_DrawImage(box->image, s_UIGrey, &box->rect.left, &box->rect.right);
}

/* 0CC850: UIDialog_DrawBackgroundImages - the first four of the buy menu are its triggers: primary and secondary ammo, up and then pressed */
void UIDialog_DrawBackgroundImages(UIDialog *self)
{
    int i;
    byte primary, secondary;
    if (!FStrEq(self->menuType, "buymenu")) {
        for (i = 0; i < self->backgroundImageCount; i++) UIDialog_DrawBackgroundImage(self, i);
        return;
    }
    primary = UI_CanBuyAmmo(1);
    secondary = UI_CanBuyAmmo(2);
    for (i = 0; i < self->backgroundImageCount; i++) {
        if ((g_bUIPrimaryAmmoDown && i == 0) || (g_bUISecondaryAmmoDown && i == 1) || (!g_bUIPrimaryAmmoDown && i == 2) || (!g_bUISecondaryAmmoDown && i == 3)) continue;
        if ((!primary && i == 0) || (!secondary && i == 1)) UIDialog_DrawBackgroundImageGrey(self, i);
        else UIDialog_DrawBackgroundImage(self, i);
    }
}

/* 0CC980: UIDialog_DrawBackgroundTexts */
void UIDialog_DrawBackgroundTexts(UIDialog *self)
{
    int i;
    for (i = 0; i < self->backgroundTextCount; i++) UIText_Draw(self->backgroundText[i]);
}

/* 0CC9B0: UI_IsDialogOpen */
int UI_IsDialogOpen(const char *name)
{
    UIDialog *screen;
    for (screen = g_pActiveScreen; screen; screen = screen->below)
        if (!stricmp(screen->name, name)) return TRUE;
    return FALSE;
}

/* 0CC9F0: UIDialog_Draw */
void UIDialog_Draw(UIDialog *self)
{
    if (!self) return;
    UIDialog_DrawBackgroundImages(self);
    if (g_iUIPickedPiece != -1 && self->pieces[g_iUIPickedPiece]->background) {
        UIImageBox *box = self->pieces[g_iUIPickedPiece]->background;
        UI_DrawImage(box->image, box->image->color, &box->rect.left, &box->rect.right);
    }
    UIDialog_DrawPieces(self);
    if (UIDialog_IsType(self, "mainmenu")) UIDialog_DrawAimRate(self);
    UIDialog_DrawBackgroundTexts(self);
    UIDialog_DrawHighlightTexts(self, g_iUIPickedPiece);
    UIDialog_DrawPie(self);
}

/* --- tables */
/* 0CCA80: UITable_DrawCell */
void UITable_DrawCell(UITable *self, UICell *cell, const UIRow *row, const UIRect *rect, byte selected)
{
    WString label;
    float width = rect->right - rect->left, x = rect->left;
    unsigned columns = self->columnJustify.begin ? self->columnJustify.end - self->columnJustify.begin : 0;
    int align = UIALIGN_LEFT;
    const float *color;
    if (cell->choice < 0) cell->choice = 0;
    if (cell->choice > UICell_ChoiceCount(cell)) cell->choice = 0;      /* sic: one too many is possible */
    WString_Init(&label);
    WString_AssignSub(&label, &cell->labels.begin[cell->choice], 0, ~0u);
    if ((unsigned)cell->column < columns) align = self->columnJustify.begin[cell->column];
    if (align & UIALIGN_CENTER) x = width * 0.5f + x;
    if (cell->glow) align |= 16;
    color = self->nonSelectFG;
    if (cell->foreground[3] != -1) color = row->flags & UIROW_DISABLED ? self->disableFG : cell->foreground;
    else {
        if (selected) color = self->selectFG;
        if (row->flags & UIROW_HIDDEN) color = self->highlightFG;
        else if (row->flags & UIROW_DISABLED) color = self->disableFG;
        else if (row->flags & UIROW_HEADER) color = self->headerFG;
    }
    UI_DrawText(&label, g_pUIFont, x, rect->top, *(const UIColor *)color, self->textScale, self->textScale, align, width);
    WString_Free(&label);
}

/* 0CCD20: UITable_DrawRow */
void UITable_DrawRow(UIDialog *dialog, UITable *self, UIRow *row, float x, float y, byte selected)
{
    int count = UIRow_CellCount(row), i;
    float used = 0, width = self->inner.right - self->inner.left;
    const UIImageBox *image;
    if (count != (self->columnWidths.begin ? self->columnWidths.end - self->columnWidths.begin : 0)) return;
    if (!(s_iUIRowImageInit & 1)) {
        s_iUIRowImageInit |= 1;
        UIImageBox_Construct(&s_UIRowImage, "");
    }
    image = selected ? &self->highlightImage : &self->nonHighlightImage;
    if (image->image->name) {
        s_UIRowImage = *image;
        s_UIRowImage.rect.left = x + self->highlightImage.rect.left;    /* sic: also for the others */
        s_UIRowImage.rect.top = y + self->highlightImage.rect.top;
        s_UIRowImage.rect.right = s_UIRowImage.rect.left + image->rect.right;
        s_UIRowImage.rect.bottom = s_UIRowImage.rect.top + image->rect.bottom;
        s_UIRowImage.image->texture = UI_LoadTexture(s_UIRowImage.image->name);
        UI_DrawImage(s_UIRowImage.image, s_UIRowImage.image->color, &s_UIRowImage.rect.left, &s_UIRowImage.rect.right);
    }
    for (i = 0; i < count; i++) {
        UIRect rect;
        float part = self->columnWidths.begin[i];
        xreal left, margin = 0;
        if (part > 1.0f - (xreal)used) part = 1.0f - (xreal)used;
        if (self->columnMargins.begin && i < self->columnMargins.end - self->columnMargins.begin) margin = self->columnMargins.begin[i];
        left = (xreal)width * used + margin + x;
        rect.left = left;
        rect.top = y;
        rect.right = (xreal)part * width - (margin + margin) + left;
        rect.bottom = g_iUIFontHeight + (xreal)y;
        UITable_DrawCell(self, &row->cells.begin[i], row, &rect, selected);
        used = part + used;
    }
}

/* 0CD030: UITable_Draw - and the table of the selected row */
void UITable_Draw(UIDialog *dialog, UITable *self, byte active)
{
    int rowHeight, last, i;
    float headerHeight;
    if (!active) self->selection = 0;
    rowHeight = (int)(g_iUIFontHeight * (xreal)self->textScale) + self->rowSpacing;
    last = self->firstVisible + (int)((xreal)self->inner.bottom - self->inner.top) / rowHeight;
    if (last >= UITable_RowCount(self)) last = UITable_RowCount(self) - 1;
    if ((unsigned)self->selection < (unsigned)UITable_RowCount(self) && self->rows.begin[self->selection].table) {
        UITable *inner = self->rows.begin[self->selection].table;
        UITable_DrawRow(dialog, inner, &inner->header, inner->inner.left, inner->inner.top, FALSE);
        UITable_Draw(dialog, self->rows.begin[self->selection].table, FALSE);
    }
    headerHeight = UIRow_CellCount(&self->header) ? rowHeight : 0;
    for (i = self->firstVisible; i <= last; i++)
        UITable_DrawRow(dialog, self, &self->rows.begin[i], self->inner.left, (i - self->firstVisible) * rowHeight + ((xreal)headerHeight + self->inner.top),
            active && i == self->selection);
    if ((unsigned)self->selection < (unsigned)UITable_RowCount(self) && self->rows.begin[self->selection].highlightImage) {
        UIImageBox *box = self->rows.begin[self->selection].highlightImage;
        UI_DrawImage(box->image, g_UIWhite, &box->rect.left, &box->rect.right);
    }
}

static int UITable_IsSelectionDisabled(const UITable *self)
{
    return (unsigned)self->selection < (unsigned)UITable_RowCount(self) && self->rows.begin[self->selection].flags & UIROW_DISABLED;
}

/* 0CD230: UIDialog_DrawTables */
void UIDialog_DrawTables(UIDialog *self)
{
    UITable *table;
    if (!self) return;
    table = self->passiveTable;
    if (table) {
        UITable_DrawRow(self, table, &table->header, table->inner.left, table->inner.top, FALSE);
        UITable_Draw(self, table, FALSE);
    }
    table = self->table;
    if (!table) return;
    if (UITable_IsSelectionDisabled(table)) {
        UITable_MoveSelection(1);
        if (UITable_IsSelectionDisabled(table)) UITable_MoveSelection(-1);
    }
    UITable_DrawRow(self, table, &table->header, table->inner.left, table->inner.top, FALSE);
    UITable_Draw(self, table, TRUE);
}

/* 0CD310: UI_DrawFrame - a filled box */
void UI_DrawFrame(const float *color, float left, float top, float right, float bottom)
{
    qglColor4f(color[0], color[1], color[2], color[3]);
    qglBegin(GL_QUADS);
    qglVertex2f(left, top);
    qglVertex2f(right, top);
    qglVertex2f(right, bottom);
    qglVertex2f(left, bottom);
    qglEnd();
}

/* --- once in each frame */
/* 0CD370: UI_DrawActiveScreen */
void UI_DrawActiveScreen(void)
{
    if (!g_pActiveScreen) return;
    qglDisable(GL_TEXTURE_2D);
    qglEnable(GL_BLEND);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    UIDialog_Draw(g_pActiveScreen);
    UIDialog_DrawTables(g_pActiveScreen);
    if (g_pActiveScreen && g_pActiveScreen->cachedImageCount > 0 && g_pActiveScreen->cachedImages[0] && g_iUIPassCodeLength >= 1 && g_iUIPassCodeLength <= 5) UI_DrawPassCode();
    UIDialog_DrawEditBox(g_pActiveScreen);
    UIDialog_DrawKeyboard(g_pActiveScreen);
    UIDialog_DrawProfileList(g_pActiveScreen);
    UIDialog_DrawStatusBox(g_pActiveScreen);
    qglColor3f(1, 1, 1);
    qglEnable(GL_TEXTURE_2D);
    qglDisable(GL_BLEND);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE);
}

/* 0CD470: UI_MoveStick - which piece does the stick point at? */
void UI_MoveStick(void)
{
    enum { REPEAT_AFTER = 500, REPEAT_AGAIN = 300 };
    if (!g_pActiveScreen) {
        g_UIPie.active = FALSE;
        g_UIPie.mayPick = g_UIPie.mayPickNone = FALSE;
        g_iUIPickedPiece = -1;
        return;
    }
    if (!g_pActiveScreen->pieceCount) g_iUIPickedPiece = -1;
    g_UIPie.active = TRUE;
    g_UIPie.count = g_pActiveScreen->pieceCount;
    {
        xreal slice = g_flTwoPi / (xreal)g_UIPie.count;
        g_UIPie.sliceAngle = slice;
        g_UIPie.firstAngle = g_pActiveScreen->pieceOffset - slice * 0.5f;
    }
    g_UIStick.angle = atan2(g_UILeftStick[1], g_UILeftStick[0]);
    g_UIStick.length = __builtin_sqrtl((xreal)g_UILeftStick[0] * g_UILeftStick[0] + (xreal)g_UILeftStick[1] * g_UILeftStick[1]);
    UI_NormalizeAngle(&g_UIStick.angle);
    s_iUIPickTime += g_bUITimeRuns ? g_iUIFrameTime : 0;
    if (!g_pActiveScreen->table) s_iUIPickTime = 0;
    s_iUILastPiece = g_iUIPickedPiece;
    if ((xreal)g_UIStick.length * g_UIStick.length <= (xreal)g_UIStick.deadZone * g_UIStick.deadZone) {
        g_iUIPickedPiece = -1;
        g_UIPie.mayPick = TRUE;
        s_iUIPickTime = 0;
        if (!(g_iUIButtons & 1 << UIBUTTON_A) && !(g_iUIButtons & 1 << UIBUTTON_START)) g_UIPie.mayPickNone = TRUE;
    } else if (!g_UIPie.count) g_iUIPickedPiece = -1;
    else {
        float angle = g_UIStick.angle - (xreal)g_UIPie.firstAngle;
        UI_NormalizeAngle(&angle);
        g_iUIPickedPiece = floor(angle / (xreal)g_UIPie.sliceAngle);
    }
    if (g_iUIPickedPiece != -1) {
        if (g_pActiveScreen != s_pUILastScreen || g_iUIPickedPiece != s_iUILastPiece) UI_HighlightPiece();
        else if (s_iUIPickTime > REPEAT_AFTER) {
            UI_HighlightPiece();
            s_iUIPickTime = REPEAT_AGAIN;
        }
    }
    if (g_pActiveScreen->keyboard) UIDialog_KeyboardInput(g_pActiveScreen);
    if (g_pActiveScreen->profileList) UIDialog_ProfileListInput(g_pActiveScreen);
    s_pUILastScreen = g_pActiveScreen;
}

/* 0CD680: UI_CheckSelect - A, or Start if the screen has no other use for it */
void UI_CheckSelect(void)
{
    int isA = g_iUIButtons & 1 << UIBUTTON_A, isStart = g_iUIButtons & 1 << UIBUTTON_START;
    if (!g_bUIButtonUpArmed) return;
    if (!isA && !isStart) g_UIPie.mayPick = TRUE;
    if (g_pActiveScreen->onButtonDown[UIBUTTON_START]) isStart = FALSE;
    if (!isA && !isStart) return;
    if (g_iUIPickedPiece == -1) {
        if (g_UIPie.mayPickNone) UI_CommandOfNoPiece();
    } else if (g_UIPie.mayPick) UI_CommandOfPiece();
}

/* 0CD7D0: UI_RunFrame */
void UI_RunFrame(void)
{
    char text[1024];
    UI_UpdateClock();
    g_x37CA8C -= g_bUITimeRuns ? g_iUIFrameTime : 0;
    if (g_x37CA8C < 0) g_x37CA8C = 0;
    if (g_x55234C && !g_pActiveScreen && g_bInBuyZone) UI_OpenBuyMenu();
    if (g_szDelayedMenu[0] && CStopwatch_GetSeconds(&g_DelayedMenuTime) > 4.5) {
        ClientUI_Command(g_szDelayedMenu);
        g_szDelayedMenu[0] = 0;
    }
    if (g_bIntermission && !g_pActiveScreen) {
        if (cls_state != ca_active) return;
        ShowFinalScoreBoard();
        g_bIntermission = FALSE;
        g_bXboxUILauncher = TRUE;
    }
    if (!g_pActiveScreen) return;
    UI_RunDelayedCommand();
    g_UIStick.deadZone = xbui_threshold.value;
    UI_CheckSelect();
    UI_MoveStick();
    UI_DrawActiveScreen();
    if (g_iLocalMoney < s_iUILastMoney && g_pActiveScreen) S_Play2D(g_pActiveScreen->buySuccessSound, 0);
    s_iUILastMoney = g_iLocalMoney;
    if ((g_bUIPausedGame != 0) == g_GamePaused) s_iUIPauseMismatch = 0;
    else if (++s_iUIPauseMismatch == 3) {       /* the pause got lost: once more */
        Cbuf_AddText("pause\n");
        s_iUIPauseMismatch = 0;
    }
    if (g_pActiveScreen->commandSimulate1) {
        sprintf(text, "%s\n", g_pActiveScreen->commandSimulate1 + 1);
        Cmd_ExecuteString(1, text);
    }
    if (g_pActiveScreen && g_pActiveScreen->commandSimulate2) {
        sprintf(text, "%s\n", g_pActiveScreen->commandSimulate2 + 1);
        Cmd_ExecuteString(1, text);
    }
}
