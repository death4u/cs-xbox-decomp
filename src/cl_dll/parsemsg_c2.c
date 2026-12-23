/* parsemsg_c2.c: the reader of the server's messages (hlsdk cl_dll/parsemsg.cpp).  The compiler inlined most uses: hud_c2.h */
#include "hud_c2.h"
GLOBAL(char, g_szReadString[2048]);          /* 5BEFB8 */

/* 1D5CE0: parsemsg_READ_BYTE */
int parsemsg_READ_BYTE(void) { return READ_BYTE(); }
/* 1D5D20: parsemsg_READ_SHORT */
int parsemsg_READ_SHORT(void) { return READ_SHORT(); }
/* 1D5D70: parsemsg_READ_LONG */
int parsemsg_READ_LONG(void) { return READ_LONG(); }

/* 1D5DD0: READ_FLOAT - without a check of the size */
float READ_FLOAT(void)
{
    float value;

    memcpy(&value, gpBuf + giRead, 4);
    giRead += 4;
    return value;
}

/* 1D5E10: READ_STRING */
char *READ_STRING(void)
{
    unsigned l = 0;

    g_szReadString[0] = 0;
    do {
        int c;

        if (giRead + 1 > giSize)
            break;                               /* no more characters */
        c = (signed char)gpBuf[giRead++];
        if (c == -1 || c == 0)
            break;
        g_szReadString[l++] = c;
    } while (l < sizeof(g_szReadString) - 1);
    g_szReadString[l] = 0;
    return g_szReadString;
}

/* 1D5E70: READ_COORD */
float READ_COORD(void) { return READ_SHORT() * (1.0 / 8); }
