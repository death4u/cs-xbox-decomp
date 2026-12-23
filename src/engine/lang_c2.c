/* lang_c2.c - the texts of the menus in the language of the console: see lang_c2.h */
#include "lang_c2.h"
typedef unsigned short wchar16;
int GetLanguage_xb(void);
msvc_string *LanguageMap_Get(void *self, const int *language);                /* 0AE5E0 */
msvc_string *WString_ToString(msvc_string *result, const msvc_wstring *text); /* 0C9C70 */
char *strstr(const char *text, const char *find);
w8_size_t strlen(const char *text);
int strcmp(const char *a, const char *b);
unsigned wcslen(const wchar16 *text);
wchar16 *wcscpy(wchar16 *to, const wchar16 *from);
GLOBAL(const char *, g_pszLangSeparator);            /* 37A1EC: "\r\n~\r\n", between two entries */
GLOBAL(const wchar16 *, g_pwszLangSeparator);        /* 37A1F0 */
GLOBAL(msvc_string, g_LangKeysSuffix);               /* 384DDC: name of the file with the keys, behind the directory */
GLOBAL(msvc_string, g_LangTextsPrefix);              /* 384DF8: the file with the texts: prefix, language, suffix */
GLOBAL(msvc_string, g_LangTextsSuffix);              /* 384E14 */
GLOBAL(msvc_wstring, g_WidenedText);                 /* 384DA4 */
typedef struct { void **vtbl; } LangFileSystem;
GLOBAL(LangFileSystem *, g_pFullFileSystem);         /* 438C28 */
#ifdef DECOMP_TEST
#define LANG_THISCALL __attribute__((thiscall))
#else
#define LANG_THISCALL
#endif
#define FS_METHOD(slot, ret, ...) ((ret (LANG_THISCALL *)(LangFileSystem *, ##__VA_ARGS__))g_pFullFileSystem->vtbl[slot])
#define FS_Open(name, options) FS_METHOD(11, void *, const char *, const char *, const char *)(g_pFullFileSystem, name, options, NULL)
#define FS_Close(file) FS_METHOD(12, void, void *)(g_pFullFileSystem, file)
#define FS_Seek(file, position, type) FS_METHOD(13, void, void *, int, int)(g_pFullFileSystem, file, position, type)
#define FS_Size(file) FS_METHOD(15, int, void *)(g_pFullFileSystem, file)
#define FS_Read(out, size, file) FS_METHOD(21, int, void *, int, void *)(g_pFullFileSystem, out, size, file)
enum { LANG_OK, LANG_NOTFOUND, LANG_EMPTY, LANG_READERROR, LANG_WRONGFORMAT = 5 };
#define UNICODE_MARK 0xFEFF
int Lang_ReadUnicodeFile(wchar16 **text, const char *filename);
int Lang_ReadAsciiFile(char **text, const char *filename);
static inline const wchar16 *WStr_Text(const msvc_wstring *s) { return WSTR(s); }

static inline wchar16 *widen(const char *text)
{
    unsigned length = strlen(text);
    wchar16 *wide = malloc(length * 2 + 2);
    wide[length] = 0;
    for (unsigned i = 0; i < length; i++) wide[i] = (byte)text[i];
    return wide;
}

/* the text for a key, or NULL */
static inline LangNode *findText(const msvc_string *key)
{
    LangNode *node;
    if (*LangMap_Find(&g_LangTexts, &node, key) != g_LangTexts.head) return node;
    for (node = g_LangTexts.head->left; node != g_LangTexts.head; MapSI_Inc(&node))      /* not in order? look at all of them */
        if (strcmp(MSTR(&node->key), MSTR(key)) == 0) return node;
    return NULL;
}

/* an unknown key is its own text, up to the separator; it is kept as well */
static inline wchar16 *addText(const msvc_string *key, const char *text)
{
    wchar16 *wide = widen(text);
    const char *end = strstr(text, g_pszLangSeparator);
    if (end) wide[end - text] = 0;
    *LangMap_At(&g_LangTexts, key) = wide;
    return wide;
}

/* 0BA690: UI_LocalizeText */
const wchar16 *UI_LocalizeText(const char *text)
{
    msvc_string key;
    LangNode *node;
    const wchar16 *result;
    MSTR_INIT(&key);
    MStr_AssignPtr(&key, text, strlen(text));
    node = findText(&key);
    result = node ? LANG_TEXT(node) : addText(&key, text);
    MStr_Free(&key);
    return result;
}

/* 0BA870: UI_LocalizeWide - frees the text */
const wchar16 *UI_LocalizeWide(msvc_wstring text)
{
    msvc_string key;
    LangNode *node;
    const wchar16 *result;
    WString_ToString(&key, &text);
    node = findText(&key);
    result = node ? LANG_TEXT(node) : addText(&key, MSTR(&key));
    MStr_Free(&key);
    if (text.res >= 8 && text.bx.ptr) free(text.bx.ptr);
    return result;
}

/* 0BAAA0: Lang_Clear - only the empty text stays */
void Lang_Clear(void)
{
    LangNode *unused;
    LangMapResult result;
    msvc_string empty;
    LangPair value;
    wchar16 *text;
    while (g_LangTexts.size) {
        LangNode *node = g_LangTexts.head->left;
        if (LANG_TEXT(node)) free(LANG_TEXT(node));
        AllocPlaces_Erase(&g_LangTexts, &unused, node);
    }
    LangMap_EraseSubtree(&g_LangTexts, g_LangTexts.head->parent);
    g_LangTexts.head->parent = g_LangTexts.head;
    g_LangTexts.size = 0;
    g_LangTexts.head->left = g_LangTexts.head;
    g_LangTexts.head->right = g_LangTexts.head;
    text = malloc(sizeof(wchar16));
    text[0] = 0;
    MSTR_INIT(&empty);
    MStr_AssignPtr(&empty, "", 0);
    MSTR_INIT(&value.key);
    MStr_AssignSub(&value.key, &empty, 0, MSTR_NPOS);
    *(wchar16 **)&value.val = text;
    LangMap_Insert(&g_LangTexts, &result, &value);
    MStr_Free(&value.key);
    MStr_Free(&empty);
}

/* 0BAD30: Lang_LoadFile - path: the beginning of the file names; keys that are known already keep their text */
int Lang_LoadFile(msvc_string path)
{
    msvc_string filename, language, part1, part2, part3, keysText, key;
    msvc_wstring wideTexts;
    char *keys = NULL;
    wchar16 *texts = NULL;
    const char *languageName;
    const msvc_string *languageEntry;
    unsigned keyPosition = 0, textPosition = 0, keySeparator, textSeparator;
    int id = GetLanguage_xb(), error;
    byte last = 0;
    MSTR_INIT(&filename);
    languageEntry = LanguageMap_Get(&g_LangNames, &id);
    languageName = MSTR(languageEntry);
    MStr_Concat(&part1, &path, &g_LangKeysSuffix);
    MStr_AssignSub(&filename, &part1, 0, MSTR_NPOS);
    MStr_Free(&part1);
    error = Lang_ReadAsciiFile(&keys, MSTR(&filename));
    if (error) {
        MStr_Free(&filename);
        MStr_Free(&path);
        return error;
    }
    MSTR_INIT(&language);
    MStr_AssignPtr(&language, languageName, strlen(languageName));
    MStr_Concat(&part1, &path, &g_LangTextsPrefix);
    MStr_Concat(&part2, &part1, &language);
    MStr_Concat(&part3, &part2, &g_LangTextsSuffix);
    MStr_AssignSub(&filename, &part3, 0, MSTR_NPOS);
    MStr_Free(&part3);
    MStr_Free(&part2);
    MStr_Free(&part1);
    MStr_Free(&language);
    error = Lang_ReadUnicodeFile(&texts, MSTR(&filename));
    if (error) {
        if (keys) free(keys);
        MStr_Free(&filename);
        MStr_Free(&path);
        return error;
    }
    MStr_ConstructCStr(&keysText, keys);
    wideTexts.res = 7;
    wideTexts.size = 0;
    wideTexts.bx.buf[0] = 0;
    WString_Assign(&wideTexts, texts, wcslen(texts));
    MSTR_INIT(&key);
    keySeparator = strlen(g_pszLangSeparator);
    textSeparator = wcslen(g_pwszLangSeparator);
    do {
        unsigned keyStart = keyPosition, textStart = textPosition, length;
        wchar16 *text;
        LangNode *found;
        keyPosition = MStr_Find(&keysText, g_pszLangSeparator, keyStart, strlen(g_pszLangSeparator));
        textPosition = WStr_Find(&wideTexts, g_pwszLangSeparator, textStart, wcslen(g_pwszLangSeparator));
        if (keyPosition == MSTR_NPOS || textPosition == MSTR_NPOS) {
            last = 1;
            textPosition = wideTexts.size;
            keyPosition = keysText.size;
        }
        MStr_ConstructSub(&part1, &keysText, keyStart, keyPosition - keyStart);
        MStr_AssignSub(&key, &part1, 0, MSTR_NPOS);
        MStr_Free(&part1);
        length = textPosition - textStart;
        text = malloc(length * 2 + 2);
        if (length) {                          /* sic: an empty text is not terminated */
            msvc_wstring part;
            WString_Substring(&wideTexts, &part, textStart, length);
            wcscpy(text, WStr_Text(&part));
            if (part.res >= 8 && part.bx.ptr) free(part.bx.ptr);
        }
        if (*LangMap_Find(&g_LangTexts, &found, &key) == g_LangTexts.head) *LangMap_At(&g_LangTexts, &key) = text;
        keyPosition += keySeparator;
        textPosition += textSeparator;
    } while (!last);
    if (keys) free(keys);
    if (texts) free(texts);
    MStr_Free(&key);
    if (wideTexts.res >= 8 && wideTexts.bx.ptr) free(wideTexts.bx.ptr);
    MStr_Free(&keysText);
    MStr_Free(&filename);
    MStr_Free(&path);
    return LANG_OK;
}

/* 0BB470: Lang_ReadUnicodeFile */
int Lang_ReadUnicodeFile(wchar16 **text, const char *filename)
{
    unsigned short mark;
    int size, got;
    wchar16 *buffer;
    void *file;
    *text = NULL;
    file = FS_Open(filename, "rb");
    if (!file) return LANG_NOTFOUND;
    size = FS_Size(file);
    if (size <= 0) {
        FS_Close(file);
        return LANG_EMPTY;
    }
    FS_Read(&mark, 2, file);
    if (mark != UNICODE_MARK) {
        FS_Close(file);
        return LANG_WRONGFORMAT;
    }
    size -= 2;
    if (size & 1) {
        FS_Close(file);
        return LANG_WRONGFORMAT;
    }
    buffer = malloc(size + 2);
    got = FS_Read(buffer, size, file);
    FS_Close(file);
    if (got != size) {
        if (buffer) free(buffer);
        return LANG_READERROR;
    }
    buffer[size / 2] = 0;
    *text = buffer;
    return LANG_OK;
}

/* 0BB570: Lang_ReadAsciiFile */
int Lang_ReadAsciiFile(char **text, const char *filename)
{
    unsigned short mark;
    int size, got;
    void *file;
    *text = NULL;
    file = FS_Open(filename, "rb");
    if (!file) return LANG_NOTFOUND;
    size = FS_Size(file);
    if (size <= 0) {
        FS_Close(file);
        return LANG_EMPTY;
    }
    FS_Read(&mark, 2, file);
    if (mark == UNICODE_MARK) {
        FS_Close(file);
        return LANG_WRONGFORMAT;
    }
    FS_Seek(file, 0, 0);
    *text = malloc(size + 1);
    got = FS_Read(*text, size, file);
    FS_Close(file);
    if (got != size) {
        if (*text) free(*text);
        return LANG_READERROR;
    }
    (*text)[size] = 0;
    return LANG_OK;
}

/* 0BB660: UI_WidenText - a new text of 16 bit characters */
wchar16 *UI_WidenText(const char *text) { return widen(text); }

/* 0BB6A0: UI_Localize - the text in 16 bit characters, in a static buffer */
const wchar16 *UI_Localize(const char *text)
{
    wchar16 *unused;
    if (!text) {
        WStr_EraseRange(&g_WidenedText, &unused, WSTR(&g_WidenedText), WSTR(&g_WidenedText) + g_WidenedText.size);
    } else {
        unsigned length = strlen(text);
        WStr_EraseRange(&g_WidenedText, &unused, WSTR(&g_WidenedText), WSTR(&g_WidenedText) + g_WidenedText.size);
        if (length <= g_WidenedText.size) WStr_Erase(&g_WidenedText, length, MSTR_NPOS);          /* resize */
        else WString_AppendChars(&g_WidenedText, length - g_WidenedText.size, 0);
        for (unsigned i = 0; i < length; i++) WSTR(&g_WidenedText)[i] = (byte)text[i];
    }
    return WSTR(&g_WidenedText);
}

/* 0BB7B0: UI_LocalizeSaveName */
const wchar16 *UI_LocalizeSaveName(const char *text) { return UI_Localize(text); }
