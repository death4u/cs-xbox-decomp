/* vgui_SchemeManager_c2.c - the fonts and colours of the client's windows, read from <width>_textscheme.txt (hlsdk
 * cl_dll/vgui_SchemeManager.cpp; the Xbox makes no fonts for them) */
#include "hud_c2.h"
_Static_assert(sizeof(CScheme) == 0x7C, "CScheme");
#define NUM_TMP_SCHEMES 64
#define TOKEN_SIZE 1024
GLOBAL(const int, g_ResArray[]);             /* 380CF0: the widths with files of their own */
GLOBAL(const int, g_NumReses);               /* 380D14 */
GLOBAL(void *, CSchemeManager_vtbl[]);       /* 362348 */
GLOBAL(CScheme, tmpSchemes[NUM_TMP_SCHEMES]);        /* 5C9C70: static in the constructor */
void CSchemeManager_Destruct(CSchemeManager *self);
char *strcpy(char *, const char *); int sscanf(const char *, const char *, ...); int atoi(const char *);

/* 1BB030: CScheme_Construct */
CScheme *CScheme_Construct(CScheme *self)
{
    self->schemeName[0] = 0;
    self->fontName[0] = 0;
    self->fontSize = 0;
    self->fontWeight = 0;
    self->font = NULL;
    self->ownFontPointer = FALSE;
    return self;
}

/* 1BB050: CScheme_Destruct - only delete our font pointer if we own it */
void CScheme_Destruct(CScheme *self)
{
    if (self->ownFontPointer && self->font) free(self->font);
}

/* 1BB070: LoadFileByResolution - looks for a file with the prefix, a resolution and the suffix; the largest that is not wider than xRes */
byte *LoadFileByResolution(const char *filePrefix, int xRes, const char *fileSuffix)
{
    char fname[256];
    byte *pFile;
    int resNum = g_NumReses - 1;
    while (g_ResArray[resNum] > xRes)
        if (--resNum < 0) return NULL;
    sprintf(fname, "%s%d%s", filePrefix, g_ResArray[resNum], fileSuffix);
    pFile = gEngfuncs.COM_LoadFile(fname, 5, NULL);
    while (!pFile && resNum) {
        resNum--;
        sprintf(fname, "%s%d%s", filePrefix, g_ResArray[resNum], fileSuffix);
        pFile = gEngfuncs.COM_LoadFile(fname, 5, NULL);
    }
    return pFile;
}

/* 1BB140: ParseRGBAFromString */
void ParseRGBAFromString(byte colorArray[4], const char *colorVector)
{
    int r = 0, g = 0, b = 0, a = 0;          /* not set in the original */
    sscanf(colorVector, "%d %d %d %d", &r, &g, &b, &a);
    colorArray[0] = r;
    colorArray[1] = g;
    colorArray[2] = b;
    colorArray[3] = a;
}

static inline void SetColor(byte color[4], int value) { color[3] = color[2] = color[1] = color[0] = value; }
static inline void CopyColor(byte to[4], const byte from[4]) { memcpy(to, from, 4); }

/* the text file: lines of Name = "value"; returns the number of the last scheme, -1 if there is none */
static int ParseSchemes(char *pFile)
{
    char paramName[64], paramValue[64], token[TOKEN_SIZE];
    int currentScheme = -1;
    CScheme *pScheme = NULL;
    byte hasFgColor = FALSE, hasBgColor = FALSE, hasArmedFgColor = FALSE, hasArmedBgColor = FALSE, hasMouseDownFgColor = FALSE, hasMouseDownBgColor = FALSE;
    pFile = gEngfuncs.COM_ParseFile(pFile, token);
    while (token[0] && currentScheme < NUM_TMP_SCHEMES) {
        strncpy(paramName, token, sizeof(paramName));    /* get the 'param = value' */
        paramName[sizeof(paramName) - 1] = 0;
        pFile = gEngfuncs.COM_ParseFile(pFile, token);
        if (stricmp(token, "=")) {
            if (currentScheme < 0)
                gEngfuncs.Con_Printf("error parsing font scheme text file at file start - expected '=', found '%s''\n", token);
            else
                gEngfuncs.Con_Printf("error parsing font scheme text file at scheme '%s' - expected '=', found '%s''\n", tmpSchemes[currentScheme].schemeName, token);
            break;
        }
        pFile = gEngfuncs.COM_ParseFile(pFile, token);
        strncpy(paramValue, token, sizeof(paramValue));
        paramValue[sizeof(paramValue) - 1] = 0;
        if (!stricmp(paramName, "SchemeName")) {         /* is this a new scheme? */
            if (pScheme) {                   /* set up the defaults of the one that ends here */
                if (!hasFgColor) SetColor(pScheme->fgColor, 255);
                if (!hasArmedFgColor) CopyColor(pScheme->armedFgColor, pScheme->fgColor);
                if (!hasMouseDownFgColor) CopyColor(pScheme->mousedownFgColor, pScheme->armedFgColor);
                if (!hasBgColor) SetColor(pScheme->bgColor, 0);
                if (!hasArmedBgColor) CopyColor(pScheme->armedBgColor, pScheme->bgColor);
                if (!hasMouseDownBgColor) CopyColor(pScheme->mousedownBgColor, pScheme->armedBgColor);
                if (!pScheme->fontSize) pScheme->fontSize = 17;
                if (!pScheme->fontName[0]) strcpy(pScheme->fontName, "Arial");
            }
            currentScheme++;
            pScheme = &tmpSchemes[currentScheme];
            hasFgColor = hasBgColor = hasArmedFgColor = hasArmedBgColor = hasMouseDownFgColor = hasMouseDownBgColor = FALSE;
            strncpy(pScheme->schemeName, paramValue, sizeof(pScheme->schemeName));
            pScheme->schemeName[sizeof(pScheme->schemeName) - 1] = 0;
        }
        if (!pScheme) {
            gEngfuncs.Con_Printf("font scheme text file MUST start with a 'SchemeName'\n");
            break;
        }
        if (!stricmp(paramName, "FontName")) {
            strncpy(pScheme->fontName, paramValue, sizeof(pScheme->fontName));
            pScheme->fontName[sizeof(pScheme->fontName) - 1] = 0;
        } else if (!stricmp(paramName, "FontSize")) {
            pScheme->fontSize = atoi(paramValue);
        } else if (!stricmp(paramName, "FontWeight")) {
            pScheme->fontWeight = atoi(paramValue);
        } else if (!stricmp(paramName, "FgColor")) {
            ParseRGBAFromString(pScheme->fgColor, paramValue);
            hasFgColor = TRUE;
        } else if (!stricmp(paramName, "BgColor")) {
            ParseRGBAFromString(pScheme->bgColor, paramValue);
            hasBgColor = TRUE;
        } else if (!stricmp(paramName, "FgColorArmed")) {
            ParseRGBAFromString(pScheme->armedFgColor, paramValue);
            hasArmedFgColor = TRUE;
        } else if (!stricmp(paramName, "BgColorArmed")) {
            ParseRGBAFromString(pScheme->armedBgColor, paramValue);
            hasArmedBgColor = TRUE;
        } else if (!stricmp(paramName, "FgColorMousedown")) {
            ParseRGBAFromString(pScheme->mousedownFgColor, paramValue);
            hasMouseDownFgColor = TRUE;
        } else if (!stricmp(paramName, "BgColorMousedown")) {
            ParseRGBAFromString(pScheme->mousedownBgColor, paramValue);
            hasMouseDownBgColor = TRUE;
        } else if (!stricmp(paramName, "BorderColor")) {
            ParseRGBAFromString(pScheme->borderColor, paramValue);
            hasMouseDownBgColor = TRUE;      /* as in the original */
        }
        pFile = gEngfuncs.COM_ParseFile(pFile, token);   /* get the new token last, so we know if the loop needs to be continued or not */
    }
    return currentScheme;
}

/* 1BB190: CSchemeManager_Construct - loads the schemes from the file for this resolution */
CSchemeManager *CSchemeManager_Construct(CSchemeManager *self, int xRes)
{
    int currentScheme = -1, i, j;
    int *block;
    byte *pFile;
    self->vtbl = CSchemeManager_vtbl;
    self->m_pSchemeList = NULL;
    self->m_iNumSchemes = 0;
    pFile = LoadFileByResolution("", xRes, "_textscheme.txt");
    self->m_xRes = xRes;
    memset(tmpSchemes, 0, sizeof(tmpSchemes));
    if (!pFile) {
        gEngfuncs.Con_DPrintf("Unable to find *_textscheme.txt\n");
    } else {
        currentScheme = ParseSchemes((char *)pFile);
        gEngfuncs.COM_FreeFile(pFile);
    }
    if (currentScheme < 0) {                 /* make sure we have at least 1 valid font */
        currentScheme = 0;
        strcpy(tmpSchemes[0].schemeName, "Default Scheme");
        strcpy(tmpSchemes[0].fontName, "Arial");
        tmpSchemes[0].fontSize = 0;
        SetColor(tmpSchemes[0].fgColor, 255);
        SetColor(tmpSchemes[0].armedFgColor, 255);
        SetColor(tmpSchemes[0].mousedownFgColor, 255);
    }
    /* we have the full list of schemes in the tmpSchemes array now; the copy has its length in front (new[]) */
    self->m_iNumSchemes = currentScheme + 1;
    block = malloc(self->m_iNumSchemes * sizeof(CScheme) + sizeof(int));
    if (block) {
        block[0] = self->m_iNumSchemes;
        self->m_pSchemeList = (CScheme *)(block + 1);
        for (i = 0; i < self->m_iNumSchemes; i++) CScheme_Construct(&self->m_pSchemeList[i]);
    }
    memcpy(self->m_pSchemeList, tmpSchemes, self->m_iNumSchemes * sizeof(CScheme));
    for (i = 0; i < self->m_iNumSchemes; i++) {
        CScheme *scheme = &self->m_pSchemeList[i];
        scheme->font = NULL;
        for (j = 0; j < i; j++) {            /* see if the current font values exist in a previously loaded font */
            const CScheme *other = &self->m_pSchemeList[j];
            if (!stricmp(scheme->fontName, other->fontName) && scheme->fontSize == other->fontSize && scheme->fontWeight == other->fontWeight) {
                scheme->font = other->font;
                scheme->ownFontPointer = FALSE;
            }
        }
        if (!scheme->font) {                 /* the PC makes the font here */
            scheme->font = NULL;
            scheme->ownFontPointer = FALSE;
        }
        /* fix up alpha values; VGUI uses 1-A (A=0 being solid, A=255 transparent) */
        scheme->fgColor[3] = 255 - scheme->fgColor[3];
        scheme->bgColor[3] = 255 - scheme->bgColor[3];
        scheme->armedFgColor[3] = 255 - scheme->armedFgColor[3];
        scheme->armedBgColor[3] = 255 - scheme->armedBgColor[3];
        scheme->mousedownFgColor[3] = 255 - scheme->mousedownFgColor[3];
        scheme->mousedownBgColor[3] = 255 - scheme->mousedownBgColor[3];
    }
    return self;
}

/* 1BB8B0: CSchemeManager_ScalarDeletingDtor */
void *CSchemeManager_ScalarDeletingDtor(CSchemeManager *self, int flags)
{
    CSchemeManager_Destruct(self);
    if (flags & 1) free(self);
    return self;
}

/* 1BB900: CSchemeManager_Destruct */
void CSchemeManager_Destruct(CSchemeManager *self)
{
    self->vtbl = CSchemeManager_vtbl;
    if (self->m_pSchemeList) {
        int *block = (int *)self->m_pSchemeList - 1, i;
        for (i = block[0] - 1; i >= 0; i--) CScheme_Destruct(&self->m_pSchemeList[i]);
        free(block);
    }
    self->m_iNumSchemes = 0;
}

/* 1BB950: CSchemeManager_getSchemeHandle - finds a scheme in the list by name; 0 if it is not there */
int CSchemeManager_getSchemeHandle(CSchemeManager *self, const char *schemeName)
{
    int i;
    for (i = 0; i < self->m_iNumSchemes; i++)
        if (!stricmp(schemeName, self->m_pSchemeList[i].schemeName)) return i;
    return 0;
}
