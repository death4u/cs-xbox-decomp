/* cl_parse_w21.c - client message parsing (cl_parse.c of the Xbox engine, 0x02C200..), agent w21 */
#include "engine_w4.h"
#include "cl_w21.h"

/* 02C200: CL_GetModelByIndex - cl.model_precache[index], loaded first if it is a model not loaded yet (timed when
 * fs_precache_timings is set; the time is not used) */
model_t *CL_GetModelByIndex(int index)
{
    model_t *mod = cl_model_precache[index];
    if (!mod)
        return 0;
    if (*(int *)((byte *)mod + 0x40) == 1) {   /* needload (NL_NEEDS_LOADED) */
        if (fs_precache_timings.value != 0.0f) {
            Sys_FloatTime();
            Mod_LoadModel(mod, 0, 0);
            Sys_FloatTime();
            return cl_model_precache[index];
        }
        Mod_LoadModel(mod, 0, 0);
    }
    return cl_model_precache[index];
}

/* 02C270: CL_EntityNum - cl_entities[num], growing cl.num_entities up to it (each new entity gets its index) */
byte *CL_EntityNum(int num)
{
    if (num >= cl_num_entities) {
        if (num >= cl_max_edicts)
            Host_Error("CL_EntityNum: %i is an invalid number, cl.max_edicts is %i", num, cl_max_edicts);
        while (cl_num_entities <= num) {
            *(int *)(cl_entities + num * CL_ENTITY_SIZE) = num;
            cl_num_entities++;
        }
    }
    *(int *)(cl_entities + num * CL_ENTITY_SIZE) = num;
    return cl_entities + num * CL_ENTITY_SIZE;
}

/* 02C2D0: CL_ParseNewUserMsg - svc_newusermsg: number, size (255 = variable) and a 16-character name read as four
 * longs; renumbers every message of that name, or adds it (without a hook) */
void CL_ParseNewUserMsg(void)
{
    clUserMsg_t umsg, *p;
    int found = 0, v, i;
    umsg.iMsg = MSG_ReadByteInline();
    umsg.iSize = MSG_ReadByteInline();
    umsg.pfn = 0;
    if (umsg.iSize == 255)
        umsg.iSize = -1;
    for (i = 0; i < 4; i++) {
        v = MSG_ReadLong();
        Q_strncpyInline(umsg.szName + 4 * i, (const char *)&v, 4);
    }
    p = gClientUserMsgs;
    if (p) {
        do {
            if (!Q_stricmpInline(p->szName, umsg.szName)) {
                found = 1;
                p->iMsg = umsg.iMsg;
                p->iSize = umsg.iSize;
            }
            p = p->next;
        } while (p);
        if (found)
            return;
    }
    p = malloc(sizeof(clUserMsg_t));
    Q_memcpy(p, &umsg, sizeof(clUserMsg_t));
    p->next = gClientUserMsgs;
    gClientUserMsgs = p;
}

/* 02C510: DispatchUserMsg - a user message from the server: its data (size byte first if variable) to the client
 * dll's hook */
void DispatchUserMsg(int iMsg)
{
    clUserMsg_t *p;
    int size;
    if (iMsg < 56 || iMsg >= 255) {
        Host_Error("DispatchUserMsg:  Illegal User Msg %d\n", iMsg);
        return;
    }
    for (p = gClientUserMsgs; p; p = p->next)
        if (p->iMsg == iMsg)
            break;
    if (!p) {
        Host_Error("UserMsg: Not Present on Client %d\n", iMsg);
        return;
    }
    size = p->iSize;
    if (size == -1) {
        size = MSG_ReadByteInline();
        if (size == -1)
            goto read;
    }
    if (size > 192) {
        Host_Error("DispatchUserMsg:  User Msg %s/%d sent too much data (%i bytes), %i bytes max.\n", p->szName, p->iMsg, size, 192);
        return;
    }
read:
    MSG_ReadBuf(size, cl_usermsgbuf);
    if (p->pfn)
        p->pfn(p->szName, size, cl_usermsgbuf);
}

/* 02C5E0: DispatchDirectUserMsg - a user message made by the engine itself: every hook of that name gets it (a
 * fixed-size message gets its own size); whether any had the name */
int DispatchDirectUserMsg(const char *name, int size, void *buf)
{
    clUserMsg_t *p;
    int found = 0, n;
    for (p = gClientUserMsgs; p; p = p->next) {
        if (Q_stricmpInline(name, p->szName))
            continue;
        found = 1;
        n = p->iSize;
        if (n == -1)
            n = size;
        if (p->pfn)
            p->pfn(p->szName, n, buf);
    }
    return found;
}

/* 02C690: HookServerMsg - the client dll's pfnHookUserMsg: adds a hook for the name (a copy of the last message of
 * that name, or a new one), unless that hook is there already (returned then) */
pfnUserMsgHook HookServerMsg(const char *name, pfnUserMsgHook pfn)
{
    clUserMsg_t *p, *last = 0;
    for (p = gClientUserMsgs; p; p = p->next) {
        if (Q_stricmpInline(name, p->szName))
            continue;
        last = p;
        if (p->pfn == pfn)
            return p->pfn;
    }
    p = malloc(sizeof(clUserMsg_t));
    memset(p, 0, sizeof(clUserMsg_t));
    if (last) {
        Q_memcpy(p, last, sizeof(clUserMsg_t));
    } else {
        Q_strncpyInline(p->szName, name, 15);
        p->szName[15] = 0;
    }
    p->pfn = pfn;
    p->next = gClientUserMsgs;
    gClientUserMsgs = p;
    return 0;
}
