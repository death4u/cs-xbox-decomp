/* build_w4.c - engine build number (decompiled from default.xbe) */
#include "engine_w4.h"

long atol(const char *s);
GLOBAL(char *, g_buildDate);              /* 3713A4: "Oct 21 2003" (__DATE__) */
GLOBAL(const char *, g_monthNames[12]);   /* 3713A8: "Jan" .. "Dec" */
GLOBAL(signed char, g_monthDays[12]);     /* 3713D8 */
GLOBAL(int, g_buildNumber);               /* 551848 */

/* Q_strncasecmp (03DC30 in the original; another module) */
static int Build_strncasecmp(const char *s1, const char *s2, int n)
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

/* 01BDE0: build_number - days from 24 Oct 1996 (Half-Life's epoch) to the build date, computed once */
int build_number(void)
{
    int m = 0, d = 0, y;
    if (g_buildNumber) return g_buildNumber;
    const char *date = g_buildDate;
    for (m = 0; m < 11; m++) {
        if (!Build_strncasecmp(date, g_monthNames[m], 3)) break;
        d += g_monthDays[m];
    }
    d += atol(date + 4) - 1;
    y = atol(g_buildDate + 7) - 1900;
    int b = d - Q_ftol((xreal)(y - 1) * -365.25);  /* the original multiplies by -365.25 and subtracts */
    if (y % 4 == 0 && m > 1) b++;
    g_buildNumber = b - 34995;
    return g_buildNumber;
}
