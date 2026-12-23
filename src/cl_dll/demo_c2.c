/* demo_c2.c: the client DLL's own data in a demo (hlsdk cl_dll/demo.cpp) */
#include "cl_dll_c2.h"
enum { TYPE_SNIPERDOT = 0, TYPE_ZOOM };
GLOBAL(int, g_demosniper);                   /* 552C28 */
GLOBAL(int, g_demosniperdamage);
GLOBAL(vec3_t, g_demosniperangles);          /* 543A50 */
GLOBAL(vec3_t, g_demosniperorg);
GLOBAL(float, g_demozoom);                   /* 543A68 */
typedef struct {
    int type;
    union {
        struct { int sniper, damage; vec3_t angles, org; } sniperdot;
        float zoom;
    } u;
} demo_buffer_t;

/* 19EAB0: ClientDemo_WriteBuffer (Demo_WriteBuffer of the client DLL; the engine has a function of the same name) */
void ClientDemo_WriteBuffer(int type, int size, const byte *buffer)
{
    struct { int type; byte data[32 * 1024]; } buf;
    buf.type = type;
    memcpy(buf.data, buffer, size);
    gEngfuncs.pDemoAPI->WriteBuffer(size + sizeof(int), (byte *)&buf);
}

/* 19EB20: Demo_ReadBuffer (the engine wants us to parse some data from the demo stream) */
void Demo_ReadBuffer(int size, const byte *buffer)
{
    const demo_buffer_t *b = (const demo_buffer_t *)buffer;
    switch (b->type) {
    case TYPE_SNIPERDOT:
        g_demosniper = b->u.sniperdot.sniper;
        if (g_demosniper) {
            g_demosniperdamage = b->u.sniperdot.damage;
            VectorCopy(b->u.sniperdot.angles, g_demosniperangles);
            VectorCopy(b->u.sniperdot.org, g_demosniperorg);
        }
        break;
    case TYPE_ZOOM:
        g_demozoom = b->u.zoom;
        break;
    default:
        gEngfuncs.Con_DPrintf("Unknown demo buffer type, skipping.\n");
        break;
    }
}
