/* live_skin_c2.c - the drawing plug-in for the ready-made screens of Xbox Live: see live_skin_c2.h */
#include "live_skin_c2.h"

/* --- drawing: four corners written straight into the push buffer of the GPU */

enum { D3DFVF_XYZRHW_ = 4, D3DFVF_DIFFUSE_ = 0x40, D3DFVF_TEX1_ = 0x100, D3DPT_TRIANGLEFAN_ = 7, D3DPT_QUADLIST_ = 8, D3DVSDE_DIFFUSE_ = 3 };
enum { NV097_SET_BEGIN_END = 0x417FC, NV097_SET_TEXCOORD0_2F = 0x818C8, NV097_SET_VERTEX4F = 0x101518 };      /* with the number of words that follow */
enum { D3DTSS_COLORKEYOP_ = 9, D3DTSS_COLORSIGN_, D3DTSS_ALPHAKILL_, D3DTSS_TEXTURETRANSFORMFLAGS_ = 21 };
enum { D3DFLAG_IN_BEGIN = 0x800, D3DTOP_SELECTARG1_ = 2, D3DTOP_SELECTARG2_ = 3, D3DTOP_MODULATE_ = 4, D3DTA_DIFFUSE_ = 0 };
void D3D_LazySetState(void);
void D3DDevice_SetVertexDataColor(int vertexRegister, unsigned color);
void D3DDevice_End(void);
/* the brightness of the picture outside the menus: a pixel shader that looks all colours up in a table */
GLOBAL(void *, g_pGammaShader);              /* 552050 */
GLOBAL(D3DResource *, g_pGammaTable);        /* 552054 */
GLOBAL(byte, g_bGammaShader);                /* 552058 */
GLOBAL(byte, g_bFrontEnd);                   /* 5619C8 */

static inline DWORD *PushBuffer_Reserve(void)
{
    DWORD *put = D3D__pDevice->m_pPut;
    if (put >= D3D__pDevice->m_pThreshold) put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    return put;
}

static inline void D3DDevice_Begin_(int primitive)
{
    DWORD *put;
    D3D_LazySetState();
    put = PushBuffer_Reserve();
    put[0] = NV097_SET_BEGIN_END;
    put[1] = primitive;
    D3D__pDevice->m_pPut = put + 2;
    D3D__pDevice->m_Flags |= D3DFLAG_IN_BEGIN;
}

static inline void D3DDevice_TexCoord(float u, float v)
{
    DWORD *put = PushBuffer_Reserve();
    put[0] = NV097_SET_TEXCOORD0_2F;
    ((float *)put)[1] = u;
    ((float *)put)[2] = v;
    D3D__pDevice->m_pPut = put + 3;
}

static inline void D3DDevice_Vertex(float x, float y, float z, float rhw)
{
    DWORD *put = PushBuffer_Reserve();
    put[0] = NV097_SET_VERTEX4F;
    ((float *)put)[1] = x;
    ((float *)put)[2] = y;
    ((float *)put)[3] = z;
    ((float *)put)[4] = rhw;
    D3D__pDevice->m_pPut = put + 5;
}

/* stages 1 and 2 hold the table */
static inline void SetGammaTextures(void)
{
    int stage;
    for (stage = 1; stage <= 2; stage++) {
        DWORD *state = D3D__TextureState[stage];
        state[D3DTSS_ADDRESSU] = state[D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
        state[D3DTSS_MAGFILTER] = state[D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
        state[D3DTSS_MIPFILTER] = 0;
    }
    D3D__DirtyFlags |= 6;
    D3DDevice_SetTexture(1, g_pGammaTable);
    D3DDevice_SetTexture(2, g_pGammaTable);
}

static inline void SetStage0Operation(int operation)
{
    D3D__TextureState[0][D3DTSS_COLOROP] = D3D__TextureState[0][D3DTSS_ALPHAOP] = operation;
    D3D__DirtyFlags |= DIRTY_COMBINERS;
}

/* 0DFCB0: LiveSkin_DrawPicture */
void LiveSkin_DrawPicture(D3DResource *texture, float x, float y, float width, float height)
{
    /* textures whose size is no power of two are addressed in texels */
    int linear = ((const DWORD *)texture)[4] != 0;
    float right = linear ? width : 1, bottom = linear ? height : 1;
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW_ | D3DFVF_TEX1_);
    D3DDevice_SetTexture(0, texture);
    if (!g_bGammaShader || g_bFrontEnd) SetStage0Operation(D3DTOP_SELECTARG1_);
    else {
        SetGammaTextures();
        D3DDevice_SetPixelShader(g_pGammaShader);
    }
    D3DDevice_Begin_(D3DPT_QUADLIST_);
    D3DDevice_TexCoord(0, 0);
    D3DDevice_Vertex(x, y, 1, 1);
    D3DDevice_TexCoord(right, 0);
    D3DDevice_Vertex(x + width, y, 1, 1);
    D3DDevice_TexCoord(right, bottom);
    D3DDevice_Vertex(x + width, y + height, 1, 1);
    D3DDevice_TexCoord(0, bottom);
    D3DDevice_Vertex(x, y + height, 1, 1);
    D3DDevice_End();
    D3DDevice_SetTexture(0, NULL);
}

/* the original writes the sum back into the parameter */
static inline double CenteredTop(float outer, float inner) { return floor((outer - (xreal)inner) * 0.5f); }
static inline void LiveIcon_Draw(const LiveIcon *icon, float x, float y) { LiveSkin_DrawPicture(icon->texture, x, y, icon->width, icon->height); }

/* --- picture */

/* 0DECF0: LivePicture_Init */
int LivePicture_Init(LivePicture *self)
{
    self->kind = LIVEVISUAL_PICTURE;
    self->texture = NULL;
    if (self->style->picture != -1 && UIXSkin_GetPicture(self->skin->uix, self->id, self->style->picture, &self->texture) < 0) return LIVE_E_FAIL_;
    return 0;
}

/* 0DED30: LivePicture_Render (without a picture: an area of one colour) */
int LivePicture_Render(LivePicture *self, float x, float y, int selected)
{
    float width = self->style->width, height = self->style->height;
    if (self->texture) {
        LiveSkin_DrawPicture(self->texture, x, y, width, height);
        return 0;
    }
    if (!(self->style->color & 0xFF000000)) return 0;
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW_ | D3DFVF_DIFFUSE_);
    if (!g_bGammaShader || g_bFrontEnd) SetStage0Operation(D3DTOP_SELECTARG2_);
    D3DDevice_Begin_(D3DPT_TRIANGLEFAN_);
    D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE_, self->style->color);
    D3DDevice_Vertex(x, y, 0.1f, 0.9f);
    D3DDevice_Vertex(x + width, y, 0.1f, 0.9f);
    D3DDevice_Vertex(x + width, y + height, 0.1f, 0.9f);
    D3DDevice_Vertex(x, y + height, 0.1f, 0.9f);
    D3DDevice_End();
    return 0;
}

/* --- text */

/* 0DECB0: LiveVisual_Init (the defaults of the base class) */
int LiveVisual_Init(LiveVisual *self) { return LIVE_E_NOTIMPL; }
/* 0DECC0: LiveVisual_Property */
int LiveVisual_Property(LiveVisual *self, unsigned item, int property, unsigned value) { return LIVE_E_NOTIMPL; }
/* 0DECD0: LiveVisual_RemoveItems */
int LiveVisual_RemoveItems(LiveVisual *self, int resetSelection) { return LIVE_E_NOTIMPL; }
/* 0DECE0: LiveVisual_InsertItem */
int LiveVisual_InsertItem(LiveVisual *self, unsigned index, unsigned *inserted) { return LIVE_E_NOTIMPL; }
/* 0DF6E0: LiveVisual_Destruct */
void LiveVisual_Destruct(LiveVisual *self) { self->vtbl = &LiveVisual_vtbl; }
static inline void LiveVisual_Delete(void *self)
{
    if (!self) return;
    ((LiveVisual *)self)->vtbl = &LiveVisual_vtbl;
    free(self);
}

/* 0DEF40: LiveText_Init */
int LiveText_Init(LiveText *self)
{
    self->kind = LIVEVISUAL_TEXT;
    self->focus = 0;
    self->wrap = FALSE;
    self->icons = NULL;
    self->iconCount = 0;
    self->text = NULL;
    return 0;
}

/* 0DEF60: LiveText_Free */
void LiveText_Free(LiveText *self)
{
    if (self->text) free(self->text);
    if (self->icons) free(self->icons);
    self->text = NULL;
    self->icons = NULL;
    self->iconCount = 0;
}

/* 0DEFA0: LiveText_SetValue */
int LiveText_SetValue(LiveText *self, unsigned item, int property, unsigned value)
{
    if (property != LIVEPROPERTY_WRAP) return LIVE_E_NOTIMPL;
    self->wrap = TRUE;
    return 0;
}

/* 0DEFC0: LiveText_SetText */
int LiveText_SetText(LiveText *self, unsigned item, const wchar16 *text, unsigned iconCount, const LiveIconRequest *icons)
{
    D3DSurfaceDesc size;
    unsigned i;
    self->vtbl->Free((LiveVisual *)self);
    self->iconCount = iconCount;
    if (iconCount) {
        self->icons = malloc(iconCount * sizeof(LiveIcon));
        for (i = 0; i < self->iconCount; i++) {
            LiveIcon *icon = &self->icons[i];
            if (UIXSkin_GetIcon(self->skin->uix, icons[i].picture, &icon->texture) < 0) OutputDebugStringA("CUITextBoxObject: Failed to get icon texture\n");
            D3DTexture_GetLevelDesc(icon->texture, 0, &size);
            icon->width = icon->height = size.width;            /* square */
            icon->position = icons[i].position;
            icon->place = icons[i].place;
        }
    }
    if (text) {
        self->text = malloc((wcslen(text) + 1) * 2 * sizeof(wchar16));      /* room for the line feeds of LiveText_WrapLines */
        wcscpy(self->text, text);
        if (self->wrap) LiveText_WrapLines(self);
    }
    return 0;
}

/* 0DFBB0: LiveText_WrapLines (line feeds where a line gets wider than the box; a single word that is wider than the box
 * never ends in the original: a port should break such a word) */
void LiveText_WrapLines(LiveText *self)
{
    wchar16 *p = self->text, *line = p, *q, saved;
    float width, height;
    int length;
    if (!*p) return;
    do {
        while (*p == ' ' || *p == '\n')
            if (*p++ == '\n') line = p;
        UIX_FindLineBreak(self->skin->uix, p, &length);
        if (p[length - 1] == ' ') length--;
        saved = p[length];
        p[length] = 0;
        Font_GetTextExtent(self->skin->font, line, &width, &height, FALSE);
        p[length] = saved;
        if (self->style->width < width) {                   /* the line ends before this word */
            p--;
            for (q = p + lstrlenW(p); q >= p; q--) q[1] = q[0];
            *p++ = '\n';
            line = p;
        } else p += length;
    } while (*p);
}

static inline void Wide_CopyChunk(wchar16 *to, const wchar16 *from, int count)
{
    for (; count && *from; count--) *to++ = *from++;
    for (; count; count--) *to++ = 0;
}

/* 0DF100: LiveText_Render */
int LiveText_Render(LiveText *self, float x, float y, int selected)
{
    enum { MARGIN = 4 };
    LiveGameFont *font = self->skin->font;
    unsigned color = self->focus ? self->style->focusColor : selected ? 0xFFFFFFFF : self->style->textColor;
    unsigned i, spaces, blanks = 0;
    int length = 0, done = 0, position;
    float width, height, spaceWidth, startX, penX, limit;
    wchar16 *spaced, *text, saved;
    const LiveIcon *icon;
    font->scaleX = font->scaleY = self->style->fontSize / font->lineHeight;
    if (!self->iconCount) {
        Font_DrawText(font, x + MARGIN, y, color, self->text, LIVEFONT_TRUNCATED, self->style->width);
        font->scaleX = font->scaleY = 1;
        return 0;
    }
    Font_GetTextExtent(font, u"  ", &spaceWidth, &height, FALSE);
    Font_GetTextExtent(font, u" ", &width, &height, FALSE);
    spaceWidth -= width;

    /* a copy of the text with blanks in the places of the pictures */
    for (i = 0; i < self->iconCount; i++)
        if (self->icons[i].place != LIVEICON_RIGHT) blanks += (int)ceil(self->icons[i].width / (xreal)spaceWidth);
    spaced = malloc((wcslen(self->text) + blanks) * sizeof(wchar16) + sizeof(wchar16));
    for (i = 0; i < self->iconCount; i++) {
        icon = &self->icons[i];
        if (icon->place == LIVEICON_RIGHT) continue;
        spaces = (int)ceil(icon->width / (xreal)spaceWidth);
        position = icon->position - done;
        Wide_CopyChunk(spaced + length, self->text + done, position);
        done += position;
        length += position;
        for (; spaces; spaces--) spaced[length++] = ' ';
        spaced[length] = 0;
    }
    wcscpy(spaced + length, self->text + done);

    /* the pictures in the text (position -1, behind the text, does not work: the copy above needs a real position); from the second one on the original adds the whole position to the place of the one before */
    startX = penX = x + MARGIN;
    for (i = 0, text = self->text; i < self->iconCount; i++) {
        icon = &self->icons[i];
        if (icon->place != LIVEICON_INLINE) continue;
        position = icon->position;
        if (!position) width = height = 0;
        else if (position == -1) Font_GetTextExtent(font, text, &width, &height, FALSE);
        else {
            saved = text[position];
            text[position] = 0;
            Font_GetTextExtent(font, text, &width, &height, FALSE);
            text[position] = saved;
        }
        text += position;
        penX = width + (xreal)penX;
        LiveIcon_Draw(icon, penX, CenteredTop(font->lineHeight, icon->height) + (xreal)y);
        penX = penX + (xreal)icon->width;
    }

    /* the pictures at the right end */
    penX = limit = self->style->width + (xreal)x;
    if (self->iconCount == 2) {
        limit = penX - (xreal)MARGIN;
        for (i = 2; i-- > 0;) {
            icon = &self->icons[i];
            if (icon->place != LIVEICON_RIGHT || !(icon->width < penX)) continue;
            LiveIcon_Draw(icon, penX, CenteredTop(font->height, icon->height) + (xreal)y);
            penX = penX + (xreal)icon->width;
        }
    } else {
        for (i = self->iconCount; i-- > 0;) {
            icon = &self->icons[i];
            if (icon->place != LIVEICON_RIGHT || !(icon->width < penX)) continue;
            limit = limit - (xreal)icon->width;
            penX = penX - (xreal)icon->width;
            LiveIcon_Draw(icon, penX, CenteredTop(font->height, icon->height) + (xreal)y);
        }
    }
    Font_DrawText(font, startX, y, color, spaced, LIVEFONT_TRUNCATED, limit - (xreal)x - MARGIN);
    if (spaced) free(spaced);
    font->scaleX = font->scaleY = 1;
    return 0;
}

/* --- list */

/* 0DF620: LiveList_Init */
int LiveList_Init(LiveList *self)
{
    self->kind = LIVEVISUAL_LIST;
    self->selected = self->first = 0;
    self->rows = self->style->rows ? self->style->rows : LIVELIST_DEFAULT_ROWS;
    self->count = 0;
    memset(self->items, 0, sizeof(self->items));
    return 0;
}

/* 0DF660: LiveList_Free */
void LiveList_Free(LiveList *self)
{
    if (self->count) LiveList_RemoveAll(self);
}

/* 0DF680: LiveList_RemoveAll */
int LiveList_RemoveAll(LiveList *self)
{
    unsigned i;
    for (i = 0; i < self->count; i++) {
        self->items[i]->vtbl->Free((LiveVisual *)self->items[i]);
        LiveVisual_Delete(self->items[i]);
    }
    memset(self->items, 0, sizeof(self->items));
    self->count = 0;
    return 0;
}

/* 0DF7A0: LiveList_RemoveItems */
int LiveList_RemoveItems(LiveList *self, int resetSelection)
{
    LiveList_RemoveAll(self);
    if (resetSelection) self->selected = self->first = 0;
    return 0;
}

/* 0DF6F0: LiveList_InsertItem (does not move the items behind it) */
int LiveList_InsertItem(LiveList *self, unsigned index, unsigned *inserted)
{
    LiveText *item;
    int result;
    if (index >= self->count) index = self->count;
    item = malloc(sizeof(LiveText));
    if (item) item->vtbl = &LiveText_vtbl;
    self->items[index] = item;
    item->skin = self->skin;
    item->style = self->style;
    result = item->vtbl->Init((LiveVisual *)item);
    if (result < 0) {
        item->vtbl->Free((LiveVisual *)item);
        LiveVisual_Delete(item);
        self->items[index] = NULL;
        return result;
    }
    self->count++;
    if (inserted) *inserted = index;
    return 0;
}

/* 0DF7C0: LiveList_SetValue */
int LiveList_SetValue(LiveList *self, unsigned item, int property, unsigned value)
{
    switch (property) {
    case LIVEPROPERTY_SELECTED:
        if (value && value >= self->count) return LIVE_E_INVALIDARG;
        self->selected = value;
        if (value < self->first) self->first = value;
        if (value >= self->first + self->rows) self->first = value - self->rows + 1;
        return 0;
    case LIVEPROPERTY_FOCUS:
        if (item >= self->count) return LIVE_E_INVALIDARG;
        self->items[item]->focus = value;
        return 0;
    default: return LIVE_E_NOTIMPL;
    }
}

/* 0DF830: LiveList_GetValue */
int LiveList_GetValue(LiveList *self, unsigned item, int property, unsigned *value)
{
    switch (property) {
    case LIVEPROPERTY_SELECTED: *value = self->selected; return 0;
    case LIVEPROPERTY_FOCUS:
        if (item >= self->count) return LIVE_E_INVALIDARG;
        *value = self->items[item]->focus;
        return 0;
    default: return LIVE_E_NOTIMPL;
    }
}

/* 0DF880: LiveList_SetText */
int LiveList_SetText(LiveList *self, unsigned item, const wchar16 *text, unsigned iconCount, const LiveIconRequest *icons)
{
    if (item >= self->count) return LIVE_E_INVALIDARG;
    self->items[item]->vtbl->SetText((LiveVisual *)self->items[item], item, text, iconCount, icons);
    return 0;
}

/* 0DF8C0: LiveList_Key */
int LiveList_Key(LiveList *self, int key)
{
    enum { UIXKEY_PAD_UP = 0x1005, UIXKEY_PAD_DOWN, UIXKEY_STICK_UP = 0x1009, UIXKEY_STICK_DOWN };
    switch (key) {
    case UIXKEY_PAD_UP: case UIXKEY_STICK_UP:
        if (!self->selected) return LIVE_S_FALSE;
        self->selected--;
        if (self->selected < self->first) self->first = self->selected;
        return 0;
    case UIXKEY_PAD_DOWN: case UIXKEY_STICK_DOWN:
        if (self->selected + 1 >= self->count) return LIVE_S_FALSE;
        self->selected++;
        if (self->selected > self->first + self->rows - 1) self->first++;
        return 0;
    default: return LIVE_S_FALSE;
    }
}

static inline void LiveList_DrawArrow(const LiveList *self, const LiveSkinPicture *arrow, float x, float y)
{
    LiveSkin_DrawPicture(arrow->texture, (self->style->width - arrow->width >> 1) + (xreal)x, y, arrow->width, arrow->height);
}

/* 0DF940: LiveList_Render */
int LiveList_Render(LiveList *self, float x, float y, int selected)
{
    enum { ID_FRIENDS = 0x10, ID_PLAYERS = 0x15, BORDER = 3 };
    const LiveSkin *skin = self->skin;
    float rowHeight;
    unsigned i, last = self->count - 1;
    if (!self->count) return LIVE_S_FALSE;
    rowHeight = (xreal)(self->style->height - skin->down.height - skin->up.height) / self->rows;
    if (self->first) LiveList_DrawArrow(self, &skin->up, x, y);
    y = skin->up.height + (xreal)y;
    for (i = 0; i < self->rows; i++) {
        LiveText *item = self->items[self->first + i];
        if (self->first + i == self->selected)
            LiveSkin_DrawPicture(skin->selection.texture, x - (xreal)BORDER, y - (xreal)(self->id == ID_FRIENDS || self->id == ID_PLAYERS ? 5 : BORDER), self->style->width + (xreal)BORDER, rowHeight);
        item->vtbl->Render((LiveVisual *)item, x, y, self->first + i == self->selected);
        y = y + (xreal)rowHeight;
        if (self->first + i >= last) return 0;
    }
    LiveList_DrawArrow(self, &skin->down, x, y);
    return 0;
}

/* --- the plug-in */

/* 0DFFD0: LiveSkin_LoadPicture */
int LiveSkin_LoadPicture(LiveSkin *self, int picture, LiveSkinPicture *to)
{
    D3DSurfaceDesc size;
    if (UIXSkin_GetIcon(self->uix, picture, &to->texture) < 0) {
        to->texture = NULL;
        return LIVE_E_FAIL_;
    }
    D3DTexture_GetLevelDesc(to->texture, 0, &size);
    to->width = size.width;
    to->height = size.height;
    return 0;
}

/* 0E0030: LiveSkin_Release */
int LiveSkin_Release(LiveSkin *self)
{
    int left = --self->references;
    if (!left && self) {
        self->vtbl = LiveFontPlugin_vtbl;
        free(self);
    }
    return left;
}

/* 0E0060: LiveSkin_Init */
int LiveSkin_Init(LiveSkin *self, void *uix)
{
    self->uix = uix;
    LiveSkin_LoadPicture(self, LIVEPICTURE_UP, &self->up);
    LiveSkin_LoadPicture(self, LIVEPICTURE_DOWN, &self->down);
    LiveSkin_LoadPicture(self, LIVEPICTURE_SELECTION, &self->selection);
    return 0;
}

/* 0E00B0: LiveSkin_CreateVisual (does not check whether there is a free place) */
int LiveSkin_CreateVisual(LiveSkin *self, int kind, int group, int id, int variant, int *index)
{
    const LiveStyle *style;
    LiveVisual *visual;
    int i, result = UIXSkin_GetStyle(self->uix, id, variant, &style);
    if (result < 0) return result;
    switch (kind) {
    case LIVEVISUAL_TEXT:
        visual = malloc(sizeof(LiveText));
        if (visual) visual->vtbl = &LiveText_vtbl;
        break;
    case LIVEVISUAL_LIST:
        visual = malloc(sizeof(LiveList));
        if (visual) visual->vtbl = &LiveList_vtbl;
        break;
    case LIVEVISUAL_PICTURE:
        visual = malloc(sizeof(LivePicture));
        if (visual) visual->vtbl = &LivePicture_vtbl;
        break;
    default: return LIVE_E_NOTIMPL;
    }
    visual->skin = self;
    visual->style = style;
    visual->id = id;
    visual->variant = variant;
    visual->group = group;
    result = visual->vtbl->Init(visual);
    if (result < 0) {
        LiveVisual_Delete(visual);
        return result;
    }
    for (i = 0; i < LIVESKIN_VISUALS && self->visuals[i]; i++) ;
    self->visuals[i] = visual;
    *index = i;
    return 0;
}

/* 0E01B0: LiveSkin_DestroyVisual */
int LiveSkin_DestroyVisual(LiveSkin *self, int index)
{
    if (!self->visuals[index]) return LIVE_E_INVALIDARG;
    self->visuals[index]->vtbl->Free(self->visuals[index]);
    LiveVisual_Delete(self->visuals[index]);
    self->visuals[index] = NULL;
    return 0;
}

/* 0E0200: LiveSkin_DestroyGroup */
int LiveSkin_DestroyGroup(LiveSkin *self, int group)
{
    int i;
    for (i = 0; i < LIVESKIN_VISUALS; i++) {
        if (!self->visuals[i] || self->visuals[i]->group != group) continue;
        self->visuals[i]->vtbl->Free(self->visuals[i]);
        LiveVisual_Delete(self->visuals[i]);
        self->visuals[i] = NULL;
    }
    return 0;
}

/* 0E0250: LiveSkin_RenderVisual */
int LiveSkin_RenderVisual(LiveSkin *self, int index)
{
    LiveVisual *visual = self->visuals[index];
    if (!visual) return LIVE_E_INVALIDARG;
    return visual->vtbl->Render(visual, (unsigned short)visual->style->x, (unsigned short)visual->style->y, FALSE);
}

/* 0E02A0: LiveSkin_RemoveItems */
int LiveSkin_RemoveItems(LiveSkin *self, int index, int resetSelection)
{
    LiveVisual *visual = self->visuals[index];
    return visual ? visual->vtbl->RemoveItems(visual, resetSelection) : LIVE_E_INVALIDARG;
}

/* 0E02D0: LiveSkin_SetText */
int LiveSkin_SetText(LiveSkin *self, int index, unsigned item, const wchar16 *text, unsigned iconCount, const LiveIconRequest *icons)
{
    LiveVisual *visual = self->visuals[index];
    return visual ? visual->vtbl->SetText(visual, item, text, iconCount, icons) : LIVE_E_INVALIDARG;
}

/* 0E0310: LiveSkin_InsertItem */
int LiveSkin_InsertItem(LiveSkin *self, int index, unsigned item, unsigned *inserted)
{
    LiveVisual *visual = self->visuals[index];
    return visual ? visual->vtbl->InsertItem(visual, item, inserted) : LIVE_E_INVALIDARG;
}

/* 0E0340: LiveSkin_GetValue */
int LiveSkin_GetValue(LiveSkin *self, int index, unsigned item, int property, unsigned *value)
{
    LiveVisual *visual = self->visuals[index];
    return visual ? visual->vtbl->GetValue(visual, item, property, value) : LIVE_E_INVALIDARG;
}

/* 0E0380: LiveSkin_SetValue */
int LiveSkin_SetValue(LiveSkin *self, int index, unsigned item, int property, unsigned value)
{
    LiveVisual *visual = self->visuals[index];
    return visual ? visual->vtbl->SetValue(visual, item, property, value) : LIVE_E_INVALIDARG;
}

/* 0E03C0: LiveSkin_Key */
int LiveSkin_Key(LiveSkin *self, int index, int key)
{
    LiveVisual *visual = self->visuals[index];
    return visual ? visual->vtbl->Key(visual, key) : LIVE_E_INVALIDARG;
}

/* --- the state of the GPU while the screens are drawn */

enum { D3DRS_BLENDOP_ = 74, D3DRS_SWATHWIDTH_ = 76, D3DRS_SOLIDOFFSETENABLE_ = 81, D3DCOLORWRITEENABLE_ALL_ = 0x1010101, D3DBLENDOP_ADD_ = 0x8006, D3DSWATH_128_ = 0xF };
enum {      /* registers of the GPU */
    NV_ALPHA_TEST_ENABLE = 0x40300, NV_BLEND_ENABLE = 0x40304, NV_DITHER_ENABLE = 0x40310, NV_POLY_OFFSET_FILL_ENABLE = 0x40338, NV_ALPHA_FUNC = 0x4033C, NV_ALPHA_REF = 0x40340,
    NV_BLEND_SFACTOR = 0x40344, NV_BLEND_DFACTOR = 0x40348, NV_BLEND_EQUATION = 0x40350, NV_COLOR_MASK = 0x40358, NV_SWATH_WIDTH = 0x409F8, NV_STIPPLE_CONTROL = 0x4147C
};
typedef struct { int x, y; unsigned width, height; float minZ, maxZ; } D3DViewport;
typedef struct { unsigned width, height, refreshRate, flags; int format; } D3DDisplayMode;
enum { DISPLAYMODE_FIELD = 0x80 };           /* interlaced: one field at a time */
unsigned D3DResource_AddRef(D3DResource *resource);
void D3DDevice_SetRenderTarget(D3DResource *surface, D3DResource *depthStencil);
void D3DDevice_SetViewport(const D3DViewport *viewport);
void D3DDevice_GetDisplayMode(D3DDisplayMode *mode);
void D3DDevice_SetScreenSpaceOffset(float x, float y);
void D3DDevice_SetRenderState_TwoSidedLighting(int value); void D3DDevice_SetRenderState_VertexBlend(int value); void D3DDevice_SetRenderState_NormalizeNormals(int value);
void D3DDevice_SetRenderState_EdgeAntiAlias(int value); void D3DDevice_SetRenderState_MultiSampleMode(int value); void D3DDevice_SetRenderState_Dxt1NoiseEnable(int value);
void D3DDevice_SetTextureState_TexCoordIndex(int stage, int value);
#define DEVICE_FIELD(type, offset) (*(type *)((byte *)D3D__pDevice + (offset)))
#define DEVICE_DEPTHSTENCIL DEVICE_FIELD(D3DResource *, 0x1A08)
#define DEVICE_PRESENTFLAGS DEVICE_FIELD(DWORD, 0x1DDC)
#define DEVICE_ODDFIELD DEVICE_FIELD(int, 0x1DF8)
enum { PRESENT_INTERLACED = 0x1200000 };

static inline void SetSimpleState(int state, int method, int value)
{
    D3DDevice_SetRenderState_Simple(method, value);
    D3D__RenderState[state] = value;
}

/* IDirect3DDevice8::GetDepthStencilSurface: a reference more, also of the texture that a surface belongs to */
static inline D3DResource *Device_GetDepthStencil(void)
{
    enum { REFCOUNT = 0xFFFF, TYPE = 0x70000, TYPE_SURFACE = 0x50000 };
    D3DResource *surface = DEVICE_DEPTHSTENCIL;
    if (!surface) return NULL;
    if (!(surface->Common & REFCOUNT) && (surface->Common & TYPE) == TYPE_SURFACE && ((D3DResource **)surface)[5]) D3DResource_AddRef(((D3DResource **)surface)[5]);
    surface->Common++;
    return surface;
}

/* 0E0410: LiveSkin_BeginRender */
int LiveSkin_BeginRender(D3DResource *surface)
{
    D3DDisplayMode mode;
    D3DResource *depthStencil;
    DWORD *state = D3D__TextureState[0];
    int plain = !g_bGammaShader || g_bFrontEnd;
    if (!plain) SetGammaTextures();
    D3DDevice_SetPixelShader(plain ? NULL : g_pGammaShader);
    D3DDevice_SetShaderConstantMode(D3DSCM_96CONSTANTS);
    if (surface) {
        depthStencil = Device_GetDepthStencil();
        D3DDevice_SetRenderTarget(surface, depthStencil);
        D3DResource_Release(depthStencil);
    } else {
        D3DViewport all = { 0, 0, 0x7FFFFFFF, 0x7FFFFFFF, 0, 1 };
        D3DDevice_SetViewport(&all);
    }
    D3DDevice_GetDisplayMode(&mode);
    D3DDevice_SetScreenSpaceOffset(0, mode.flags & DISPLAYMODE_FIELD && DEVICE_PRESENTFLAGS & PRESENT_INTERLACED && !DEVICE_ODDFIELD ? 0.5f : 0);

    SetSimpleState(D3DRS_ALPHABLENDENABLE, NV_BLEND_ENABLE, TRUE);
    SetSimpleState(D3DRS_ALPHATESTENABLE, NV_ALPHA_TEST_ENABLE, TRUE);
    SetSimpleState(D3DRS_DITHERENABLE, NV_DITHER_ENABLE, FALSE);
    SetSimpleState(D3DRS_COLORWRITEENABLE, NV_COLOR_MASK, D3DCOLORWRITEENABLE_ALL_);
    SetSimpleState(D3DRS_SWATHWIDTH_, NV_SWATH_WIDTH, D3DSWATH_128_);
    SetSimpleState(D3DRS_STIPPLEENABLE, NV_STIPPLE_CONTROL, FALSE);
    D3D__RenderState[D3DRS_FOGENABLE] = FALSE;
    if (plain) {
        D3D__RenderState[D3DRS_WRAP0] = D3D__RenderState[D3DRS_WRAP0 + 1] = 0;
        D3D__DirtyFlags |= DIRTY_TEXTURE_STAGES;
    }
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    D3D__DirtyFlags |= 0x3200;
    D3DDevice_SetRenderState_TwoSidedLighting(FALSE);
    D3D__RenderState[D3DRS_SPECULARENABLE] = FALSE;
    D3D__DirtyFlags |= 0x3000;
    D3DDevice_SetRenderState_VertexBlend(0);
    D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
    D3DDevice_SetRenderState_NormalizeNormals(FALSE);
    D3DDevice_SetRenderState_CullMode(D3DCULL_CCW);
    D3DDevice_SetRenderState_TextureFactor(0);
    D3DDevice_SetRenderState_LogicOp(0);
    D3DDevice_SetRenderState_EdgeAntiAlias(FALSE);
    D3DDevice_SetRenderState_MultiSampleMode(FALSE);
    D3DDevice_SetRenderState_YuvEnable(FALSE);
    SetSimpleState(D3DRS_SRCBLEND, NV_BLEND_SFACTOR, D3DBLEND_SRCALPHA);
    SetSimpleState(D3DRS_DESTBLEND, NV_BLEND_DFACTOR, D3DBLEND_INVSRCALPHA);
    SetSimpleState(D3DRS_BLENDOP_, NV_BLEND_EQUATION, D3DBLENDOP_ADD_);
    SetSimpleState(D3DRS_ALPHAREF, NV_ALPHA_REF, 0);
    SetSimpleState(D3DRS_ALPHAFUNC, NV_ALPHA_FUNC, D3DCMP_GREATER);
    D3DDevice_SetRenderState_Dxt1NoiseEnable(TRUE);
    SetSimpleState(D3DRS_SOLIDOFFSETENABLE_, NV_POLY_OFFSET_FILL_ENABLE, FALSE);
    D3DDevice_SetRenderState_ZBias(0);
    D3DDevice_SetRenderState_ZEnable(FALSE);
    D3DDevice_SetRenderState_StencilEnable(FALSE);
    D3DDevice_SetTexture(0, NULL);
    D3DDevice_SetTexture(3, NULL);
    if (!plain) return 0;

    D3DDevice_SetTexture(1, NULL);
    D3DDevice_SetTexture(2, NULL);
    state[D3DTSS_ADDRESSU] = state[D3DTSS_ADDRESSV] = state[D3DTSS_ADDRESSW] = D3DTADDRESS_CLAMP;
    state[D3DTSS_MAGFILTER] = state[D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
    state[D3DTSS_COLORKEYOP_] = state[D3DTSS_COLORSIGN_] = state[D3DTSS_ALPHAKILL_] = 0;
    state[D3DTSS_COLOROP] = D3DTOP_MODULATE_;
    state[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
    state[D3DTSS_COLORARG2] = D3DTA_DIFFUSE_;
    state[D3DTSS_ALPHAOP] = D3DTOP_SELECTARG1_;
    state[D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
    state[D3DTSS_ALPHAARG2] = D3DTA_DIFFUSE_;
    state[D3DTSS_TEXTURETRANSFORMFLAGS_] = 0;
    D3D__DirtyFlags |= 0xC01;
    D3DDevice_SetTextureState_TexCoordIndex(0, 0);
    D3D__TextureState[1][D3DTSS_COLOROP] = D3D__TextureState[1][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    D3D__DirtyFlags |= DIRTY_COMBINERS;
    return 0;
}

/* 0E0810: LiveSkin_EndRender */
int LiveSkin_EndRender(void)
{
    int stage;
    D3DDevice_SetRenderState_ZEnable(TRUE);
    D3DDevice_SetPixelShader(NULL);
    D3DDevice_SetVertexShader(0);
    for (stage = 0; stage < 4; stage++) D3DDevice_SetTexture(stage, NULL);
    XGL_InvalidateState();
    return 1;
}

/* 0E03F0: LiveSkin_Render (with a surface: begins to draw there; without: ends) */
int LiveSkin_Render(LiveSkin *self, D3DResource *surface) { return surface ? LiveSkin_BeginRender(surface) : LiveSkin_EndRender(); }
