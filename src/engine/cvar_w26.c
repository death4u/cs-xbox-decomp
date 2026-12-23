/* cvar_w26.c - cvar.c leftovers (agent w26) */
#include "w26.h"

/* 042700: Cvar_PrintCvar (esi = var, edi = f: one line of cvarlist, also into the log file when f is set) */
void Cvar_PrintCvar(w8_cvar_t *var, void *f)
{
    char szOutstr[256];
    if ((xreal)var->value == (xreal)Q_ftol(var->value))
        Q_snprintf(szOutstr, 245, "%-15s : %8i", var->name, Q_ftol(var->value));
    else
        Q_snprintf(szOutstr, 245, "%-15s : %8.3f", var->name, (double)var->value);
    if (var->flags & 1)   /* FCVAR_ARCHIVE */
        Q_strcat(szOutstr, ", a");
    if (var->flags & 4)   /* FCVAR_SERVER */
        Q_strcat(szOutstr, ", sv");
    if (var->flags & 2)   /* FCVAR_USERINFO */
        Q_strcat(szOutstr, ", i");
    Q_strcat(szOutstr, "\n");
    Con_Printf("%s", szOutstr);
    if (f)
        FS_FPrintf(f, "%s", szOutstr);
}
