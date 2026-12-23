/* host_w20.c - Host_Init's remaining callees (agent w20): Host_Version, SV_SetMaxclients, DELTA_AddDefinition,
 * BuildGammaTable and the small functions under them. */
#include "w20.h"

/* 0C91D0: X_StrDup (eax = s: a malloc'ed copy; NULL for NULL or "") */
char *X_StrDup(const char *s)
{
    int n = 0;
    char *p;
    if (!s) return 0;
    while (s[n]) n++;
    if (!n) return 0;
    p = malloc(n + 1);
    if (!p) return 0;
    memcpy(p, s, n + 1);
    return p;
}

/* 0456A0: DELTA_AddDefinition (replaces the fields of a known type, else adds it in front) */
void DELTA_AddDefinition(const char *name, void *pdef, int numelements)
{
    delta_definition_list_t *p;
    for (p = g_defs; p; p = p->next) {
        if (!Q_strcasecmp_w20(name, p->ptypename)) {
            p->pdefinition = pdef;
            p->numelements = numelements;
            return;
        }
    }
    p = malloc(sizeof(*p));
    p->next = 0; p->ptypename = 0; p->numelements = 0; p->pdefinition = 0;
    p->next = g_defs;
    g_defs = p;
    p->ptypename = X_StrDup(name);
    p->pdefinition = pdef;
    p->numelements = numelements;
}

/* 0B56A0: BuildGammaTable (texture, light and screen gamma ramps from v_gamma / v_texgamma / v_lightgamma /
 * v_brightness).  V_CheckGamma (0B5960) calls it only when one of those four changed. */
static const double inv255 = 1.0 / 255.0, inv1023 = 1.0 / 1023.0;   /* double constants (not folded at 80 bits) */
void BuildGammaTable(float gamma)
{
    int i, inf;
    float g, g1, g3, f;
    double ginv;
    if ((sv_active ? svs_maxclients : cl_maxclients) != 1) {   /* multiplayer: limited ranges */
        if (v_brightness.value > 2.0) v_brightness.value = 2.0f;
        if (v_lightgamma.value < 1.8) v_lightgamma.value = 1.8f;
        if (gamma < 1.8) gamma = 1.8f;
    }
    if (gamma > 3.0) gamma = 3.0f;
    g = 1.0 / gamma;
    {
        xreal t = v_texgamma.value > 1.8 ? (xreal)v_texgamma.value : (xreal)1.8;   /* the unrounded 1.8 stays on the x87 stack */
        v_texgamma.value = t;
        g1 = t * g;
    }
    v_lightgamma.value = v_lightgamma.value > 1.8 ? v_lightgamma.value : (float)1.8;
    if (v_brightness.value <= 0.0) g3 = 0.125f;
    else if (v_brightness.value > 1.0) g3 = 0.05f;
    else g3 = 0.125 - (xreal)v_brightness.value * v_brightness.value * 0.075;
    for (i = 0; i < 256; i++) {
        inf = Q_ftol(pow_x87(i * inv255, g1) * 255.0);
        texgammatable[i] = inf < 0 ? 0 : inf > 255 ? 255 : inf;
    }
    for (i = 0; i < 1024; i++) {
        xreal x = pow_x87(i * inv1023, v_lightgamma.value);
        if (v_brightness.value > 1.0) x *= v_brightness.value;
        if (x <= g3) x = x / g3 * 0.125;
        else x = (x - g3) / (1.0 - (xreal)g3) * 0.875 + 0.125;
        f = x;
        inf = Q_ftol(pow_x87(f, g) * 1023.0);
        lightgammatable[i] = inf < 0 ? 0 : inf > 1023 ? 1023 : inf;
    }
    ginv = 1.0 / v_gamma.value;
    for (i = 0; i < 1024; i++) {
        xreal x = i * inv1023;
        double d = x;
        lineargammatable[i] = Q_ftol(pow_x87(x, v_gamma.value) * 1023.0);
        screengammatable[i] = Q_ftol(pow_x87(d, ginv) * 1023.0);
    }
}

/* 0951E0: SV_AllocClientFrames */
void SV_AllocClientFrames(void)
{
    int i;
    byte *cl = svs_clients + W20_CLIENT_FRAMES;
    for (i = 0; i < svs_maxclientslimit; i++, cl += W20_CLIENT_SIZE) {
        int n = SV_UPDATE_BACKUP * W20_FRAME_SIZE;
        void *p = malloc(n);
        memset(p, 0, n);
        *(void **)cl = p;
    }
}

/* 0A1960: SV_SetMaxclients (svs.clients in one hunk block for 17 clients; -maxplayers, else 6 on a listen server) */
void SV_SetMaxclients(void)
{
    int i, n;
    xblock_t *blk;
    byte *cl;
    for (i = 0; i < svs_maxclientslimit; i++)
        SV_ClearFrames(svs_clients + i * W20_CLIENT_SIZE + W20_CLIENT_FRAMES);
    n = 1;
    svs_maxclients = 1;
    i = COM_CheckParm("-maxplayers");
    if (i) svs_maxclients = n = Q_atoi(com_argv[i + 1]);
    else if (isDedicated) svs_maxclients = n = 6;
    cls_state = isDedicated == 0;
    if (n < 1) svs_maxclients = 6;
    else if (n > 17) svs_maxclients = 17;
    n = svs_maxclients;
    svs_maxclientslimit = 17;
    SV_UPDATE_BACKUP = (n != 1) * 8 + 8;
    SV_UPDATE_MASK = SV_UPDATE_BACKUP - 1;
    blk = malloc(0x55120);
    if (blk) {
        blk->prev = 0; blk->next = 0;
        blk->size = 0x55110;
        blk->data = 0;
    }
    cl = (byte *)(blk + 1);
    memset(cl, 0, 0x55110);
    X_AddBlockToListTail(blk, &g_xblocks[1]);
    svs_clients = cl;
    for (i = 0; i < svs_maxclientslimit; i++, cl += W20_CLIENT_SIZE) {
        memset(cl, 0, W20_CLIENT_SIZE);
        /* two empty list heads (next/prev pointing at themselves) */
        *(byte **)(cl + 0x4E48) = cl + 0x4DC4;
        *(byte **)(cl + 0x4E44) = cl + 0x4DC4;
        *(byte **)(cl + 0x4DC0) = cl + 0x4D3C;
        *(byte **)(cl + 0x4DBC) = cl + 0x4D3C;
    }
    Cvar_SetValue("deathmatch", svs_maxclients > 1 ? 1.0 : 0.0);
    SV_AllocClientFrames();
    if (svs_maxclients > svs_maxclientslimit) svs_maxclients = svs_maxclientslimit;
}

/* Q_strncpy (inlined): GoldSrc's */
static void Q_strncpy_w20(char *dest, const char *src, int count)
{
    while (*src && count--) *dest++ = *src++;
    if (count > 0) *dest = 0;
}

/* 05D7B0: Host_Version (the patch version from steam.inf / sierra.inf: "PatchVersion=...") */
void Host_Version(void)
{
    char szFileName[260];
    char szSteamVersionId[32];
    w20_FileHandle_t fp;
    char *buffer, *pbuf;
    unsigned int bufsize;
    static const char key[] = "PatchVersion=";
    char *d = gpszVersionString;
    const char *s = "1.0.1.4";
    while ((*d++ = *s++)) ;
    sprintf(szFileName, COM_CheckParm("-steam") ? "steam.inf" : "sierra.inf");
    fp = FS20(Open, szFileName, "r", 0);
    if (fp) {
        FS20(Seek, fp, 0, 2);
        bufsize = FS20(Tell, fp);
        FS20(Seek, fp, 0, 0);
        buffer = malloc(bufsize + 1);
        FS20(Read, buffer, bufsize, fp);
        FS20(Close, fp);
        buffer[bufsize] = 0;
        pbuf = buffer;
        for (;;) {
            int l;
            pbuf = eng_COM_Parse(pbuf);
            if (!pbuf) break;
            for (l = 0; com_token[l]; l++) ;
            if (l <= 0) break;
            if (Q_strncasecmp(key, com_token, sizeof(key) - 1)) continue;
            Q_strncpy_w20(gpszVersionString, &com_token[sizeof(key) - 1], 31);
            gpszVersionString[31] = 0;
            if (COM_CheckParm("-steam")) {
                FS20(GetInterfaceVersion, szSteamVersionId, 31);
                snprintf(gpszVersionString, 32, "%s/%s", &com_token[sizeof(key) - 1], szSteamVersionId);
                gpszVersionString[31] = 0;
            }
            break;
        }
        if (buffer) free(buffer);
    }
    if (cls_state) {
        build_number();
        return;
    }
    Con_Printf("Protocol version %i\nExe version %s\n", 46, gpszVersionString);
    Con_Printf("Exe build: 14:46:17 Oct 21 2003 (%i)\n", build_number());
}

/* 0433B0: Decal_Init (decals.wad: the decal wad cache and the server's decal name list) */
void Decal_Init(void)
{
    int i, len;
    w20_FileHandle_t hfile;
    w20_cachewad_t *wad;
    Draw_FreeWad(decal_wad);
    if (decal_wad) free(decal_wad);
    decal_wad = 0;
    hfile = FS20(Open, "decals.wad", "rb", 0);
    if (hfile) {
        len = FS20(Size, hfile);
        wad = malloc(sizeof(w20_cachewad_t));
        memset(wad, 0, sizeof(w20_cachewad_t));
        decal_wad = wad;
        Draw_CacheWadInitFromFile(hfile, len, "decals.wad", 256, wad);
        decal_wad->pfnCacheCallback = Draw_MiptexTexture;
        decal_wad->cacheExtra = 32;
        FS20(Close, hfile);
    } else
        Sys_Error("Couldn't find '%s' in search path\n", "decals.wad");
    wad = decal_wad;
    sv_decalnamecount = wad ? wad->lumpCount : 0;
    if (sv_decalnamecount > 256) {
        Sys_Error("Too many decals: %d / %d\n", sv_decalnamecount, 256);
        wad = decal_wad;
    }
    for (i = 0; i < sv_decalnamecount; i++) {
        const char *name = !wad || i >= wad->lumpCount ? 0 : (const char *)wad->lumps + i * 0x20 + 0x10;
        memset(&sv_decalnames[i], 0, sizeof(sv_decalnames[i]));
        Q_strncpy(sv_decalnames[i].name, name, 15);
        sv_decalnames[i].name[15] = 0;
        wad = decal_wad;
    }
}
