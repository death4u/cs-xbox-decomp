/* common_w26.c - common.c leftovers (agent w26): path helpers, MSG coords / usercmds, hex helpers */
#include "w26.h"

/* 03EDF0: COM_SkipPath (edx = pathname: the part after the last / or \) */
char *COM_SkipPath(char *pathname)
{
    char *last = pathname;
    while (*pathname) {
        if (*pathname == '/' || *pathname == '\\')
            last = pathname + 1;
        pathname++;
    }
    return last;
}

/* 03EE10: COM_StripExtension (esi = in: copied backwards; the extension after the last path separator is cut) */
void COM_StripExtension(const char *in, char *out)
{
    const char *c = in + strlen(in);
    char *d = out + strlen(in);
    int stop = 0;
    while (c >= in) {
        if (!stop && *c == '.') {
            *d = 0;
            stop = 1;
        } else {
            if (*c == '/' || *c == '\\')
                stop = 1;
            *d = *c;
        }
        c--;
        d--;
    }
}

/* 03EE80: COM_FileExtension (eax = in: up to 7 characters after the first '.', in a static buffer) */
const char *COM_FileExtension(const char *in)
{
    int i;
    while (*in && *in != '.')
        in++;
    if (!*in)
        return "";
    in++;
    for (i = 0; i < 7 && *in; i++, in++)
        com_exten[i] = *in;
    com_exten[i] = 0;
    return com_exten;
}

/* 03EF20: COM_DefaultExtension (edx = path: appends extension when the file name has none) */
void COM_DefaultExtension(char *path, const char *extension)
{
    char *src = path + strlen(path) - 1;
    while (*src != '/' && src != path) {
        if (*src == '.')
            return;
        src--;
    }
    strncat(path, extension, 260 - strlen(src));   /* MAX_OSPATH - strlen(src): the original measures from src */
}
