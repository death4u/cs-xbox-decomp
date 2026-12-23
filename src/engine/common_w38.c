/* common_w38.c - common.c leftovers (agent w38) */
#include "w38.h"

/* 03F430: COM_FixSlashes (eax = pname) - '/' -> '\\' */
void COM_FixSlashes(char *pname)
{
    while (*pname) {
        if (*pname == '/')
            *pname = '\\';
        pname++;
    }
}

/* 03F450: COM_CreatePath (edi = path) - creates the directories of path (every '/' or '\\' after the first char) */
void COM_CreatePath(char *path)
{
    char *ofs, c;

    for (ofs = path + 1; *ofs; ofs++) {
        c = *ofs;
        if (c == '/' || c == '\\') {
            *ofs = 0;
            FS34_CreateDirHierarchy(path);
            *ofs = c;
        }
    }
}
