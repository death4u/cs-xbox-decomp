/* common_w14.c - string helpers of the engine's common.c (agent w14) */
#include "w14.h"

/* 03DC30: Q_strncasecmp (ecx = s1, edx = s2, eax = n) */
int Q_strncasecmp(const char *s1, const char *s2, int n)
{
    int c1, c2;
    for (;;) {
        c2 = *(const signed char *)s2++;
        c1 = *(const signed char *)s1++;
        if (!n--) return 0;
        if (c2 != c1) {
            if (c2 >= 'a' && c2 <= 'z') c2 -= 'a' - 'A';
            if (c1 >= 'a' && c1 <= 'z') c1 -= 'a' - 'A';
            if (c2 != c1) return -1;
        }
        if (!c2) return 0;
    }
}

/* 03DC80: Q_atoi (edx = str) */
int Q_atoi(const char *str)
{
    int val = 0, sign, c;
    if (*str == '-') { sign = -1; str++; }
    else sign = 1;
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        str += 2;
        for (;;) {
            c = *(const signed char *)str++;
            if (c >= '0' && c <= '9') val = (val << 4) + c - '0';
            else if (c >= 'a' && c <= 'f') val = (val << 4) + c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') val = (val << 4) + c - 'A' + 10;
            else return val * sign;
        }
    }
    if (str[0] == '\'') return sign * ((const signed char *)str)[1];
    for (;;) {
        c = *(const signed char *)str++;
        if (c < '0' || c > '9') return val * sign;
        val = val * 10 + c - '0';
    }
}

/* 03DD30: Q_atof (ecx = str; the result stays on the x87 stack) */
xreal Q_atof(const char *str)
{
    xreal val = 0.0;
    int sign, c, decimal, total;
    if (*str == '-') { sign = -1; str++; }
    else sign = 1;
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        str += 2;
        for (;;) {
            c = *(const signed char *)str++;
            if (c >= '0' && c <= '9') val = val * 16.0 + c - 48.0;
            else if (c >= 'a' && c <= 'f') val = val * 16.0 + c - 97.0 + 10.0;
            else if (c >= 'A' && c <= 'F') val = val * 16.0 + c - 65.0 + 10.0;
            else return val * sign;
        }
    }
    if (str[0] == '\'') return (xreal)(((const signed char *)str)[1] * sign);
    decimal = -1;
    total = 0;
    for (;;) {
        c = *(const signed char *)str++;
        if (c == '.') { decimal = total; continue; }
        if (c < '0' || c > '9') break;
        val = val * 10.0 + c - 48.0;
        total++;
    }
    if (decimal != -1 && total > decimal) {
        total -= decimal;
        do val *= 0.1; while (--total);
    }
    return val * sign;
}
