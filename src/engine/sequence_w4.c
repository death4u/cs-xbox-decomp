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

/* copy of a string in malloc'ed memory, NULL for NULL or "" (0C91D0 in the original, eax = string; also inlined) */
static char *Seq_CopyString(const char *s)
{
    if (!s) return 0;
    size_t len = strlen(s);
    if (!len) return 0;
    char *d = malloc(len + 1);
    if (!d) return 0;
    for (size_t i = 0; i <= len; i++) d[i] = s[i];
    return d;
}

/* 019B20: Sequence_ResetDefaults (esi = destination, edi = source) */
void Sequence_ResetDefaults(sequenceCommandLine_s *destination, sequenceCommandLine_s *source)
{
    if (!source) {
        destination->clientMessage.r1 = destination->clientMessage.g1 = destination->clientMessage.b1 = destination->clientMessage.a1 = 255;
        destination->clientMessage.r2 = destination->clientMessage.g2 = destination->clientMessage.b2 = destination->clientMessage.a2 = 255;
        destination->clientMessage.x = 0.5f;
        destination->clientMessage.y = 0.5f;
        destination->clientMessage.effect = 0;
        destination->clientMessage.pName = 0;
        destination->clientMessage.pMessage = 0;
        destination->textChannel = 0;
        destination->delay = 0;
        destination->repeatCount = 0;
        destination->nextCommandLine = 0;
        destination->soundFileName = 0;
        destination->speakerName = 0;
        destination->listenerName = 0;
        destination->clientMessage.fadein = 0.2f;
        destination->clientMessage.fadeout = 0.2f;
        destination->clientMessage.holdtime = 1.6f;
        destination->clientMessage.fxtime = 1.0f;
        return;
    }
    destination->clientMessage.effect = source->clientMessage.effect;
    destination->clientMessage.r1 = source->clientMessage.r1; destination->clientMessage.g1 = source->clientMessage.g1;
    destination->clientMessage.b1 = source->clientMessage.b1; destination->clientMessage.a1 = source->clientMessage.a1;
    destination->clientMessage.r2 = source->clientMessage.r2; destination->clientMessage.g2 = source->clientMessage.g2;
    destination->clientMessage.b2 = source->clientMessage.b2; destination->clientMessage.a2 = source->clientMessage.a2;
    destination->clientMessage.x = source->clientMessage.x;
    destination->clientMessage.y = source->clientMessage.y;
    destination->clientMessage.fadein = source->clientMessage.fadein;
    destination->clientMessage.fadeout = source->clientMessage.fadeout;
    destination->clientMessage.holdtime = source->clientMessage.holdtime;
    destination->clientMessage.fxtime = source->clientMessage.fxtime;
    destination->clientMessage.pName = 0;
    destination->clientMessage.pMessage = 0;
    destination->textChannel = source->textChannel;
    destination->delay = source->delay;
    destination->repeatCount = source->repeatCount;
    destination->nextCommandLine = 0;
    destination->soundFileName = 0;
    if (destination->speakerName) free(destination->speakerName);
    destination->speakerName = Seq_CopyString(source->speakerName);
    if (destination->listenerName) free(destination->listenerName);
    destination->listenerName = Seq_CopyString(source->listenerName);
}

/* 019C40: Sequence_WriteDefaults (esi = source, edi = destination) - copies the fields the source's modifiers set */
void Sequence_WriteDefaults(sequenceCommandLine_s *source, sequenceCommandLine_s *destination)
{
    if (!destination) Sys_Error("Attempt to bake defaults into a non-existant command.");
    if (!source) Sys_Error("Attempt to bake defaults from a non-existant command.");
    int bits = source->modifierBitField;
    if (bits & SEQUENCE_MODIFIER_EFFECT_BIT) destination->clientMessage.effect = source->clientMessage.effect;
    if (bits & SEQUENCE_MODIFIER_COLOR_BIT) {
        destination->clientMessage.r1 = source->clientMessage.r1; destination->clientMessage.g1 = source->clientMessage.g1;
        destination->clientMessage.b1 = source->clientMessage.b1; destination->clientMessage.a1 = source->clientMessage.a1;
    }
    if (bits & SEQUENCE_MODIFIER_COLOR2_BIT) {
        destination->clientMessage.r2 = source->clientMessage.r2; destination->clientMessage.g2 = source->clientMessage.g2;
        destination->clientMessage.b2 = source->clientMessage.b2; destination->clientMessage.a2 = source->clientMessage.a2;
    }
    if (bits & SEQUENCE_MODIFIER_POSITION_BIT) { destination->clientMessage.x = source->clientMessage.x; destination->clientMessage.y = source->clientMessage.y; }
    if (bits & SEQUENCE_MODIFIER_FADEIN_BIT) destination->clientMessage.fadein = source->clientMessage.fadein;
    if (bits & SEQUENCE_MODIFIER_FADEOUT_BIT) destination->clientMessage.fadeout = source->clientMessage.fadeout;
    if (bits & SEQUENCE_MODIFIER_HOLDTIME_BIT) destination->clientMessage.holdtime = source->clientMessage.holdtime;
    if (bits & SEQUENCE_MODIFIER_FXTIME_BIT) destination->clientMessage.fxtime = source->clientMessage.fxtime;
    if (bits & SEQUENCE_MODIFIER_TEXTCHANNEL_BIT) destination->textChannel = source->textChannel;
    if (bits & SEQUENCE_MODIFIER_SPEAKER_BIT) {
        if (destination->speakerName) free(destination->speakerName);
        destination->speakerName = Seq_CopyString(source->speakerName);
    }
    if (bits & SEQUENCE_MODIFIER_LISTENER_BIT) {
        if (destination->listenerName) free(destination->listenerName);
        destination->listenerName = Seq_CopyString(source->listenerName);
    }
}

/* 019D50: Sequence_BakeDefaults (ebx = destination) */
void Sequence_BakeDefaults(sequenceCommandLine_s *destination, sequenceCommandLine_s *source)
{
    if (!destination) Sys_Error("Attempt to bake defaults into a non-existant command.");
    if (!source) Sys_Error("Attempt to bake defaults from a non-existant command.");
    destination->clientMessage.effect = source->clientMessage.effect;
    destination->clientMessage.r1 = source->clientMessage.r1; destination->clientMessage.g1 = source->clientMessage.g1;
    destination->clientMessage.b1 = source->clientMessage.b1; destination->clientMessage.a1 = source->clientMessage.a1;
    destination->clientMessage.r2 = source->clientMessage.r2; destination->clientMessage.g2 = source->clientMessage.g2;
    destination->clientMessage.b2 = source->clientMessage.b2; destination->clientMessage.a2 = source->clientMessage.a2;
    destination->clientMessage.x = source->clientMessage.x;
    destination->clientMessage.y = source->clientMessage.y;
    destination->clientMessage.fadein = source->clientMessage.fadein;
    destination->clientMessage.fadeout = source->clientMessage.fadeout;
    destination->clientMessage.holdtime = source->clientMessage.holdtime;
    destination->clientMessage.fxtime = source->clientMessage.fxtime;
    destination->textChannel = source->textChannel;
    if (destination->speakerName) free(destination->speakerName);
    destination->speakerName = Seq_CopyString(source->speakerName);
    if (destination->listenerName) free(destination->listenerName);
    destination->listenerName = Seq_CopyString(source->listenerName);
}

static void Sequence_ReadString(char *dest)
{
    Sequence_SkipWhitespace();
    Sequence_GetNameValueString(dest);
}

/* 01A350: Sequence_ReadCommandData (esi = commandLine) */
void Sequence_ReadCommandData(int commandEnum, sequenceCommandLine_s *commandLine)
{
    char temp[1024];
    switch (commandEnum) {
    case SEQUENCE_COMMAND_PAUSE: commandLine->delay = Sequence_ReadFloat(); break;
    case SEQUENCE_COMMAND_FIRETARGETS: Sequence_ReadQuotedString(temp); commandLine->fireTargetNames = Seq_CopyString(temp); break;
    case SEQUENCE_COMMAND_KILLTARGETS: Sequence_ReadQuotedString(temp); commandLine->killTargetNames = Seq_CopyString(temp); break;
    case SEQUENCE_COMMAND_TEXT: Sequence_ReadQuotedString(temp); commandLine->clientMessage.pMessage = Seq_CopyString(temp); break;
    case SEQUENCE_COMMAND_SOUND: Sequence_ReadString(temp); commandLine->soundFileName = Seq_CopyString(temp); break;
    case SEQUENCE_COMMAND_GOSUB: Sequence_ReadString(temp); commandLine->clientMessage.pName = Seq_CopyString(temp); break;
    case SEQUENCE_COMMAND_SENTENCE: Sequence_ReadString(temp); commandLine->sentenceName = Seq_CopyString(temp); break;
    case SEQUENCE_COMMAND_REPEAT: commandLine->repeatCount = Sequence_ReadInt(); break;
    case SEQUENCE_MODIFIER_EFFECT:
        commandLine->clientMessage.effect = Sequence_ReadInt();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_EFFECT_BIT; break;
    case SEQUENCE_MODIFIER_POSITION:
        commandLine->clientMessage.x = Sequence_ReadFloat();
        commandLine->clientMessage.y = Sequence_ReadFloat();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_POSITION_BIT; break;
    case SEQUENCE_MODIFIER_COLOR:
        commandLine->clientMessage.r1 = Sequence_ReadInt();
        commandLine->clientMessage.g1 = Sequence_ReadInt();
        commandLine->clientMessage.b1 = Sequence_ReadInt();
        commandLine->clientMessage.a1 = 255;
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_COLOR_BIT; break;
    case SEQUENCE_MODIFIER_COLOR2:
        commandLine->clientMessage.r2 = Sequence_ReadInt();
        commandLine->clientMessage.g2 = Sequence_ReadInt();
        commandLine->clientMessage.b2 = Sequence_ReadInt();
        commandLine->clientMessage.a2 = 255;
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_COLOR2_BIT; break;
    case SEQUENCE_MODIFIER_FADEIN:
        commandLine->clientMessage.fadein = Sequence_ReadFloat();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_FADEIN_BIT; break;
    case SEQUENCE_MODIFIER_FADEOUT:
        commandLine->clientMessage.fadeout = Sequence_ReadFloat();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_FADEOUT_BIT; break;
    case SEQUENCE_MODIFIER_HOLDTIME:
        commandLine->clientMessage.holdtime = Sequence_ReadFloat();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_HOLDTIME_BIT; break;
    case SEQUENCE_MODIFIER_FXTIME:
        commandLine->clientMessage.fxtime = Sequence_ReadFloat();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_FXTIME_BIT; break;
    case SEQUENCE_MODIFIER_SPEAKER:
        Sequence_ReadString(temp); commandLine->speakerName = Seq_CopyString(temp);
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_SPEAKER_BIT; break;
    case SEQUENCE_MODIFIER_LISTENER:
        Sequence_ReadString(temp); commandLine->listenerName = Seq_CopyString(temp);
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_LISTENER_BIT; break;
    case SEQUENCE_MODIFIER_TEXTCHANNEL:
        commandLine->textChannel = Sequence_ReadInt();
        commandLine->modifierBitField |= SEQUENCE_MODIFIER_TEXTCHANNEL_BIT; break;
    default:
        Sys_Error("Internal error caused by line %d of %s.seq: unknown command enum = %d\n", g_lineNum, g_sequenceParseFileName, commandEnum);
    }
}

GLOBAL(sequenceCommandLine_s, g_blockScopeDefaults); /* 7D6D60 */
GLOBAL(sequenceCommandLine_s, g_fileScopeDefaults);  /* 7D6DC0 */

/* Sequence_GetSymbol, inlined by the original */
static char Sequence_GetSymbol(void)
{
    Sequence_SkipWhitespace();
    char ch = *g_scan;
    if (ch) g_scan++;
    return ch;
}

/* Sequence_ConfirmCarriageReturnOrSymbol, inlined by the original */
static int Sequence_ConfirmCarriageReturnOrSymbol(char symbol)
{
    if (Sequence_SkipWhitespace()) return 1;
    return *g_scan == symbol;
}

/* 01A6F0: Sequence_ParseModifier - "$name = value(s)", returns the delimiter after it */
char Sequence_ParseModifier(sequenceCommandLine_s *defaults)
{
    char modifierName[256];
    Sequence_GetNameValueString(modifierName);
    int modifierEnum = Sequence_GetCommandEnumForName(modifierName);
    if (modifierEnum == SEQUENCE_COMMAND_ERROR)
        Sys_Error("Parsing error on line %d of %s.seq: unknown modifier \"%s\"\n", g_lineNum, g_sequenceParseFileName, modifierName);
    if (!Sequence_IsCommandAModifier(modifierEnum))
        Sys_Error("Parsing error on line %d of %s.seq: \"%s\" is a #command, not a $modifier\n", g_lineNum, g_sequenceParseFileName, modifierName);
    char delimiter = Sequence_GetSymbol();
    if (delimiter != '=')
        Sys_Error("Parsing error on or after line %d of %s.seq: after modifier \"%s\", expected '=', found '%c'\n", g_lineNum, g_sequenceParseFileName, modifierName, delimiter);
    Sequence_ReadCommandData(modifierEnum, defaults);
    if (!Sequence_ConfirmCarriageReturnOrSymbol(','))
        Sys_Error("Parsing error on line %d of %s.seq: after value(s) for modifier \"%s\", expected ',' or End-Of-Line; found '%c'\n", g_lineNum, g_sequenceParseFileName, modifierName, *g_scan);
    return Sequence_GetSymbol();
}

static sequenceCommandLine_s *Sequence_NewCommandLine(int commandType)
{
    sequenceCommandLine_s *cl = malloc(sizeof(sequenceCommandLine_s));
    unsigned int *p = (unsigned int *)cl;
    for (int i = 0; i < 0x17; i++) p[i] = 0;
    cl->commandType = commandType;
    return cl;
}

static void Sequence_AppendCommandLine(sequenceEntry_s *entry, sequenceCommandLine_s *cl)
{
    sequenceCommandLine_s *last = entry->firstCommand;
    if (!last) entry->firstCommand = cl;
    else { while (last->nextCommandLine) last = last->nextCommandLine; last->nextCommandLine = cl; }
    cl->nextCommandLine = 0;
}

/* 01A830: Sequence_ParseModifierLine (ebx = entry) - modifierType 0 sets the file scope defaults, 1 adds a modifier
 * command to the entry (any other value never returns).  Returns the last delimiter. */
char Sequence_ParseModifierLine(sequenceEntry_s *entry, int modifierType)
{
    char delimiter = ',';
    while (delimiter == ',') {
        if (modifierType == 0) delimiter = Sequence_ParseModifier(&g_fileScopeDefaults);
        else if (modifierType == 1) {
            sequenceCommandLine_s *cl = Sequence_NewCommandLine(SEQUENCE_COMMAND_MODIFIER);
            Sequence_AppendCommandLine(entry, cl);
            delimiter = Sequence_ParseModifier(cl);
        }
    }
    return delimiter;
}

/* 01A8B0: Sequence_ParseCommand (ecx = newCommandLine) - "name = value(s)"; a modifier given in a command line becomes
 * a post-modifier command appended after it.  Returns the delimiter after it. */
char Sequence_ParseCommand(sequenceCommandLine_s *newCommandLine)
{
    char commandName[256];
    Sequence_GetNameValueString(commandName);
    int commandEnum = Sequence_GetCommandEnumForName(commandName);
    if (commandEnum == SEQUENCE_COMMAND_ERROR)
        Sys_Error("Parsing error on line %d of %s.seq: unknown command \"%s\"\n", g_lineNum, g_sequenceParseFileName, commandName);
    else if (Sequence_IsCommandAModifier(commandEnum)) {
        sequenceCommandLine_s *modifier = Sequence_NewCommandLine(SEQUENCE_COMMAND_POSTMODIFIER);
        while (newCommandLine->nextCommandLine) newCommandLine = newCommandLine->nextCommandLine;
        newCommandLine->nextCommandLine = modifier;
        newCommandLine = modifier;
    }
    char delimiter = Sequence_GetSymbol();
    if (delimiter != '=')
        Sys_Error("Parsing error on or before line %d of %s.seq: after command \"%s\", expected '=', found '%c'\n", g_lineNum, g_sequenceParseFileName, commandName, delimiter);
    Sequence_ReadCommandData(commandEnum, newCommandLine);
    return Sequence_GetSymbol();
}

/* 01A9D0: Sequence_ParseCommandLine (ebx = entry) - "#command = value, command = value ..." */
char Sequence_ParseCommandLine(sequenceEntry_s *entry)
{
    sequenceCommandLine_s *cl = malloc(sizeof(sequenceCommandLine_s));
    unsigned int *p = (unsigned int *)cl;
    for (int i = 0; i < 0x17; i++) p[i] = 0;
    Sequence_ResetDefaults(cl, &g_blockScopeDefaults);
    Sequence_AppendCommandLine(entry, cl);
    char delimiter;
    while ((delimiter = Sequence_ParseCommand(cl)) == ',') ;
    return delimiter;
}

/* 01AA30: Sequence_ParseMacro - "%entryname, command = value ...": a command line (type left 0) whose pName names the
 * entry to run */
char Sequence_ParseMacro(sequenceEntry_s *entry)
{
    char temp[1024];
    sequenceCommandLine_s *cl = malloc(sizeof(sequenceCommandLine_s));
    unsigned int *p = (unsigned int *)cl;
    for (int i = 0; i < 0x17; i++) p[i] = 0;
    Sequence_ResetDefaults(cl, &g_blockScopeDefaults);
    Sequence_AppendCommandLine(entry, cl);
    Sequence_ReadString(temp);
    cl->clientMessage.pName = Seq_CopyString(temp);
    char delimiter = Sequence_GetSymbol();
    while (delimiter == ',') delimiter = Sequence_ParseCommand(cl);
    return delimiter;
}

/* 01AB60: Sequence_IsEntrySafe (eax = entry) - an infinite repeat needs some delay before it */
int Sequence_IsEntrySafe(sequenceEntry_s *entry)
{
    xreal accumDelay = 0.0f;
    for (sequenceCommandLine_s *cl = entry->firstCommand; cl; cl = cl->nextCommandLine) {
        accumDelay += cl->delay;
        if (cl->repeatCount < 0 && accumDelay <= 0.0f) return 0;
    }
    return 1;
}

/* 01ABA0: Sequence_CreateDefaultsCommand (ebx = entry) - appends a setdefaults command carrying the file scope defaults */
void Sequence_CreateDefaultsCommand(sequenceEntry_s *entry)
{
    sequenceCommandLine_s *cl = malloc(sizeof(sequenceCommandLine_s));
    unsigned int *p = (unsigned int *)cl;
    for (int i = 0; i < 0x17; i++) p[i] = 0;
    Sequence_ResetDefaults(cl, &g_fileScopeDefaults);
    cl->commandType = SEQUENCE_COMMAND_SETDEFAULTS;
    cl->modifierBitField = 0xFF;
    Sequence_AppendCommandLine(entry, cl);
}

GLOBAL(sequenceEntry_s *, g_sequenceList); /* 551838 */
GLOBAL(qboolean, g_isGlobalSequence);     /* 551840: entries parsed now survive level changes */

/* 01AC10: Sequence_ParseEntry - "%name { lines }" */
char Sequence_ParseEntry(void)
{
    char token[256];
    Sequence_GetNameValueString(token);
    char symbol = Sequence_GetSymbol();
    if (symbol != '{')
        Sys_Error("Parsing error on line %d of %s.seq: expected '{' to start a\n new entry block; found '%c' instead!", g_lineNum, g_sequenceParseFileName, symbol);
    sequenceEntry_s *entry = malloc(sizeof(sequenceEntry_s));
    Sequence_ResetDefaults(&g_blockScopeDefaults, &g_fileScopeDefaults);
    entry->entryName = Seq_CopyString(token);
    entry->fileName = Seq_CopyString(g_sequenceParseFileName);
    entry->isGlobal = g_isGlobalSequence;
    entry->firstCommand = 0;
    Sequence_CreateDefaultsCommand(entry);
    symbol = Sequence_GetSymbol();
    while (symbol != '}') {
        switch (symbol) {
        case '$': symbol = Sequence_ParseModifierLine(entry, SEQUENCE_TYPE_MODIFIER); break;
        case '#': symbol = Sequence_ParseCommandLine(entry); break;
        case '@': symbol = Sequence_ParseMacro(entry); break;
        default:
            Sys_Error("Parsing error on line %d of %s.seq: line must begin with either '#' (command) or '$' (modifier); found '%c'\n", g_lineNum, g_sequenceParseFileName, symbol);
        }
    }
    if (!Sequence_IsEntrySafe(entry))
        Sys_Error("Logic error in file %s.seq before line %d: execution of entry \"%%%s\" would cause an infinite loop!", g_sequenceParseFileName, g_lineNum, entry->entryName);
    entry->nextEntry = g_sequenceList;
    g_sequenceList = entry;
    return Sequence_GetSymbol();
}

int stricmp(const char *a, const char *b);
int RandomLong(int lo, int hi);           /* 07AB40 */
GLOBAL(sentenceGroupEntry_s *, g_sentenceGroupList); /* 55183C */
typedef void (*seqhook_t)(void *, void *, void *);
GLOBAL(seqhook_t, g_pfnSequenceHook); /* 378668: called with the addresses of PickSentence's
                                                                 arguments; a no-op (1141E0) in this build */

/* 01AE20: Sequence_FindSentenceGroup (edi = groupName) */
sentenceGroupEntry_s *Sequence_FindSentenceGroup(const char *groupName)
{
    for (sentenceGroupEntry_s *g = g_sentenceGroupList; g; g = g->nextEntry)
        if (!stricmp(g->groupName, groupName)) return g;
    return 0;
}

/* 01AE50: Sequence_GetSentenceByIndex (eax = index) - index counts through all groups */
sentenceEntry_s *Sequence_GetSentenceByIndex(unsigned int index)
{
    unsigned int start = 0;
    for (sentenceGroupEntry_s *g = g_sentenceGroupList; g; g = g->nextEntry) {
        unsigned int end = start + g->numSentences;
        if (index < end) {
            sentenceEntry_s *s = g->firstSentence;
            for (unsigned int i = start; i < index; i++) s = s->nextEntry;
            return s;
        }
        start = end;
    }
    return 0;
}

/* 01AE90: Sequence_PickSentence - a random sentence of the group */
sentenceEntry_s *Sequence_PickSentence(const char *groupName, int pickMethod, int *picked)
{
    sentenceEntry_s *sentence = 0;
    int pick = 0;
    sentenceGroupEntry_s *group = Sequence_FindSentenceGroup(groupName);
    g_pfnSequenceHook(&groupName, &pickMethod, &picked);
    if (group) {
        pick = RandomLong(0, group->numSentences - 1);
        sentence = group->firstSentence;
        for (unsigned int i = pick; i; i--) sentence = sentence->nextEntry;
    }
    if (picked) *picked = pick;
    return sentence;
}

/* 01AEF0: Sequence_AddSentenceGroup (eax = groupName) - a new empty group at the end of the list */
sentenceGroupEntry_s *Sequence_AddSentenceGroup(const char *groupName)
{
    sentenceGroupEntry_s *last = g_sentenceGroupList;
    sentenceGroupEntry_s *group = malloc(sizeof(sentenceGroupEntry_s));
    group->groupName = Seq_CopyString(groupName);
    group->numSentences = 0;
    group->firstSentence = 0;
    group->nextEntry = 0;
    if (!last) { g_sentenceGroupList = group; return group; }
    while (last->nextEntry) last = last->nextEntry;
    last->nextEntry = group;
    return group;
}

int isalpha(int c);
GLOBAL(unsigned int, g_nonGlobalSentences); /* 551844: sentence counter, the index of the next sentence */

/* 01AF80: Sequence_AddSentenceToGroup (ecx = groupName, eax = data) */
void Sequence_AddSentenceToGroup(const char *groupName, const char *data)
{
    sentenceGroupEntry_s *group = Sequence_FindSentenceGroup(groupName);
    if (!group && !(group = Sequence_AddSentenceGroup(groupName)))
        Sys_Error("Unable to allocate sentence group %s at line %d in file %s.seq", groupName, g_lineNum, g_sequenceParseFileName);
    sentenceEntry_s *entry = malloc(sizeof(sentenceEntry_s));
    entry->data = Seq_CopyString(data);
    entry->isGlobal = g_isGlobalSequence;
    entry->index = g_nonGlobalSentences++;
    entry->nextEntry = 0;
    group->numSentences++;
    sentenceEntry_s *last = group->firstSentence;
    if (!last) { group->firstSentence = entry; return; }
    while (last->nextEntry) last = last->nextEntry;
    last->nextEntry = entry;
}

/* 01B060: Sequence_ParseSentenceLine - "NAME3 sentence data" adds the sentence to group NAME; returns 1 at the '}' */
int Sequence_ParseSentenceLine(void)
{
    char fullName[64], groupName[64], data[1024];
    Sequence_GetToken(fullName);
    if (fullName[0] == '}') return 1;
    char *p = fullName + strlen(fullName) - 1;
    while (!isalpha(*p) && *p != '_') p--;
    p++;
    if (p && *p) *p = 0;
    for (int i = 0; (groupName[i] = fullName[i]); i++) ;
    Sequence_GetLine(data, sizeof(data));
    char *last = data + strlen(data) - 1;
    if (*last == '\n' || *last == '\r') *last = 0;
    Sequence_AddSentenceToGroup(groupName, data);
    return 0;
}

/* 01B160: Sequence_ParseSentenceBlock - "{ lines }", returns the symbol after it */
char Sequence_ParseSentenceBlock(void)
{
    char symbol = Sequence_GetSymbol();
    if (symbol != '{')
        Sys_Error("Parsing error on line %d of %s.seq: expected '{' to start a\n new sentence block; found '%c' instead!", g_lineNum, g_sequenceParseFileName, symbol);
    while (!Sequence_ParseSentenceLine()) ;
    return Sequence_GetSymbol();
}

/* 01B1D0: Sequence_ParseGlobalDataBlock - "!Sentences { ... }", returns the symbol after it */
char Sequence_ParseGlobalDataBlock(void)
{
    char token[256];
    Sequence_GetNameValueString(token);
    if (!stricmp(token, "Sentences")) return Sequence_ParseSentenceBlock();
    Sys_Error("Syntax error in file %s.seq on line %d: found global data block symbol '!' with unknown data type \"%s\"", g_sequenceParseFileName, g_lineNum, token);
    return 0;
}

/* 01B250: Sequence_GetEntryForName (ecx = entryName) */
sequenceEntry_s *Sequence_GetEntryForName(const char *entryName)
{
    for (sequenceEntry_s *e = g_sequenceList; e; e = e->nextEntry)
        if (!Seq_strncasecmp(entryName, e->entryName, 99999)) return e;
    return 0;
}

/* 01B2C0: Sequence_CopyCommand - a deep copy (strings duplicated), unlinked */
sequenceCommandLine_s *Sequence_CopyCommand(sequenceCommandLine_s *commandOrig)
{
    sequenceCommandLine_s *c = malloc(sizeof(sequenceCommandLine_s));
    unsigned int *p = (unsigned int *)c;
    for (int i = 0; i < 0x17; i++) p[i] = 0;
    c->nextCommandLine = 0;
    c->commandType = commandOrig->commandType;
    c->modifierBitField = commandOrig->modifierBitField;
    c->repeatCount = commandOrig->repeatCount;
    c->delay = commandOrig->delay;
    c->textChannel = commandOrig->textChannel;
    c->fireTargetNames = Seq_CopyString(commandOrig->fireTargetNames);
    c->killTargetNames = Seq_CopyString(commandOrig->killTargetNames);
    c->listenerName = Seq_CopyString(commandOrig->listenerName);
    c->sentenceName = Seq_CopyString(commandOrig->sentenceName);
    c->soundFileName = Seq_CopyString(commandOrig->soundFileName);
    c->speakerName = Seq_CopyString(commandOrig->speakerName);
    c->clientMessage.effect = commandOrig->clientMessage.effect;
    c->clientMessage.r1 = commandOrig->clientMessage.r1; c->clientMessage.g1 = commandOrig->clientMessage.g1;
    c->clientMessage.b1 = commandOrig->clientMessage.b1; c->clientMessage.a1 = commandOrig->clientMessage.a1;
    c->clientMessage.r2 = commandOrig->clientMessage.r2; c->clientMessage.g2 = commandOrig->clientMessage.g2;
    c->clientMessage.b2 = commandOrig->clientMessage.b2; c->clientMessage.a2 = commandOrig->clientMessage.a2;
    c->clientMessage.fadein = commandOrig->clientMessage.fadein;
    c->clientMessage.fadeout = commandOrig->clientMessage.fadeout;
    c->clientMessage.holdtime = commandOrig->clientMessage.holdtime;
    c->clientMessage.fxtime = commandOrig->clientMessage.fxtime;
    c->clientMessage.x = commandOrig->clientMessage.x;
    c->clientMessage.y = commandOrig->clientMessage.y;
    c->clientMessage.pMessage = Seq_CopyString(commandOrig->clientMessage.pMessage);
    c->clientMessage.pName = Seq_CopyString(commandOrig->clientMessage.pName);
    return c;
}

/* 01B590: Sequence_CopyCommandList (eax = list) - copies of all but the setdefaults commands */
sequenceCommandLine_s *Sequence_CopyCommandList(sequenceCommandLine_s *list)
{
    sequenceCommandLine_s *first = 0, *prev = 0;
    for (; list; list = list->nextCommandLine) {
        if (list->commandType == SEQUENCE_COMMAND_SETDEFAULTS) continue;
        sequenceCommandLine_s *copy = Sequence_CopyCommand(list);
        if (prev) prev->nextCommandLine = copy;
        else first = copy;
        prev = copy;
    }
    return first;
}

/* 01B5D0: Sequence_ExpandGosubsForEntry - splices copies of the gosub'ed entries in; returns 1 if there were none */
int Sequence_ExpandGosubsForEntry(sequenceEntry_s *entry)
{
    int foundGosubs = 0;
    for (sequenceCommandLine_s *cmd = entry->firstCommand; cmd; cmd = cmd->nextCommandLine) {
        if (!cmd->clientMessage.pName) continue;
        if (!stricmp(cmd->clientMessage.pName, entry->entryName))
            Sys_Error("Error in %s.seq: entry \"%s\" gosubs itself!\n", entry->fileName, entry->entryName);
        const char *gosubName = cmd->clientMessage.pName;
        sequenceEntry_s *gosubEntry = Sequence_GetEntryForName(gosubName);
        if (!gosubEntry)
            Sys_Error("Error in %s.seq: Gosub in entry \"%s\" specified unknown entry \"%s\"\n", entry->fileName, entry->entryName, gosubName);
        foundGosubs = 1;
        sequenceCommandLine_s *copyList = Sequence_CopyCommandList(gosubEntry->firstCommand);
        if (copyList) {
            sequenceCommandLine_s *last = copyList;
            while (last->nextCommandLine) last = last->nextCommandLine;
            last->nextCommandLine = cmd->nextCommandLine;
            cmd->nextCommandLine = copyList;
            free((void *)cmd->clientMessage.pName);
            cmd->clientMessage.pName = 0;
            cmd = last;
        } else {
            free((void *)cmd->clientMessage.pName);
            cmd->clientMessage.pName = 0;
        }
    }
    return !foundGosubs;
}

/* 01B6B0: Sequence_ExpandAllGosubs - until no entry has gosubs left */
void Sequence_ExpandAllGosubs(void)
{
    int isComplete;
    if (!g_sequenceList) return;
    do {
        isComplete = 1;
        for (sequenceEntry_s *e = g_sequenceList; e; e = e->nextEntry)
            if (!Sequence_ExpandGosubsForEntry(e)) isComplete = 0;
    } while (!isComplete && g_sequenceList);
}

/* 01B6E0: Sequence_FlattenEntry (eax = entry) - bakes the running defaults into every command: setdefaults commands
 * (turned into noops) and modifiers update the block defaults, post-modifiers update the last command */
void Sequence_FlattenEntry(sequenceEntry_s *entry)
{
    sequenceCommandLine_s *lastCommand = 0;   /* the original leaves this uninitialised (first command is setdefaults) */
    for (sequenceCommandLine_s *cmd = entry->firstCommand; cmd; cmd = cmd->nextCommandLine) {
        switch (cmd->commandType) {
        case SEQUENCE_COMMAND_SETDEFAULTS:
            Sequence_WriteDefaults(cmd, &g_blockScopeDefaults);
            cmd->commandType = SEQUENCE_COMMAND_NOOP;
            break;
        case SEQUENCE_COMMAND_MODIFIER: Sequence_WriteDefaults(cmd, &g_blockScopeDefaults); break;
        case SEQUENCE_COMMAND_POSTMODIFIER: Sequence_WriteDefaults(cmd, lastCommand); break;
        default:
            Sequence_BakeDefaults(cmd, &g_blockScopeDefaults);
            lastCommand = cmd;
        }
    }
}

/* 01B740: Sequence_ParseBuffer (eax = buffer) */
void Sequence_ParseBuffer(char *buffer, int bufferSize)
{
    g_lineNum = 1;
    g_scan = buffer;
    g_lineScan = buffer;
    Sequence_StripComments(buffer, &bufferSize);
    Sequence_ResetDefaults(&g_fileScopeDefaults, 0);
    char symbol = Sequence_GetSymbol();
    while (symbol) {
        switch (symbol) {
        case '$':
            do symbol = Sequence_ParseModifier(&g_fileScopeDefaults); while (symbol == ',');
            break;
        case '%': symbol = Sequence_ParseEntry(); break;
        case '!': symbol = Sequence_ParseGlobalDataBlock(); break;
        default:
            Sys_Error("Parsing error on line %d of %s.seq: At file scope, lines must begin with '$' (modifier) or '%%' (entry block) or '!' (sentence / global data block); found '%c'\n", g_lineNum, g_sequenceParseFileName, symbol);
        }
    }
    Sequence_ExpandAllGosubs();
    for (sequenceEntry_s *e = g_sequenceList; e; e = e->nextEntry) Sequence_FlattenEntry(e);
}

void *COM_LoadFile(const char *path, int usehunk, int *pLength); /* 03F540 */

/* 01B8A0: Sequence_ParseFile (esi = fileName) (untested: loads sequences/<name>.seq through the file system) */
void Sequence_ParseFile(const char *fileName, qboolean isGlobal)
{
    char filePath[256];
    int fileSize;
    char *d = g_sequenceParseFileName;
    while (*fileName) *d++ = *fileName++;
    *d = 0;
    g_isGlobalSequence = isGlobal;
    sprintf(filePath, "sequences/%s.seq", g_sequenceParseFileName);
    char *buffer = COM_LoadFile(filePath, 2, &fileSize);
    if (buffer) Sequence_ParseBuffer(buffer, fileSize);
}

typedef void (*seqhook2_t)(void *, void *);
GLOBAL(seqhook2_t, g_pfnSequenceGetHook); /* 378660: called with the addresses of SequenceGet's arguments; a no-op */

/* 01B930: SequenceGet - the entry of that name (any file) */
sequenceEntry_s *SequenceGet(const char *fileName, const char *entryName)
{
    g_pfnSequenceGetHook(&fileName, &entryName);
    for (sequenceEntry_s *e = g_sequenceList; e; e = e->nextEntry)
        if (!Seq_strncasecmp(entryName, e->entryName, 99999)) return e;
    return 0;
}

/* 01B9C0: Sequence_FreeCommand (eax = kill) - frees the strings (not killTargetNames, not the command itself) */
void Sequence_FreeCommand(sequenceCommandLine_s *kill)
{
    if (kill->fireTargetNames) free(kill->fireTargetNames);
    if (kill->speakerName) free(kill->speakerName);
    if (kill->listenerName) free(kill->listenerName);
    if (kill->soundFileName) free(kill->soundFileName);
    if (kill->sentenceName) free(kill->sentenceName);
    if (kill->clientMessage.pName) free((void *)kill->clientMessage.pName);
    if (kill->clientMessage.pMessage) free((void *)kill->clientMessage.pMessage);
}

/* 01BA40: Sequence_PurgeSentenceGroup (ebx = group) - removes the level's sentences (all with purgeGlobals) */
void Sequence_PurgeSentenceGroup(sentenceGroupEntry_s *group, qboolean purgeGlobals)
{
    sentenceEntry_s *prev = 0, *s = group->firstSentence;
    while (s) {
        if (!s->isGlobal || purgeGlobals) {
            if (!prev) group->firstSentence = s->nextEntry;
            else prev->nextEntry = s->nextEntry;
            group->numSentences--;
            sentenceEntry_s *next = s->nextEntry;
            g_nonGlobalSentences--;
            if (s->data) free(s->data);
            free(s);
            s = next;
        } else {
            prev = s;
            s = s->nextEntry;
        }
    }
}

/* 01BAC0: Sequence_PurgeEntries - frees the level's entries and sentences (all with purgeGlobals); empty groups go */
void Sequence_PurgeEntries(qboolean purgeGlobals)
{
    sequenceEntry_s *prev = 0, *e = g_sequenceList;
    while (e) {
        if (!e->isGlobal || purgeGlobals) {
            if (!prev) g_sequenceList = e->nextEntry;
            else prev->nextEntry = e->nextEntry;
            sequenceEntry_s *next = e->nextEntry;
            if (e->entryName) free(e->entryName);
            if (e->fileName) free(e->fileName);
            while (e->firstCommand) {
                sequenceCommandLine_s *kill = e->firstCommand;
                e->firstCommand = kill->nextCommandLine;
                Sequence_FreeCommand(kill);
            }
            free(e);
            e = next;
        } else {
            prev = e;
            e = e->nextEntry;
        }
    }
    sentenceGroupEntry_s *prevGroup = 0, *g = g_sentenceGroupList;
    while (g) {
        Sequence_PurgeSentenceGroup(g, purgeGlobals);
        if (!g->numSentences) {
            if (!prevGroup) g_sentenceGroupList = g->nextEntry;
            else prevGroup->nextEntry = g->nextEntry;
            sentenceGroupEntry_s *next = g->nextEntry;
            if (g->groupName) free(g->groupName);
            free(g);
            g = next;
        } else {
            prevGroup = g;
            g = g->nextEntry;
        }
    }
}
