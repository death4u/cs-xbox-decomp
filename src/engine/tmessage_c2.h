/* tmessage_c2.h - titles.txt: the text messages of the HUD (GoldSrc tmessage.c) */
#ifndef TMESSAGE_C2_H
#define TMESSAGE_C2_H
#include "w14.h"
#include "sequence_w4.h"
GLOBAL(client_textmessage_t, gMessageParms);            /* 5E6C60: the $ directives of the file, for the messages after them */
GLOBAL(client_textmessage_t *, gMessageTable);          /* 551FF8 */
GLOBAL(int, gMessageTableCount);                        /* 551FFC */
GLOBAL(client_textmessage_t, tm_demomessage);           /* 371904: "__DEMOMESSAGE__" */
GLOBAL(client_textmessage_t, gNetworkTextMessage[4]);   /* 37A050 */
GLOBAL(void, (*g_pfnTextMessageGetHook)(const char **name));                                     /* 378524 */
GLOBAL(void, (*g_pfnDrawCharacterHook)(int *x, int *y, int *number, int *r, int *g, int *b));     /* 378528 */
char *memfgets(byte *pMemFile, int fileSize, int *pFilePos, char *pBuffer, int bufferSize);
int ParseFloats(const char *pText, float *pFloat, int count);
void TrimSpace(const char *source, char *dest);
int IsToken(const char *pText, const char *pTokenName);
int ParseDirective(const char *pText);
void TextMessageParse(byte *pMemFile, int fileSize);
void SetDemoMessage(const char *pszText, float fFadeInTime, float fFadeOutTime, float fHoldTime);
client_textmessage_t *TextMessageGet(const char *pName);
int TextMessageDrawCharacter(int x, int y, int number, int r, int g, int b);
int Draw_MessageCharacterAdd(int x, int y, int num, int r, int g, int b);         /* 046A40 */
#endif
