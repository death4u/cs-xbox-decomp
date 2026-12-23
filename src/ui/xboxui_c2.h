#ifndef XBOXUI_C2_H
#define XBOXUI_C2_H
/* xboxui_c2.h - the data of the Xbox menus ("XBoxUIClient").  A screen ("pie" in the original's messages: the first menus were pie
 * menus) is described by a text file (FrontEndUI*.txt in front of the game, InGameUI*.txt over it) and read by
 * xboxui_parse_c2.c: attributes, images, texts, "pieces" (freely placed buttons) and a table of rows and cells.
 * Colours are red, green, blue, alpha from 0 to 1; places are on a screen of 640 x 480. */
#include "cbase_c2.h"
typedef unsigned short wchar16;
/* std::wstring, std::string and std::vector of Visual C++ 7.1; short texts live in the object */
typedef struct { int allocator; union { wchar16 buffer[8]; wchar16 *pointer; }; unsigned size, reserve; } WString;
typedef struct { int allocator; union { char buffer[16]; char *pointer; }; unsigned size, reserve; } CString;
typedef struct { int allocator; WString *begin, *end, *capacity; } WStringVector;
typedef struct { int allocator; CString *begin, *end, *capacity; } CStringVector;
typedef struct { int allocator; float *begin, *end, *capacity; } FloatVector;
typedef struct { int allocator; int *begin, *end, *capacity; } IntVector;

typedef struct { int texture; float color[4]; char *name; } UIImage;                    /* texture: -1 until it is loaded */
typedef struct { float left, top, right, bottom; } UIRect;
typedef struct { float red, green, blue, alpha; } UIColor;                              /* a colour passed by value */
typedef struct { UIImage *image; UIRect rect; } UIImageBox;
typedef struct { UIRect rect; float color[4]; WString text; int align; float scale; } UIText;
enum { UIALIGN_CENTER = 2, UIALIGN_LEFT = 8 };

/* a table: rows of cells; a cell shows one of its labels, each label has a value (the command or setting behind it) */
enum { UICELL_CHOICES = 40 };
typedef struct {
    int choice, defaultChoice;                  /* index into labels / values */
    WStringVector labels;
    CStringVector values;
    byte glow;
    byte enabled[UICELL_CHOICES];               /* choices that can be picked */
    float foreground[4], background[4];         /* -1: the colours of the table */
    int column;
} UICell;
typedef struct { int allocator; UICell *begin, *end, *capacity; } UICellVector;
enum { UIROW_DISABLED = 1, UIROW_HIDDEN = 2, UIROW_HEADER = 4 };
typedef struct UITable_s UITable;
typedef struct {
    char *command;                              /* CommandSelect */
    int flags;
    UICellVector cells;
    UITable *table;                             /* a table that belongs to the row */
    UIImageBox *highlightImage;
} UIRow;
typedef struct { int allocator; UIRow *begin, *end, *capacity; } UIRowVector;
struct UITable_s {
    CString name;
    UIRect frame, inner;                        /* inner: 8 pixels inside the frame */
    UIRow header;
    UIRowVector rows;
    FloatVector columnWidths, columnMargins;
    IntVector columnJustify;
    int selection;
    float highlightFG[4], disableFG[4], selectFG[4], nonSelectFG[4], selectBG[4], nonSelectBG[4], headerFG[4], headerBG[4];
    int firstVisible;                           /* the row at the top */
    byte verticalWrap, resetRow;
    int rowSpacing;
    float textScale;
    UIImageBox highlightImage, nonHighlightImage;
};

typedef struct {
    char *name, *commandSelect, *commandHighlight;
    byte disabled;
    UIRect image;                               /* ImageLocation, ImageSize (as right, bottom) */
    UIImage normal, highlight;
    UIImageBox *background;
    int highlightTextCount;
    UIText *highlightText[60];
    int m_x148[0];
} UIPiece;

enum { UISCREEN_TEXTS = 60, UISCREEN_IMAGES = 8, UISCREEN_SELECTBOXES = 5 };
enum { UIBUTTON_A, UIBUTTON_B, UIBUTTON_X, UIBUTTON_Y, UIBUTTON_BLACK, UIBUTTON_WHITE, UIBUTTON_LT, UIBUTTON_RT, UIBUTTON_DPAD_N, UIBUTTON_DPAD_S,
    UIBUTTON_DPAD_W, UIBUTTON_DPAD_E, UIBUTTON_START, UIBUTTON_BACK, UIBUTTON_LSTICK, UIBUTTON_RSTICK, UIBUTTONS };
/* the parts that take input; all begin with their place, colours and text size */
typedef struct { UIRect rect; float textColor[4], boxColor[4]; float scale; } UIBoxStyle;
typedef struct {
    UIBoxStyle style;
    WString text, defaultText;
    byte untouched;                             /* still the default: the first key replaces it */
    int cursor, blink;
} UIEditBox;
enum { UIEDIT_LENGTH = 15 };
typedef struct UIKeyboard_s UIKeyboard;
typedef struct {
    unsigned width;                             /* in columns; 0 for the columns that a wide key covers */
    float offset;                               /* moves the label, in columns */
    const wchar16 *label;                       /* NULL: no key here */
    byte (THISCALL *action)(UIKeyboard *self);  /* false: nothing to do */
    byte disabled, down;                        /* down: Shift and Caps Lock */
} UIKey;
enum { UIKEYBOARD_ROWS = 9, UIKEYBOARD_COLUMNS = 14 };
struct UIKeyboard_s {
    UIBoxStyle style;
    int rowCount, columnCount;
    UIKey keys[UIKEYBOARD_ROWS][UIKEYBOARD_COLUMNS];
    UIKey *done, *shift, *capsLock, *symbols, *accents, *backspace, *space, *left, *right;
    UIKey *selected;
    byte isCapsLock, isShift, showAccents, showSymbols;
    int column, row;                            /* where the stick has moved to */
    int keyColumn, keyRow;                      /* where the selected key begins */
    int repeatTime;                             /* milliseconds */
    byte wasPressed, wasUp, wasRight, wasDown, wasLeft;
    UIEditBox *editBox;
};
typedef struct {
    UIBoxStyle style;
    WString text;
} UIStatusBox;
typedef struct {
    int align;
    UIRect rect;                                /* 04 */
    float selectFG[4], nonSelectFG[4];          /* 14 */
    int rowSpacing;                             /* 34 */
    float textScale;
    UIImageBox highlightImage;                  /* 3C: relative to the row */
    unsigned count;                             /* 50 */
    wchar16 names[50][16];
    unsigned selection, current;                /* 694; current: the profile in use */
    unsigned firstVisible;
    wchar16 selectedName[16];                   /* 6A0: the start of a UIProfile, which is read when it gets selected */
    char m_x6C0[0x7F4 - 0x6C0];
    int repeatTime;
    byte wasUp, wasDown;
} UIProfileList;
typedef struct UIDialog_s {
    char *name, *menuType;
    char *enterSound, *selectSound, *highlightSound, *errorSound, *buySuccessSound, *buyFailureSound;
    char *commandSimulate1, *commandSimulate2, *commandSelect, *commandHighlight;
    char *onButtonDown[UIBUTTONS], *onButtonUp[UIBUTTONS];   /* 30, 70 */
    char *onEntry;                              /* B0 */
    float pieceOffset;                          /* radians */
    int pieceCount;
    int modal;
    byte controlPassThrough;
    UIPiece *pieces[UISCREEN_IMAGES];           /* C4 */
    int backgroundImageCount;
    UIImageBox *backgroundImages[UISCREEN_IMAGES];
    int backgroundTextCount;                    /* 108 */
    union { struct { UIText *title, *message; }; UIText *backgroundText[UISCREEN_TEXTS]; };
    int highlightTextCount;                     /* 1FC */
    UIText *highlightText[UISCREEN_TEXTS];
    int cachedImageCount;                       /* 2F0 */
    UIImage *cachedImages[UISCREEN_IMAGES];
    UIImage *selectBoxes[UISCREEN_SELECTBOXES];
    UIRect selectBoxRects[UISCREEN_SELECTBOXES];
    struct UIDialog_s *next;                    /* all screens (g_pScreens) */
    struct UIDialog_s *below;                   /* the open screens (g_pActiveScreen) */
    UITable *table, *passiveTable;
    UIEditBox *editBox;                         /* 388 */
    UIKeyboard *keyboard;
    UIProfileList *profileList;
    UIStatusBox *statusBox;
} UIDialog;
_Static_assert(sizeof(WString) == 28 && sizeof(CString) == 28 && sizeof(UIImage) == 0x18 && sizeof(UIImageBox) == 0x14 && sizeof(UIText) == 0x44
    && sizeof(UICell) == 0x78 && sizeof(UIRow) == 0x20 && sizeof(UITable) == 0x158 && sizeof(UIPiece) == 0x148 && sizeof(UIDialog) == 0x398
    && sizeof(UIEditBox) == 0x78 && sizeof(UIKeyboard) == 0xA60 && sizeof(UIStatusBox) == 0x50, "sizes");
_Static_assert(__builtin_offsetof(UICell, foreground) == 0x54 && __builtin_offsetof(UITable, rows) == 0x5C && __builtin_offsetof(UITable, highlightImage) == 0x130
    && __builtin_offsetof(UIPiece, highlightTextCount) == 0x54 && __builtin_offsetof(UIDialog, pieces) == 0xC4 && __builtin_offsetof(UIDialog, backgroundText) == 0x10C
    && __builtin_offsetof(UIDialog, next) == 0x378
    && __builtin_offsetof(UIKeyboard, done) == 0xA14 && __builtin_offsetof(UIEditBox, untouched) == 0x6C, "offsets");

GLOBAL(UIDialog *, g_pScreens);                 /* 5523D0 */
GLOBAL(UIDialog *, g_pActiveScreen);            /* 5523D4: the screen on top */
GLOBAL(UIDialog *, g_pPreviousScreen);          /* 5523D8 */

static inline int UITable_RowCount(const UITable *table) { return table->rows.begin ? table->rows.end - table->rows.begin : 0; }
static inline int UIRow_CellCount(const UIRow *row) { return row->cells.begin ? row->cells.end - row->cells.begin : 0; }
static inline int UICell_ChoiceCount(const UICell *cell) { return cell->labels.begin ? cell->labels.end - cell->labels.begin : 0; }
static inline const char *CString_Text(const CString *s) { return s->reserve < 16 ? s->buffer : s->pointer; }
static inline const wchar16 *WString_Text(const WString *s) { return s->reserve < 8 ? s->buffer : s->pointer; }
/* empty string objects; Free returns a long text to the heap and leaves an empty string */
static inline void CString_Init(CString *s) { s->reserve = 15; s->size = 0; s->buffer[0] = 0; }
static inline void WString_Init(WString *s) { s->reserve = 7; s->size = 0; s->buffer[0] = 0; }
static inline void CString_Free(CString *s) { if (s->reserve >= 16 && s->pointer) free(s->pointer); CString_Init(s); }
#endif
