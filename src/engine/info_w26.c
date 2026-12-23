/* info_w26.c - info.c of the engine (agent w26): \key\value info strings (userinfo, serverinfo, physinfo) */
#include "w26.h"

/* 065290: Info_ValueForKey (the value in one of 4 rotating static buffers, "" when the key is not there) */
const char *Info_ValueForKey(const char *s, const char *key)
{
    char pkey[MAX_KV_LEN];
    char *o;
    info_valueindex = (info_valueindex + 1) % 4;
    if (*s == '\\')
        s++;
    for (;;) {
        o = pkey;
        while (*s != '\\') {
            if (!*s)
                return "";
            *o++ = *s++;
        }
        *o = 0;
        s++;
        o = info_value[info_valueindex];
        while (*s != '\\' && *s)
            *o++ = *s++;
        *o = 0;
        if (!Q_strcmp_w26(key, pkey))
            return info_value[info_valueindex];
        if (!*s)
            return "";
        s++;
    }
}

/* 065390: Info_RemoveKey */
void Info_RemoveKey(char *s, const char *key)
{
    char *start, *o;
    char pkey[MAX_KV_LEN];
    char value[MAX_KV_LEN];
    if (strstr(key, "\\")) {
        Con_Printf("Can't use a key with a \\\n");
        return;
    }
    for (;;) {
        start = s;
        if (*s == '\\')
            s++;
        o = pkey;
        while (*s != '\\') {
            if (!*s)
                return;
            *o++ = *s++;
        }
        *o = 0;
        s++;
        o = value;
        while (*s != '\\' && *s)
            *o++ = *s++;
        *o = 0;
        if (!Q_strcmp_w26(key, pkey)) {
            while ((*start++ = *s++))   /* strcpy(start, s), inlined */
                ;
            return;
        }
        if (!*s)
            return;
    }
}

/* 0654B0: Info_RemovePrefixedKeys (esi = start, bl = prefix: removes every key that starts with prefix) */
void Info_RemovePrefixedKeys(char *start, char prefix)
{
    char *s = start, *o;
    char pkey[MAX_KV_LEN];
    char value[MAX_KV_LEN];
    for (;;) {
        if (*s == '\\')
            s++;
        o = pkey;
        while (*s != '\\') {
            if (!*s)
                return;
            *o++ = *s++;
        }
        *o = 0;
        s++;
        o = value;
        while (*s != '\\' && *s)
            *o++ = *s++;
        *o = 0;
        if (pkey[0] == prefix) {
            Info_RemoveKey(start, pkey);
            s = start;
        }
        if (!*s)
            return;
    }
}

/* 065540: Info_IsKeyImportant (edi = key: keys Info_SetValueForStarKey never drops to make room) */
qboolean Info_IsKeyImportant(const char *key)
{
    if (key[0] == '*')
        return 1;
    if (!Q_strcmp_w26(key, "name"))
        return 1;
    if (!Q_strcmp_w26(key, "model"))
        return 1;
    if (!Q_strcmp(key, "rate") || !Q_strcmp(key, "topcolor") || !Q_strcmp(key, "bottomcolor") || !Q_strcmp(key, "cl_updaterate")
        || !Q_strcmp(key, "cl_lw") || !Q_strcmp(key, "cl_lc") || !Q_strcmp(key, "*tracker"))
        return 1;
    return !Q_strcmp(key, "*hltv");
}

/* the Q_strncpy the compiler inlines (no terminator when src fills count) */
static void Q_strncpy_inl(char *dst, const char *src, int count)
{
    while (*src && count--)
        *dst++ = *src++;
    if (count > 0)
        *dst = 0;
}

/* 065630: Info_FindLargestKey (ecx = s: the longest key+value pair that is not important) */
char *Info_FindLargestKey(char *s)
{
    char key[256], value[256];
    char *o;
    int l, largest_size = 0;
    info_largest_key[0] = 0;
    if (*s == '\\')
        s++;
    while (*s) {
        o = key;
        while (*s && *s != '\\')
            *o++ = *s++;
        *o = 0;
        l = strlen(key);
        if (!*s)
            break;
        o = value;
        s++;
        while (*s && *s != '\\')
            *o++ = *s++;
        *o = 0;
        if (*s)
            s++;
        l += strlen(value);
        if (l > largest_size && !Info_IsKeyImportant(key)) {
            largest_size = l;
            Q_strncpy_inl(info_largest_key, key, sizeof info_largest_key - 1);
            info_largest_key[255] = 0;
        }
    }
    return info_largest_key;
}

/* 065760: Info_SetValueForStarKey (drops the largest unimportant keys while the string would not fit) */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize)
{
    char newv[1024];
    char *v, *largekey;
    const char *p;
    int c;
    if (strstr(key, "\\") || strstr(value, "\\")) {
        Con_Printf("Can't use keys or values with a \\\n");
        return;
    }
    if (strstr(key, "\"") || strstr(value, "\"")) {
        Con_Printf("Can't use keys or values with a \"\n");
        return;
    }
    if (Q_strlen(key) > 127 || Q_strlen(value) > 127) {
        Con_Printf("Keys and values must be < %i characters.\n", 128);
        return;
    }
    Info_RemoveKey(s, key);
    if (!value || !Q_strlen(value))
        return;
    Q_snprintf(newv, sizeof newv, "\\%s\\%s", key, value);
    if ((int)strlen(newv) + Q_strlen(s) >= maxsize) {
        if (!Info_IsKeyImportant(key)) {
            Con_Printf("Info string length exceeded\n");
            return;
        }
        for (;;) {
            int fits;
            largekey = Info_FindLargestKey(s);
            Info_RemoveKey(s, largekey);
            fits = (int)strlen(newv) + Q_strlen(s) < maxsize;
            if (!largekey[0]) {
                Con_Printf("Info string length exceeded\n");
                return;
            }
            if (fits)
                break;
        }
    }
    v = s + Q_strlen(s);
    for (p = newv; *p;) {
        c = (byte)*p++;
        if (c < ' ')
            continue;
        if (!Q_strncasecmp("team", key, 99999))
            c = tolower(c);
        *v++ = (char)c;
    }
    *v = 0;
}

/* 0659B0: Info_SetValueForKey (eax = key; * keys are the server's) */
void Info_SetValueForKey(char *s, const char *key, const char *value, int maxsize)
{
    if (key[0] == '*') {
        Con_Printf("Can't set * keys\n");
        return;
    }
    Info_SetValueForStarKey(s, key, value, maxsize);
}

/* 0659E0: Info_Print (ecx = s) */
void Info_Print(const char *s)
{
    char key[512];
    char value[512];
    char *o;
    int l;
    if (*s == '\\')
        s++;
    while (*s) {
        o = key;
        while (*s && *s != '\\')
            *o++ = *s++;
        l = o - key;
        if (l < 20) {
            memset(o, ' ', 20 - l);
            key[20] = 0;
        } else {
            *o = 0;
        }
        Con_Printf("%s", key);
        if (!*s) {
            Con_Printf("MISSING VALUE\n");
            return;
        }
        o = value;
        s++;
        while (*s && *s != '\\')
            *o++ = *s++;
        *o = 0;
        if (*s)
            s++;
        Con_Printf("%s\n", value);
    }
}
