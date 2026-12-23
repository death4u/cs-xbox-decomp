/* sv_log_c2.c - the server log (GoldSrc sv_log.c): log files, the "log" and "logaddress" commands.  094090-094D50. */
#include "server_c2.h"
GLOBAL(cvar_t, mp_logfile);                 /* 3791C0 */
GLOBAL(cvar_t, mp_logecho);                 /* 3791D4 */
/* the addresses that get a copy of the log by UDP */
typedef struct log_address_s { int _x0[2]; netadr_t adr; int _x1C; struct log_address_s *next; } log_address_t;
_Static_assert(sizeof(log_address_t) == 0x24, "log_address_t");
GLOBAL(log_address_t *, g_logAddresses);    /* 551EF8 */
GLOBAL(char, log_text[1024]);               /* 4DF188 */
int NET_StringToAdr(const char *s, netadr_t *a);            /* 06B7F0 (ecx = s) */

/* 094090: Log_Printf: adds a line with date and time to the log file and sends it to the log addresses */
void Log_Printf(const char *fmt, ...)
{
    log_address_t *list;
    struct tm *today;
    __builtin_va_list argptr;
    int now;
    if (!svs.log.active) return;
    time(&now);
    today = localtime(&now);
    _snprintf(log_text, sizeof(log_text), "L %02i/%02i/%04i - %02i:%02i:%02i: ", today->tm_mon + 1, today->tm_mday, today->tm_year + 1900,
              today->tm_hour, today->tm_min, today->tm_sec);
    __builtin_va_start(argptr, fmt);
    vsnprintf(log_text + strlen_(log_text), sizeof(log_text) - strlen_(log_text), fmt, argptr);
    __builtin_va_end(argptr);
    if (mp_logecho.value != 0.0f) Con_Printf("%s", log_text);
    if (svs.log.file && mp_logfile.value != 0.0f) FS_FPrintf(svs.log.file, "%s", log_text);
    if (svs.log.net_log) Netchan_OutOfBandPrint(NS_SERVER, svs.log.net_address, "log %s", log_text);
    for (list = g_logAddresses; list; list = list->next) Netchan_OutOfBandPrint(NS_SERVER, list->adr, "log %s", log_text);
}

/* 094240: Log_PrintServerVars */
void Log_PrintServerVars(void)
{
    cvar_t *var;
    if (!svs.log.active) return;
    Log_Printf("Server cvars start\n");
    for (var = cvar_vars; var; var = var->next)
        if (var->flags & FCVAR_SERVER) Log_Printf("Server cvar \"%s\" = \"%s\"\n", var->name, var->string);
    Log_Printf("Server cvars end\n");
}

/* 0942A0: Log_Close */
void Log_Close(void)
{
    if (svs.log.file) {
        Log_Printf("Log file closed\n");
        FS_Close(svs.log.file);
    }
    svs.log.file = 0;
}

/* 0942E0: Log_Open: a new file logsdir/LMMDDnnn.log */
void Log_Open(void)
{
    char szFileBase[260], szTestFile[260];
    const char *logsdir;
    struct tm *today;
    void *fp = 0;
    int now, i;
    if (!svs.log.active) return;
    if (mp_logfile.value == 0.0f) {
        Con_Printf("Server logging data to console.\n");
        return;
    }
    Log_Close();
    time(&now);
    today = localtime(&now);
    logsdir = Cvar_VariableString_inl("logsdir");
    if (logsdir && strlen_(logsdir) > 0 && !strstr(logsdir, ":") && !strstr(logsdir, ".."))
        _snprintf(szFileBase, sizeof(szFileBase), "%s/L%02i%02i", logsdir, today->tm_mon + 1, today->tm_mday);
    else
        _snprintf(szFileBase, sizeof(szFileBase), "logs/L%02i%02i", today->tm_mon + 1, today->tm_mday);
    for (i = 0; i < 1000; i++) {
        _snprintf(szTestFile, sizeof(szTestFile), "%s%03i.log", szFileBase, i);
        COM_FixSlashes(szTestFile);
        COM_CreatePath(szTestFile);
        fp = FS_Open(szTestFile, "r");
        if (!fp) {
            COM_CreatePath(szTestFile);
            fp = FS_Open(szTestFile, "wt");
            if (!fp) i = 1000;
            else Con_Printf("Server logging data to file %s\n", szTestFile);
            break;
        }
        FS_Close(fp);
    }
    if (i == 1000) {
        Con_Printf("Unable to open logfiles under %s\nLogging disabled\n", szFileBase);
        svs.log.active = 0;
        return;
    }
    svs.log.file = fp;
    Log_Printf("Log file started (file \"%s\") (game \"%s\") (version \"%i/%s/%d\")\n", szTestFile, Info_ValueForKey(serverinfo, "*gamedir"), 46,
               gpszVersionString, build_number());
}

/* 094530: SV_SetLogAddress_f: "logaddress ip port": where the log goes by UDP */
void SV_SetLogAddress_f(void)
{
    char szAdr[260];
    netadr_t adr;
    const char *s;
    int nPort;
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("logaddress:  usage\nlogaddress ip port\n");
        if (svs.log.active) Con_Printf("current:  %s\n", NET_AdrToString(svs.log.net_address));
        return;
    }
    s = Cmd_Argv_inl(1);
    nPort = Q_atoi(Cmd_Argv_inl(2));
    if (!nPort) {
        Con_Printf("logaddress:  must specify a valid port\n");
        return;
    }
    if (!s || !*s) {
        Con_Printf("logaddress:  unparseable address\n");
        return;
    }
    _snprintf(szAdr, sizeof(szAdr), "%s:%i", s, nPort);
    if (!NET_StringToAdr(szAdr, &adr)) {
        Con_Printf("logaddress:  unable to resolve %s\n", szAdr);
        return;
    }
    svs.log.net_log = 1;
    svs.log.net_address = adr;
    Con_Printf("logaddress:  %s\n", NET_AdrToString(adr));
}

/* the same IP address and port */
static inline int Log_SameAddress(const netadr_t *a, const netadr_t *b) { return *(const int *)a->ip == *(const int *)b->ip && a->port == b->port; }

/* 094740: SV_AddLogAddress_f: "logaddress_add ip port" */
void SV_AddLogAddress_f(void)
{
    log_address_t *list, *node;
    char szAdr[260];
    netadr_t adr;
    const char *s;
    int nPort, found = 0;
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("logaddress_add:  usage\nlogaddress_add ip port\n");
        for (list = g_logAddresses; list; list = list->next) Con_Printf("current:  %s\n", NET_AdrToString(list->adr));
        return;
    }
    s = Cmd_Argv_inl(1);
    nPort = Q_atoi(Cmd_Argv_inl(2));
    if (!nPort) {
        Con_Printf("logaddress_add:  must specify a valid port\n");
        return;
    }
    if (!s || !*s) {
        Con_Printf("logaddress_add:  unparseable address\n");
        return;
    }
    _snprintf(szAdr, sizeof(szAdr), "%s:%i", s, nPort);
    if (!NET_StringToAdr(szAdr, &adr)) {
        Con_Printf("logaddress_add:  unable to resolve %s\n", szAdr);
        return;
    }
    if (g_logAddresses) {
        list = g_logAddresses;
        if (Log_SameAddress(&list->adr, &adr)) found = 1;
        while (list->next) {
            if (Log_SameAddress(&list->adr, &adr)) {
                found = 1;
                break;
            }
            list = list->next;          /* sic: the last address is not compared unless it is the only one */
        }
        if (found) {
            Con_Printf("logaddress_add:  address already in list\n");
            return;
        }
        node = malloc(sizeof(log_address_t));
        if (node) list->next = node;
    } else
        g_logAddresses = node = malloc(sizeof(log_address_t));
    if (!node) {
        Con_Printf("logaddress_add:  error allocating new node\n");
        return;
    }
    node->adr = adr;
    node->next = 0;
    Con_Printf("logaddress_add:  %s\n", NET_AdrToString(adr));
}

/* 0949E0: SV_DelLogAddress_f: "logaddress_del ip port" */
void SV_DelLogAddress_f(void)
{
    log_address_t *list, *prev;
    char szAdr[260];
    netadr_t adr;
    const char *s;
    int nPort;
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("logaddress_del:  usage\nlogaddress_del ip port\n");
        for (list = g_logAddresses; list; list = list->next) Con_Printf("current:  %s\n", NET_AdrToString(list->adr));
        return;
    }
    s = Cmd_Argv_inl(1);
    nPort = Q_atoi(Cmd_Argv_inl(2));
    if (!nPort) {
        Con_Printf("logaddress_del:  must specify a valid port\n");
        return;
    }
    if (!s || !*s) {
        Con_Printf("logaddress_del:  unparseable address\n");
        return;
    }
    _snprintf(szAdr, sizeof(szAdr), "%s:%i", s, nPort);
    if (!NET_StringToAdr(szAdr, &adr)) {
        Con_Printf("logaddress_del:  unable to resolve %s\n", szAdr);
        return;
    }
    if (!g_logAddresses) {
        Con_Printf("logaddress_del:  No addresses added yet\n");
        return;
    }
    prev = 0;
    for (list = g_logAddresses; list; prev = list, list = list->next)
        if (Log_SameAddress(&list->adr, &adr)) break;
    if (!list) {
        Con_Printf("logaddress_del:  Couldn't find address in list\n");
        return;
    }
    if (prev) prev->next = list->next;
    else g_logAddresses = 0;            /* sic: the rest of the list is lost */
    Con_Printf("deleting:  %s\n", NET_AdrToString(adr));
    free(list);
}

/* 094C20: SV_ServerLog_f: "log <on|off>" */
void SV_ServerLog_f(void)
{
    if (Cmd_Argc_inl() != 2) {
        Con_Printf("usage:  log < on | off >\n");
        Con_Printf(svs.log.active ? "currently logging\n" : "not currently logging\n");
        return;
    }
    if (!Q_strcasecmp("off", Cmd_Argv_inl(1))) {
        if (svs.log.active) {
            if (svs.log.file) Log_Close();
            Con_Printf("Server logging disabled.\n");
            svs.log.active = 0;
        }
    } else if (!Q_strcasecmp("on", Cmd_Argv_inl(1))) {
        svs.log.active = 1;
        Log_Open();
    } else
        Con_Printf("log:  unknown parameter %s, 'on' and 'off' are valid\n", Engine_CmdArgv(1));
}
