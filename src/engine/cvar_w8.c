/* cvar_w8.c - the Xbox engine's cvars (cvar.c): registered variables are kept in a sorted array (binary search)
 * besides the cvar_vars list (agent w8) */
#include "startup_w8.h"

/* 042BA0: Cvar_LowerBound (std::lower_bound; ecx = first, eax = last, s0 = key (its first field is the name)) */
w8_cvar_t **Cvar_LowerBound(w8_cvar_t **first, w8_cvar_t **last, const char *const *key, int unused)
{
    int n = last - first;
    while (n > 0) {
        int half = n / 2;
        if (stricmp(first[half]->name, *key) < 0) {
            first += half + 1;
            n -= half + 1;
        } else n = half;
    }
    return first;
}

/* 041F20: Cvar_FindVar */
w8_cvar_t *Cvar_FindVar(const char *name)
{
    w8_cvar_t **p;
    g_pfnCvarFindHook(&name);
    p = Cvar_LowerBound(cvar_sorted, cvar_sorted + cvar_count, &name, 0);
    if (p != cvar_sorted + cvar_count && !Q_strncasecmp((*p)->name, name, 99999)) return *p;
    return 0;
}

/* 0422A0: Cvar_RegisterVariable */
void Cvar_RegisterVariable(w8_cvar_t *var)
{
    w8_cvar_t **p = Cvar_LowerBound(cvar_sorted, cvar_sorted + cvar_count, &var->name, 0);
    unsigned int count = cvar_count;
    const char *s;
    char *d;
    int l;
    if (p != cvar_sorted + count && !Q_strncasecmp((*p)->name, var->name, 99999)) {
        Con_Printf("Can't register variable %s, already defined\n", var->name);
        return;
    }
    if (Cmd_Exists(var->name)) {
        Con_Printf("Cvar_RegisterVariable: %s is a command\n", var->name);
        return;
    }
    if (count >= 0x1000) {
        Con_Printf("Cvar_RegisterVariable: no more space for %s\n", var->name);
        return;
    }
    s = var->string;
    l = 0; while (s[l]) l++;
    d = Z_Malloc(l + 1);
    var->string = d;
    while (*s) *d++ = *s++;
    *d = 0;
    var->value = Q_atof(var->string);
    /* the list stays in name order too: link after the array's previous entry */
    if (p == cvar_sorted) {
        var->next = cvar_vars;
        cvar_vars = var;
    } else {
        var->next = p[-1]->next;
        p[-1]->next = var;
    }
    if (p != cvar_sorted + cvar_count) memmove(p + 1, p, ((cvar_sorted + cvar_count) - p) * 4);
    *p = var;
    cvar_count++;
}

/* 0421F0: Cvar_SetValue */
void Cvar_SetValue(const char *name, float value)
{
    char val[32];
    int i;
    w8_cvar_t *v;
    xreal d;
    g_pfnCvarSetHook(&name, &value);
    i = Q_ftol(value);
    d = (xreal)value - (xreal)i;
    if (__builtin_fabsl(d) < 1e-6) snprintf(val, sizeof val, "%d", i);
    else snprintf(val, sizeof val, "%f", (double)value);
    v = Cvar_FindVar(name);
    if (v) Cvar_DirectSet(v, val);
}
