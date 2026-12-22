/* sequence_w4.c - scripted sequence (.seq) parser of the engine (decompiled from default.xbe, 0x019A80-0x01B8A0) */
#include "engine_w4.h"
#include "sequence_w4.h"

void Sys_Error(const char *fmt, ...);
int isspace(int c); int isalnum(int c);
int sprintf(char *buf, const char *fmt, ...);
char *strchr(const char *s, int c);
char *strncpy(char *d, const char *s, size_t n);
long atol(const char *s); double atof(const char *s);

GLOBAL(sequenceCommandMapping_s, g_sequenceCommandMappingTable[23]); /* 371230 */
GLOBAL(int, g_lineNum);                   /* 371228 */
GLOBAL(char *, g_scan);                   /* 551830 */
GLOBAL(char *, g_lineScan);               /* 551834 */
GLOBAL(char, g_sequenceParseFileName[]);  /* 7D6E20 */

#define NUM_MAPPINGS (sizeof(g_sequenceCommandMappingTable) / sizeof(g_sequenceCommandMappingTable[0]))

/* Q_strncasecmp, inlined by the original */
static int Seq_strncasecmp(const char *s1, const char *s2, int n)
{
    for (;;) {
        int c1 = *s1++, c2 = *s2++;
        if (!n--) return 0;
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z') c1 -= 'a' - 'A';
            if (c2 >= 'a' && c2 <= 'z') c2 -= 'a' - 'A';
            if (c1 != c2) return -1;
        }
        if (!c1) return 0;
    }
}

/* 019A80: Sequence_GetCommandEnumForName (eax = name) */
int Sequence_GetCommandEnumForName(const char *commandName)
{
    for (int i = 0; i < 23; i++)
        if (!Seq_strncasecmp(commandName, g_sequenceCommandMappingTable[i].commandName, 99999))
            return g_sequenceCommandMappingTable[i].commandEnum;
    return SEQUENCE_COMMAND_ERROR;
}

/* 019E90: Sequence_SkipWhitespace - returns whether a newline was passed */
int Sequence_SkipWhitespace(void)
{
    int newLine = 0;
    while (isspace(*g_scan)) {
        if (*g_scan == '\n') { g_lineNum++; g_lineScan = g_scan + 1; newLine = 1; }
        g_scan++;
    }
    return newLine;
}

/* 019EF0: Sequence_IsSymbol (al = ch) */
int Sequence_IsSymbol(char ch)
{
    switch (ch) {
    case '"': case '#': case '$': case '%': case ',': case '=': case '@': case '{': case '}': return 1;
    default: return 0;
    }
}

static int Sequence_IsNameValueChar(char ch)
{
    return isalnum(ch) || ch == '.' || ch == '-' || ch == '_' || ch == '/' || ch == '\\';
}

/* 019F80: Sequence_GetNameValueString (eax = token) */
void Sequence_GetNameValueString(char *token)
{
    Sequence_SkipWhitespace();
    if (!Sequence_IsNameValueChar(*g_scan)) {
        if (*g_scan == '#' || *g_scan == '$')
            Sys_Error("Parsing error on line %d of %s.seq: cannot have more than one '%c' per line; '%c' must be at the beginning of the line ONLY\n",
                      g_lineNum, g_sequenceParseFileName, *g_scan, *g_scan);
        else
            Sys_Error("Parsing error on line %d of %s.seq: expected name/value, found illegal character '%c'\n",
                      g_lineNum, g_sequenceParseFileName, *g_scan);
    }
    while (Sequence_IsNameValueChar(*g_scan)) *token++ = *g_scan++;
    *token = 0;
}

/* 01A060: Sequence_GetToken (esi = token) */
void Sequence_GetToken(char *token)
{
    Sequence_SkipWhitespace();
    if (Sequence_IsNameValueChar(*g_scan)) { Sequence_GetNameValueString(token); return; }
    if (Sequence_IsSymbol(*g_scan)) { sprintf(token, "%c", *g_scan); g_scan++; return; }
    Sys_Error("Parsing error on line %d of %s.seq: expected token, found '%c' instead\n", g_lineNum, g_sequenceParseFileName, *g_scan);
}

/* 01A0F0: Sequence_GetLine (eax = maxLen) */
void Sequence_GetLine(char *line, int maxLen)
{
    Sequence_SkipWhitespace();
    char *eol = strchr(g_scan, '\n');
    if (!eol) Sys_Error("Syntax Error on line %d of %s.seq: expected sentence definition or '}', found End-Of-File!\n", g_lineNum, g_sequenceParseFileName);
    int lineLen = eol - g_scan;
    if (lineLen >= maxLen)
        Sys_Error("Syntax Error on line %d of %s.seq: line was too long (was %d chars; max is %d chars)\n", g_lineNum, g_sequenceParseFileName, lineLen, maxLen - 1);
    strncpy(line, g_scan, lineLen);
    g_scan = eol;
    line[lineLen] = 0;
}

/* 01A180: Sequence_StripComments (eax = buffer, ecx = pBufSize) - removes // and C comments in place, keeping the
 * line breaks inside C comments */
void Sequence_StripComments(char *buffer, int *pBufSize)
{
    char *eof = buffer + *pBufSize, *in = buffer, *out = buffer;
    while (in < eof && *in) {
        if (*in == '/') {
            if (in[1] == '/') {
                while (*in && *in != '\n' && *in != '\r') in++;
                continue;
            }
            if (in[1] == '*') {
                in += 2;
                while (*in && in[1]) {
                    if (*in == '*' && in[1] == '/') { in += 2; break; }
                    if (*in == '\n' || *in == '\r') *out++ = *in;
                    in++;
                }
                continue;
            }
        }
        *out++ = *in++;
    }
    *out = 0;
}

/* 01A200: Sequence_ReadInt */
int Sequence_ReadInt(void)
{
    char str[256];
    Sequence_SkipWhitespace();
    Sequence_GetNameValueString(str);
    return atol(str);
}

/* 01A240: Sequence_ReadFloat (untested: returns in st0; checked through its callers) */
double Sequence_ReadFloat(void)
{
    char str[256];
    Sequence_SkipWhitespace();
    Sequence_GetNameValueString(str);
    return atof(str);
}

/* 01A280: Sequence_ReadQuotedString (eax = dest) */
void Sequence_ReadQuotedString(char *dest)
{
    Sequence_SkipWhitespace();
    char ch = *g_scan;
    if (!ch || (g_scan++, ch != '"'))
        Sys_Error("Parsing error on or before line %d of %s.seq: expected quote (\"), found '%c' instead\n", g_lineNum, g_sequenceParseFileName, ch);
    for (ch = *g_scan; ch && ch != '"'; ch = *g_scan) {
        if (ch == '\n') g_lineNum++;
        g_scan++;
        *dest++ = ch;
    }
    *dest = 0;
    g_scan++;
}

/* 01A300: Sequence_IsCommandAModifier (edx = commandEnum) */
int Sequence_IsCommandAModifier(int commandEnum)
{
    for (int i = 0; i < 23; i++)
        if (g_sequenceCommandMappingTable[i].commandEnum == commandEnum)
            return g_sequenceCommandMappingTable[i].commandType == SEQUENCE_TYPE_MODIFIER;
    Sys_Error("Internal error caused by line %d of %s.seq: unknown command enum = %d\n", g_lineNum, g_sequenceParseFileName, commandEnum);
    return 0;
}
