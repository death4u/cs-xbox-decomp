/* cl_main_w37.c - client commands (cl_main.c), agent w37 */
#include <stddef.h>
#include "cl_w37.h"

/* Q_strncpy as the original inlines it: at most n - 1 characters, terminated only when it fits */
static void w37_strncpy(char *dst, const char *src, int n)
{
    int k;

    if (*src) {
        do {
            k = n--;
            if (!k)
                break;
            *dst++ = *src++;
        } while (*src);
        if (n <= 0)
            return;
    }
    *dst = 0;
}

/* the original's inlined memcmp (repe cmpsb) */
static int w37_memcmp(const char *a, const char *b, int n)
{
    for (; n > 0; n--, a++, b++)
        if (*a != *b)
            return (byte)*a - (byte)*b;
    return 0;
}

/* 029CD0: CL_Connect_f - "connect <server>": disconnects and connects to the system link server found
 * (cl_connect_address), or to the local server for "connect local" */
void CL_Connect_f(void)
{
    char name[0x104];
    const char *server;

    g_pfnCmdArgcHook();
    if (cmd_argc < 2) {
        Con_Printf("usage: connect <server>\n");
        return;
    }
    server = cmd_args_w30;
    if (!server)
        return;
    if (!w37_memcmp(server, "local", 6))
        w37_strncpy(name, server, sizeof(name));
    else
        w37_strncpy(name, cl_connect_address, sizeof(name));
    name[sizeof(name) - 1] = 0;
    if (cls_demoplayback)
        CL_StopPlayback();
    CL_Disconnect();
    Q_memset(cl_7492E0, 0, 0x100);
    Q_memset(cl_749B20, 0, 0x100);
    w37_strncpy(cls_servername, name, 0x103);
    cls_servername[0x103] = 0;
    cls_connect_time = -99999;
    cls_state = 2;                        /* ca_connecting */
    cls_7847C8 = 0;
    cls_td_unk[0] = 0;
    cls_spectator = 0;
    cls_challenge = 0;
    g_551F9C = 0;
    if (Q_strncasecmp("local", cls_servername, 5) && net_old_config != 1) {
        /* NET_Config(true), inlined */
        net_old_config = 1;
        if (!noip)
            NET_OpenIP();
        if (net_first_config) {
            net_first_config = 0;
            NET_GetLocalAddress();
        }
        net_configured = 1;
    }
}

/* 02A040: CL_PrintEntities_f - "entities": the client's entities with their model, frame, origin and angles */
void CL_PrintEntities_f(void)
{
    byte *ent;
    int i;

    for (i = 0; i < cl_num_entities; i++) {
        ent = cl_entities + i * ENT_SIZE_W35;
        Con_Printf("%3i:", i);
        if (!EF(ent, ENT_MODEL_W35, byte *))
            continue;
        Con_Printf("%s:%2i  (%5.1f,%5.1f,%5.1f) [%5.1f %5.1f %5.1f]\n", EF(ent, ENT_MODEL_W35, char *),
                   (double)EF(ent, 0x21E, float),   /* curstate.frame (as a double for %2i) */
                   (double)EF(ent, ENT_ORIGIN_W35, float), (double)EF(ent, ENT_ORIGIN_W35 + 4, float),
                   (double)EF(ent, ENT_ORIGIN_W35 + 8, float), (double)EF(ent, ENT_ANGLES_W35, float),
                   (double)EF(ent, ENT_ANGLES_W35 + 4, float), (double)EF(ent, ENT_ANGLES_W35 + 8, float));
    }
}

/* 02A0D0: CL_TakeSnapshot_f - "snapshot": the screen into the first free <map>NNNN.bmp */
void CL_TakeSnapshot_f(void)
{
    char base[64], name[64];
    FileHandle_t f;
    int i;

    if (cl_num_entities && EF(cl_entities, ENT_MODEL_W35, char *))
        COM_FileBase(EF(cl_entities, ENT_MODEL_W35, char *), base);   /* the world model's name */
    else
        strcpy(base, "Snapshot");
    for (i = 0; i < 1000; i++) {
        Q_snprintf(name, sizeof(name), "%s%04d.bmp", base, i);
        f = ((fs_open_t)((void *const *)g_pFileSystem->vtbl)[0x2C / 4])(g_pFileSystem, name, "r", 0);
        if (!f) {
            VID_TakeSnapshot(name);
            return;
        }
        ((w37_fsclose_t)((void *const *)g_pFileSystem->vtbl)[0x30 / 4])(g_pFileSystem, f);
    }
    Con_Printf("Unable to take a screenshot.\n");
}

/* 02A1C0: CL_StartMovie_f - "startmovie <filename> <fps>": records the demo being played as a movie */
void CL_StartMovie_f(void)
{
    float fps;   /* its frame time */

    if (g_demoCommandsAllowed != 1)   /* cmd_source: the console */
        return;
    g_pfnCmdArgcHook();
    if (cmd_argc != 3) {
        Con_Printf("startmovie <filename> <fps>\n");
        return;
    }
    if (!cls_demoplayback) {
        Con_Printf("startmovie only during demo playback allowed.\n");
        return;
    }
    fps = (float)(1.0f / (xreal)Q_atof(Cmd_Argv(2)));
    cl_movie_active = 1;
    cl_movie_frametime = fps;
    Cmd_Argv(1);                          /* the file name is not used */
    Con_Printf("Started recording movie...\n");
}

/* 02A240: CL_EndMovie_f - "endmovie" */
void CL_EndMovie_f(void)
{
    if (!cl_movie_active) {
        Con_Printf("No movie started.\n");
        return;
    }
    cl_movie_active = 0;
    cl_movie_frametime = 0;
    Con_Printf("Stopped recording movie...\n");
}
