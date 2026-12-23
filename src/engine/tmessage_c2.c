/* tmessage_c2.c - titles.txt: the text messages of the HUD (GoldSrc tmessage.c) */
#include "tmessage_c2.h"
#ifndef NULL
#define NULL ((void *)0)
#endif
#define MAX_MESSAGES 1000
#define NAME_HEAP_SIZE 0x4000
#define MSGFILE_NAME 0
#define MSGFILE_TEXT 1
#define NAME_COMPARE_LENGTH 99999
void eng_Q_strncpy(char *dest, const char *src, int count);          /* 03DB40 */
w8_size_t strlen(const char *s);
char *strcpy(char *d, const char *s);
static inline int IsWhiteSpace(char space) { return space == ' ' || space == '\t' || space == '\r' || space == '\n'; }
static inline int IsComment(const char *pText) { return strlen(pText) >= 2 && pText[0] == '/' && pText[1] == '/'; }
static inline const char *SkipSpace(const char *pText)
{
    while (*pText && IsWhiteSpace(*pText)) pText++;
    return pText;
}
static inline const char *SkipText(const char *pText)
{
    while (*pText && !IsWhiteSpace(*pText)) pText++;
    return pText;
}

/* 0B0630: memfgets - fgets from a file in memory */
char *memfgets(byte *pMemFile, int fileSize, int *pFilePos, char *pBuffer, int bufferSize)
{
    int filePos = *pFilePos, i, last, stop = 0;
    if (!pMemFile || !pBuffer || filePos >= fileSize) return NULL;
    last = fileSize;
    if (last - filePos > bufferSize - 1) last = filePos + bufferSize - 1;     /* room for the 0 */
    for (i = filePos; i < last && !stop; i++)
        if (pMemFile[i] == '\n') stop = 1;
    if (i == filePos) return NULL;
    Q_memcpy(pBuffer, pMemFile + filePos, i - filePos);
    if (i - filePos < bufferSize) pBuffer[i - filePos] = 0;
    *pFilePos = i;
    return pBuffer;
}

/* 0B06C0: ParseFloats - the numbers behind a directive */
int ParseFloats(const char *pText, float *pFloat, int count)
{
    if (pText)
        for (; count > 0; count--) {
            pText = SkipSpace(SkipText(pText));
            *pFloat++ = Q_atof(pText);
        }
    return count == 0;
}

/* 0B0740: TrimSpace - without the white space at both ends */
void TrimSpace(const char *source, char *dest)
{
    int start = SkipSpace(source) - source, end = strlen(source) - 1, length;
    while (end > 0 && IsWhiteSpace(source[end])) end--;
    length = end - start + 1;
    if (length > 0) {
        eng_Q_strncpy(dest, source + start, length);
        dest[length] = 0;
    } else
        dest[0] = 0;
}

/* 0B07C0: IsToken - pText is "$token" */
int IsToken(const char *pText, const char *pTokenName)
{
    return pText && pTokenName && Q_strncasecmp(pText + 1, pTokenName, strlen(pTokenName)) == 0;
}

/* 0B07F0: ParseDirective */
int ParseDirective(const char *pText)
{
    float value[8];
    if (!pText || pText[0] != '$') return 0;
    if (IsToken(pText, "position")) {
        if (ParseFloats(pText, value, 2)) {
            gMessageParms.x = value[0];
            gMessageParms.y = value[1];
        }
    } else if (IsToken(pText, "effect")) {
        if (ParseFloats(pText, value, 1)) gMessageParms.effect = (int)value[0];
    } else if (IsToken(pText, "fxtime")) {
        if (ParseFloats(pText, value, 1)) gMessageParms.fxtime = value[0];
    } else if (IsToken(pText, "color2")) {
        if (ParseFloats(pText, value, 3)) {
            gMessageParms.r2 = (int)value[0];
            gMessageParms.g2 = (int)value[1];
            gMessageParms.b2 = (int)value[2];
        }
    } else if (IsToken(pText, "color")) {
        if (ParseFloats(pText, value, 3)) {
            gMessageParms.r1 = (int)value[0];
            gMessageParms.g1 = (int)value[1];
            gMessageParms.b1 = (int)value[2];
        }
    } else if (IsToken(pText, "fadein")) {
        if (ParseFloats(pText, value, 1)) gMessageParms.fadein = value[0];
    } else if (IsToken(pText, "fadeout")) {
        if (ParseFloats(pText, value, 3)) gMessageParms.fadeout = value[0];       /* sic: one number is used */
    } else if (IsToken(pText, "holdtime")) {
        if (ParseFloats(pText, value, 3)) gMessageParms.holdtime = value[0];
    }
    return 1;
}

/* 0B0A30: TextMessageParse - gMessageTable: the messages, their names and texts in one block */
void TextMessageParse(byte *pMemFile, int fileSize)
{
    char buf[512], trim[512], currentName[512], nameHeap[NAME_HEAP_SIZE];
    client_textmessage_t textMessages[MAX_MESSAGES];
    char *pCurrentText = NULL;
    int mode = MSGFILE_NAME, filePos = 0, lastLinePos = 0, lastNamePos = 0, messageCount = 0, textHeapSize = 0;
    while (memfgets(pMemFile, fileSize, &filePos, buf, sizeof(buf))) {
        if (messageCount >= MAX_MESSAGES) Sys_Error("tmessage::TextMessageParse : messageCount>=MAX_MESSAGES");
        TrimSpace(buf, trim);
        if (mode == MSGFILE_NAME) {
            if (trim[0] && !IsComment(trim) && !ParseDirective(trim)) {
                if (trim[0] == '{') {
                    mode = MSGFILE_TEXT;
                    pCurrentText = (char *)pMemFile + filePos;
                } else if (trim[0] == '}')
                    return;                                   /* unexpected '}' */
                else {
                    eng_Q_strncpy(currentName, trim, sizeof(currentName) - 1);
                    currentName[sizeof(currentName) - 1] = 0;
                }
            }
        } else if (trim[0] == '}') {
            if ((int)strlen(currentName) + lastNamePos > NAME_HEAP_SIZE) return;
            strcpy(nameHeap + lastNamePos, currentName);
            pMemFile[lastLinePos - 1] = 0;                    /* the text ends in place: the file is temporary memory */
            textMessages[messageCount] = gMessageParms;
            textMessages[messageCount].pName = nameHeap + lastNamePos;
            lastNamePos += strlen(currentName) + 1;
            textMessages[messageCount].pMessage = pCurrentText;
            messageCount++;
            mode = MSGFILE_NAME;
        } else if (trim[0] == '{')
            return;                                           /* unexpected '{' */
        lastLinePos = filePos;
    }
    for (int i = 0; i < messageCount; i++) textHeapSize += strlen(textMessages[i].pMessage) + 1;
    int messageSize = messageCount * sizeof(client_textmessage_t);
    gMessageTable = malloc(messageSize + textHeapSize + lastNamePos);
    Q_memcpy(gMessageTable, textMessages, messageSize);
    char *pNameHeap = (char *)gMessageTable + messageSize;
    Q_memcpy(pNameHeap, nameHeap, lastNamePos);
    pCurrentText = pNameHeap + lastNamePos;
    for (int i = 0; i < messageCount; i++) {
        gMessageTable[i].pName = pNameHeap + (gMessageTable[i].pName - nameHeap);
        strcpy(pCurrentText, gMessageTable[i].pMessage);
        gMessageTable[i].pMessage = pCurrentText;
        pCurrentText += strlen(pCurrentText) + 1;
    }
    gMessageTableCount = messageCount;
}

/* 0B0E00: SetDemoMessage */
void SetDemoMessage(const char *pszText, float fFadeInTime, float fFadeOutTime, float fHoldTime)
{
    if (!pszText || !pszText[0]) return;
    strcpy((char *)tm_demomessage.pMessage, pszText);
    tm_demomessage.fadein = fFadeInTime;
    tm_demomessage.fadeout = fFadeOutTime;
    tm_demomessage.holdtime = fHoldTime;
}

/* 0B0E40: TextMessageGet */
client_textmessage_t *TextMessageGet(const char *pName)
{
    g_pfnTextMessageGetHook(&pName);
    if (!Q_strncasecmp(pName, "__DEMOMESSAGE__", NAME_COMPARE_LENGTH)) return &tm_demomessage;
    if (!Q_strncasecmp(pName, "__NETMESSAGE__1", NAME_COMPARE_LENGTH)) return &gNetworkTextMessage[0];
    if (!Q_strncasecmp(pName, "__NETMESSAGE__2", NAME_COMPARE_LENGTH)) return &gNetworkTextMessage[1];
    if (!Q_strncasecmp(pName, "__NETMESSAGE__3", NAME_COMPARE_LENGTH)) return &gNetworkTextMessage[2];
    if (!Q_strncasecmp(pName, "__NETMESSAGE__4", NAME_COMPARE_LENGTH)) return &gNetworkTextMessage[3];
    if (!gMessageTable) return NULL;
    for (int i = 0; i < gMessageTableCount; i++)
        if (!Q_strncasecmp(pName, gMessageTable[i].pName, NAME_COMPARE_LENGTH)) return &gMessageTable[i];
    return NULL;
}

/* 0B0F40: TextMessageDrawCharacter - returns the width; black characters are not drawn */
int TextMessageDrawCharacter(int x, int y, int number, int r, int g, int b)
{
    g_pfnDrawCharacterHook(&x, &y, &number, &r, &g, &b);
    if (!r && !g && !b) return 0;
    return Draw_MessageCharacterAdd(x, y, number, r, g, b);
}
