/* sv_custom_c2.c: the players' custom decals (sv_upld.c / sv_custom.c, decompiled from default.xbe) */
#include "sv_user_c2.h"
#define RES_WASMISSING (1 << 1)
#define RES_CUSTOM (1 << 2)
#define FCUST_FROMHPAK 1
#define FCUST_WIPEDATA 2
typedef struct { int size[8]; } resourceinfo_t;  /* by resourcetype_t */
GLOBAL(cvar_t, sv_allowupload);                  /* 3798BC */
int HPAK_GetDataPointer(const char *pakname, resource_t *pResource, byte **pbuffer, int *size);
int HPAK_ResourceForHash(const char *pakname, const byte *hash, resource_t *pResourceEntry);
int COM_SizeofResourceList(resource_t *pList, resourceinfo_t *ri);

/* 0A75C0: SV_CheckFile (false: the client is asked to upload the file) */
qboolean SV_CheckFile(sizebuf_t *msg, char *filename)
{
    resource_t p;
    memset(&p, 0, sizeof(p));
    if (strlen_(filename) == 36 && !Q_strncasecmp("!MD5", filename, 4)) {
        COM_HexConvert(filename + 4, 32, p.rgucMD5_hash);
        if (HPAK_GetDataPointer("custom.hpk", &p, NULL, NULL)) return TRUE;
    }
    if (sv_allowupload.value == 0) return TRUE;
    MSG_WriteByte(msg, svc_stufftext);
    MSG_WriteString(msg, va("upload \"!MD5%s\"\n", MD5_Print(p.rgucMD5_hash)));
    return FALSE;
}

/* ---- the two lists of a client: the resources it needs to send and those the server has */
/* 0A7B80: SV_ClearResourceList */
void SV_ClearResourceList(resource_t *pList)
{
    resource_t *p, *n;
    for (p = pList->pNext; p && p != pList; p = n) {
        n = p->pNext;
        SV_RemoveFromResourceList(p);
        free(p);
    }
    pList->pPrev = pList;
    pList->pNext = pList;
}

/* 0A7760: SV_ClearResourceLists */
void SV_ClearResourceLists(client_t *cl)
{
    if (!cl) Sys_Error("SV_ClearResourceLists with NULL client!");
    SV_ClearResourceList(&cl->resourcesneeded);
    SV_ClearResourceList(&cl->resourcesonhand);
}

/* 0A7AE0: SV_MoveToOnHandList */
void SV_MoveToOnHandList(resource_t *pResource)
{
    if (!pResource) return;
    SV_RemoveFromResourceList(pResource);
    SV_AddToResourceList(pResource, &host_client->resourcesonhand);
}

/* 0A7790: SV_CreateCustomizationList (tells the game DLL about the decals) */
void SV_CreateCustomizationList(client_t *pHost)
{
    resource_t *pResource;
    pHost->customdata.pNext = NULL;
    for (pResource = pHost->resourcesonhand.pNext; pResource != &pHost->resourcesonhand; pResource = pResource->pNext) {
        customization_t *pList, *pCust = NULL;
        int nLumps, i;
        for (pList = pHost->customdata.pNext; pList; pList = pList->pNext) {
            for (i = 0; i < 16 && pList->resource.rgucMD5_hash[i] == pResource->rgucMD5_hash[i]; i++) ;
            if (i == 16) break;
        }
        if (pList) continue;                     /* has it already */
        if (COM_CreateCustomization(&pHost->customdata, pResource, -1, FCUST_FROMHPAK | FCUST_WIPEDATA, &pCust, &nLumps)) {
            pCust->nUserData2 = nLumps;
            gEntityInterface.pfnPlayerCustomization(pHost->edict, pCust);
        } else if (sv_allowupload.value != 0) {
            Con_Printf("Ignoring invalid custom decal from %s\n", pHost->name);
        } else {
            Con_Printf("Ignoring custom decal from %s\n", pHost->name);
        }
    }
}

/* 0A7880: SV_Customization (sends the description of a player's decal to the clients) */
void SV_Customization(client_t *pPlayer, resource_t *pResource, qboolean bSkipPlayer)
{
    int i, nPlayerNumber = -1;
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++)
        if (host_client == pPlayer) {
            nPlayerNumber = i;
            break;
        }
    if (nPlayerNumber == -1) {
        Sys_Error("Couldn't find player index for customization.");
        return;
    }
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        if ((!host_client->active && !host_client->spawned) || host_client->fakeclient) continue;
        if (host_client == pPlayer && bSkipPlayer) continue;
        MSG_WriteByte(&host_client->netchan.message, svc_customization);
        MSG_WriteByte(&host_client->netchan.message, nPlayerNumber);
        MSG_WriteByte(&host_client->netchan.message, pResource->type);
        MSG_WriteBuf(&host_client->netchan.message, pResource->szFileName, strlen_(pResource->szFileName) + 1);
        MSG_WriteShort(&host_client->netchan.message, pResource->nIndex);
        MSG_WriteLong(&host_client->netchan.message, pResource->nDownloadSize);
        MSG_WriteByte(&host_client->netchan.message, pResource->ucFlags);
        if (pResource->ucFlags & RES_CUSTOM) MSG_WriteBuf(&host_client->netchan.message, pResource->rgucMD5_hash, 16);
    }
}

/* 0A7A90: SV_RegisterResources (host_client has sent everything) */
void SV_RegisterResources(void)
{
    client_t *cl;
    host_client->uploading = FALSE;
    cl = host_client;
    for (resource_t *pResource = cl->resourcesonhand.pNext; pResource != &cl->resourcesonhand; pResource = pResource->pNext) {
        SV_CreateCustomizationList(cl);
        SV_Customization(cl, pResource, TRUE);
    }
    host_client = cl;
}

/* 0A7BF0: SV_EstimateNeededResources (marks the files that the server does not have; returns their size) */
int SV_EstimateNeededResources(void)
{
    int size = 0;
    for (resource_t *p = host_client->resourcesneeded.pNext; p != &host_client->resourcesneeded; p = p->pNext) {
        if (p->type != t_decal || HPAK_ResourceForHash("custom.hpk", p->rgucMD5_hash, NULL) || !p->nDownloadSize) continue;
        p->ucFlags |= RES_WASMISSING;
        size += p->nDownloadSize;
    }
    return size;
}

/* 0A7C50: SV_RequestMissingResourcesFromClients */
void SV_RequestMissingResourcesFromClients(void)
{
    int i;
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        client_t *cl = host_client;
        if ((!cl->active && !cl->spawned) || !cl->uploading || cl->uploaddoneregistering) continue;
        if (cl->resourcesneeded.pNext != &cl->resourcesneeded) continue;   /* still waiting for some */
        SV_RegisterResources();
        SV_PropagateCustomizations();
        cl->uploaddoneregistering = TRUE;
    }
}

/* 0A7CD0: SV_BatchUploadRequest */
void SV_BatchUploadRequest(client_t *cl)
{
    resource_t *p, *n;
    char filename[260];
    for (p = cl->resourcesneeded.pNext; p != &cl->resourcesneeded; p = n) {
        n = p->pNext;
        if (!(p->ucFlags & RES_WASMISSING)) {    /* SV_MoveToOnHandList, inlined */
            SV_RemoveFromResourceList(p);
            SV_AddToResourceList(p, &host_client->resourcesonhand);
        } else if (p->type == t_decal) {
            if (!(p->ucFlags & RES_CUSTOM)) {
                Con_Printf("Non customization in upload queue!\n");
                SV_MoveToOnHandList(p);
            } else {
                _snprintf(filename, sizeof(filename), "!MD5%s", MD5_Print(p->rgucMD5_hash));
                if (SV_CheckFile(&cl->netchan.message, filename)) SV_MoveToOnHandList(p);
            }
        }
    }
}

/* 0A7DF0: SV_ParseResourceList */
void SV_ParseResourceList(client_t *pSenderClient)
{
    resourceinfo_t ri;
    int i, total = MSG_ReadShort_inl();
    SV_ClearResourceList(&host_client->resourcesneeded);
    SV_ClearResourceList(&host_client->resourcesonhand);
    for (i = 0; i < total; i++) {
        resource_t *resource = malloc(sizeof(resource_t));
        memset(resource, 0, sizeof(resource_t));
        Q_strncpy(resource->szFileName, MSG_ReadString(), sizeof(resource->szFileName));
        resource->type = MSG_ReadByte_inl();
        resource->nIndex = MSG_ReadShort_inl();
        resource->nDownloadSize = MSG_ReadLong_inl();
        resource->ucFlags = MSG_ReadByte_inl() & ~RES_WASMISSING;
        resource->pNext = NULL;
        resource->pPrev = NULL;
        if (resource->ucFlags & RES_CUSTOM) MSG_ReadBuf_inl(16, resource->rgucMD5_hash);
        SV_AddToResourceList(resource, &host_client->resourcesneeded);
    }
    if (COM_SizeofResourceList(&host_client->resourcesneeded, &ri) && sv_allowupload.value != 0) SV_EstimateNeededResources();
    host_client->uploading = TRUE;
    host_client->uploaddoneregistering = FALSE;
    SV_BatchUploadRequest(host_client);
}
