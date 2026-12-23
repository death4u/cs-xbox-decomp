/* cvar_w14.c - the rest of the engine's cvar.c (agent w14; Cvar_RegisterVariable / Cvar_FindVar / Cvar_SetValue are
 * w8's, cvar_w8.c) */
#include "w14.h"

/* the zone free of the Xbox engine (Z_Free, inlined everywhere) */
static void Z_Free_inl(void *p)
{
    g_nZoneAllocs--;
    Mem_DPrintf(2, "%s(%d): ZONE free (unknown block size) - now %d zone allocation(s) \n", g_nZoneAllocs);
    free(p);
}

/* 041E30: MD5_Print (ebx = hash; the 16 bytes as hex in a static buffer) */
char *MD5_Print(const byte *hash)
{
    char chunk[10];
    int i;
    memset(md5_szReturn, 0, sizeof md5_szReturn);
    for (i = 0; i < 16; i++) {
        int l = 0;
        snprintf(chunk, 10, "%02x", hash[i]);
        while (md5_szReturn[l]) l++;
        strncat(md5_szReturn, chunk, 0x3F - l);
    }
    return md5_szReturn;
}

/* 041F90: Cvar_DirectSet */
void Cvar_DirectSet(w8_cvar_t *var, const char *value)
{
    char szNew[1024];
    const char *s;
    int changed;
    if (!var || !value) return;
    if (var->flags & FCVAR_PRINTABLEONLY) {
        char *d = szNew;
        int l;
        szNew[0] = 0;
        for (s = value; *s; s++)
            if ((byte)*s >= ' ') *d++ = *s;
        *d = 0;
        l = 0;
        while (szNew[l]) l++;
        if (!l) {
            const char *e = "empty";
            d = szNew;
            while ((*d = *e)) { d++; e++; }
        }
        value = szNew;
    }
    {
        const char *a = var->string, *b = value;
        changed = -1;
        while (*a == *b) {
            if (!*a) { changed = 0; break; }
            a++; b++;
        }
    }
    if (var->flags & FCVAR_USERINFO) {
        if (!cls_state) {
            Info_SetValueForKey(serverinfo, var->name, value, 0x200);
            SV_BroadcastCommand("fullserverinfo \"%s\"\n", serverinfo);
        }
        if (cls_state) {
            Info_SetValueForKey(cls_userinfo, var->name, value, 0x100);
            if (changed && cls_state >= 3) {
                *(byte *)SZ_GetSpace(&cls_netchan_message, 1) = 3;   /* clc_stringcmd */
                SZ_Print(&cls_netchan_message, va("setinfo \"%s\" \"%s\"\n", var->name, value));
            }
        }
    }
    if (var->flags & FCVAR_SERVER) {
        if (!changed) goto setvalue;
        if (!(var->flags & FCVAR_UNLOGGED)) {
            if (var->flags & FCVAR_PROTECTED) {
                Log_Printf("Server cvar \"%s\" = \"%s\"\n", var->name, "***PROTECTED***");
                SV_BroadcastPrintf("\"%s\" changed to \"%s\"\n", var->name, "***PROTECTED***");
            } else {
                Log_Printf("Server cvar \"%s\" = \"%s\"\n", var->name, value);
                SV_BroadcastPrintf("\"%s\" changed to \"%s\"\n", var->name, value);
            }
        }
    }
    if (changed) {
        char *d;
        int l;
        Z_Free_inl((void *)var->string);
        l = 0;
        while (value[l]) l++;
        d = Z_Malloc(l + 1);
        var->string = d;
        for (s = value; *s; s++) *d++ = *s;
        *d = 0;
    }
setvalue:
    var->value = Q_atof(var->string);
}

/* 0421D0: Cvar_Set (eax = name) */
void Cvar_Set(const char *name, const char *value)
{
    w8_cvar_t *var = Cvar_FindVar(name);
    if (var) Cvar_DirectSet(var, value);
}

/* 042400: Cvar_RemoveHudCvars (frees the client DLL's cvars; the list is relinked without them) */
void Cvar_RemoveHudCvars(void)
{
    w8_cvar_t **link = &cvar_vars;
    unsigned int i, n = cvar_count;
    w8_cvar_t **p, **end, **out;
    for (i = 0; i < n; i++) {
        w8_cvar_t *var = cvar_sorted[i];
        if (var->flags & FCVAR_CLIENTDLL) {
            Z_Free_inl((void *)var->string);
            Z_Free_inl(var);
            n = cvar_count;
            cvar_sorted[i] = 0;
        } else {
            *link = var;
            link = &var->next;
        }
    }
    /* std::remove(begin, end, NULL) */
    end = cvar_sorted + n;
    p = cvar_sorted;
    if (p != end) {
        while (*p) {
            if (++p == end) {
                cvar_count = p - cvar_sorted;
                return;
            }
        }
        out = p;
        while (++p != end)
            if (*p) *out++ = *p;
        p = out;
    }
    cvar_count = p - cvar_sorted;
}

/* 042500: Cvar_IsMultipleTokens (eax = varname: the first token when there is not exactly one, else NULL) */
char *Cvar_IsMultipleTokens(const char *varname)
{
    int count = 0;
    char *data = (char *)varname;
    cvar_multitoken[0] = 0;
    for (;;) {
        int l;
        data = COM_Parse(data);
        if (!com_token[0]) break;
        l = 0;
        while (com_token[l]) l++;
        if (l <= 0) break;
        if (!count) {
            char *d = cvar_multitoken;
            const char *s = com_token;
            int n = 0x203;
            while (n-- != 0) {
                *d++ = *s++;
                if (!*s) break;
            }
            if (n > 0) *d = 0;
            cvar_multitoken[0x203] = 0;
        }
        count++;
    }
    return count != 1 ? cvar_multitoken : 0;
}

/* Cmd_Argv inlined (with the debug hook on the index) */
static char *Cmd_Argv_inl(void)
{
    unsigned int i = 0;
    g_pfnCmdArgvHook(&i);
    return i < cmd_argc ? cmd_argv[i] : cmd_null_string;
}

/* 042580: Cvar_Command (a console line that names a cvar: show or set it) */
qboolean Cvar_Command(void)
{
    w8_cvar_t *v;
    char *s = Cvar_IsMultipleTokens(Cmd_Argv_inl());
    if (s) {
        v = Cvar_FindVar(s);
        if (!v) return 0;
        Con_Printf("\"%s\" is \"%s\"\n", v->name, v->string);
        return 1;
    }
    v = Cvar_FindVar(Cmd_Argv_inl());
    if (!v) return 0;
    g_pfnCmdArgcHook();
    if (cmd_argc == 1) {
        Con_Printf("\"%s\" is \"%s\"\n", v->name, v->string);
        return 1;
    }
    if ((v->flags & FCVAR_SPONLY) && cls_state && cls_state != 1 && cl_maxclients > 1) {
        Con_Printf("Can't set %s in multiplayer\n", v->name);
        return 1;
    }
    s = Cmd_Argv(1);
    Cvar_Set(v->name, s);
    return 1;
}

/* 0426C0: Cvar_WriteVariables (edi = f) */
void Cvar_WriteVariables(void *f)
{
    w8_cvar_t *var;
    for (var = cvar_vars; var; var = var->next)
        if (var->flags & FCVAR_ARCHIVE) FS_FPrintf(f, "%s \"%s\"\n", var->name, var->string);
}
