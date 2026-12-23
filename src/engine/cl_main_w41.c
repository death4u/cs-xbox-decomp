/* cl_main_w41.c - cl_main.c continued (CL_ProcessFile), agent w41 */
#include <stddef.h>
#include "cl_w41.h"

/* 0285F0: CL_ProcessFile - a download finished: the file "!" is kept as is; a custom file (!MD5<hash>, its data in
 * the channel's temp buffer) whose MD5 matches goes into custom.hpk; the resource moves to the on-hand list, and when
 * nothing is needed any more the resources are registered with the server */
void CL_ProcessFile(int successful_download, const char *filename)
{
    const char *pfilename;
    resource_t *p, *next;
    byte hash[16];
    MD5Context_t ctx;
    sizebuf_t msg;
    byte data[0x4000];
    int i, size;

    if (filename && filename[0] != '!')
        Con_Printf("processing %s\n", filename);
    if (filename[0] == '!' && !strcmp(filename, "!")) {
        if (!cls_netchan_tempbuffer || !successful_download) {
            cl_liveVerifyPending = 0;
            CL_Disconnect();
            return;
        }
        if (cls_785BA0)
            free(cls_785BA0);
        cls_785BA4 = cls_netchan_tempbuffersize;
        cls_785BA0 = Mem_ZeroMalloc(cls_785BA4);
        Q_memcpy(cls_785BA0, cls_netchan_tempbuffer, cls_785BA4);
        free(cls_netchan_tempbuffer);
        cls_netchan_tempbuffer = NULL;
        cls_netchan_tempbuffersize = 0;
        return;
    }
    pfilename = filename;
    if (!Q_strncasecmp("sound/", filename, (int)sizeof("sound/") - 1))
        pfilename = filename + sizeof("sound/") - 1;
    for (p = cl_resourcesneeded.pNext; p != &cl_resourcesneeded; p = next) {
        next = p->pNext;
        if (!Q_strncasecmp("!MD5", filename, 4)) {
            COM_HexConvert(filename + 4, 32, hash);
            for (i = 16; i > 0; i--)
                if (p->rgucMD5_hash[i - 1] != hash[i - 1])
                    break;
            if (i)
                continue;
        } else if (p->type == T_GENERIC_W41 ? Q_strncasecmp(filename, p->szFileName, 99999)
                                            : Q_strncasecmp(pfilename, p->szFileName, 99999)) {
            continue;
        }
        /* found */
        if (successful_download)
            p->ucFlags &= ~RES_WASMISSING;
        if (filename[0] == '!') {
            if (!cls_netchan_tempbuffer)
                goto done;
            size = p->nDownloadSize;
            if (size != cls_netchan_tempbuffersize) {
                Con_Printf("CL_ProcessFile:  Downloaded %i bytes for purported %i byte file, ignoring download\n",
                           cls_netchan_tempbuffersize, size);
            } else if (p->ucFlags & RES_CUSTOM) {
                if (size < 0x400 || size > 0x20000) {
                    Con_Printf("HPAK_AddLump called with bogus lump, size:  %i\n", size);
                } else {
                    Q_memset(&ctx, 0, sizeof(ctx));
                    MD5Init(&ctx);
                    MD5Update(&ctx, cls_netchan_tempbuffer, size);
                    MD5Final(hash, &ctx);
                    for (i = 16; i > 0; i--)
                        if (p->rgucMD5_hash[i - 1] != hash[i - 1])
                            break;
                    if (!i) {
                        HPAK_AddToQueue("custom.hpk", p, cls_netchan_tempbuffer, NULL);
                    } else {
                        Con_Printf("HPAK_AddLump called with bogus lump, md5 mismatch\n");
                        Con_Printf("Purported:  %s\n", MD5_Print(p->rgucMD5_hash));
                        Con_Printf("Actual   :  %s\n", MD5_Print(hash));
                        Con_Printf("Ignoring lump addition\n");
                    }
                }
                CL_AddCustomization(p);
            }
        }
        if (cls_netchan_tempbuffer)
            free(cls_netchan_tempbuffer);
    done:
        cls_netchan_tempbuffer = NULL;
        cls_netchan_tempbuffersize = 0;
        CL_RemoveFromResourceList(p);
        CL_AddToResourceList(p, &cl_resourcesonhand);
        break;
    }
    if (cls_state == 1)
        return;
    if (cl_resourcesneeded.pNext == &cl_resourcesneeded) {
        msg.flags = 0;
        msg.buffername = "Resource Registration";
        msg.data = data;
        msg.cursize = 0;
        msg.maxsize = sizeof(data);
        if (CL_PrecacheResources())
            CL_RegisterResources(&msg);
        if (msg.cursize > 0) {
            if (cls_netchan_message.cursize > 0) {
                Netchan_CreateFragments_(cls_netchan, &cls_netchan_message);
                cls_netchan_message.cursize = 0;
            }
            Netchan_CreateFragments_(cls_netchan, &msg);
            Netchan_FragSend(cls_netchan);
        }
    }
    if (cls_netchan_tempbuffer) {
        Con_Printf("CL_ProcessFile: Received a decal %s, but didn't find it in resources needed list!\n", pfilename);
        free(cls_netchan_tempbuffer);
    }
    cls_netchan_tempbuffer = NULL;
    cls_netchan_tempbuffersize = 0;
}

/* 02B2B0: CL_BeginUpload_f - "upload !MD5<hash>": the server asks for our custom decal: send it from custom.hpk
 * (a lump whose hash or data does not match is removed from the pak) */
void CL_BeginUpload_f(void)
{
    const char *name;
    byte hash[16];
    resource_t custResource;
    byte *buf = NULL;
    int size = 0, i;
    MD5Context_t ctx;

    name = Cmd_Argv(1);
    if (!name || !name[0]) {
        Con_Printf("Upload without filename\n");
        return;
    }
    if (cv_cl_allowupload.value == 0.0f) {
        Con_Printf("Ingoring decal upload ( cl_allow_upload is 0 )\n");
        return;
    }
    if (strlen(name) != 36 || Q_strncasecmp("!MD5", name, 4)) {
        Con_Printf("Ingoring upload of non-customization\n");
        return;
    }
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    Q_memset(&custResource, 0, sizeof(custResource));
    COM_HexConvert(name + 4, 32, hash);
    if (!HPAK_ResourceForHash("custom.hpk", hash, &custResource)) {
        Con_Printf("Ingoring customization upload, couldn't find decal locally\n");
        return;
    }
    for (i = 16; i > 0; i--)
        if (hash[i - 1] != custResource.rgucMD5_hash[i - 1])
            break;
    if (i) {
        HPAK_RemoveLump("custom.hpk", &custResource);
        return;
    }
    if (HPAK_GetDataPointer("custom.hpk", &custResource, &buf, &size)) {
        Q_memset(&ctx, 0, sizeof(ctx));
        MD5Init(&ctx);
        MD5Update(&ctx, buf, size);
        MD5Final(hash, &ctx);
        for (i = 16; i > 0; i--)
            if (custResource.rgucMD5_hash[i - 1] != hash[i - 1])
                break;
        if (i) {
            Con_Printf("HPAK_AddLump called with bogus lump, md5 mismatch\n");
            Con_Printf("Purported:  %s\n", MD5_Print(custResource.rgucMD5_hash));
            Con_Printf("Actual   :  %s\n", MD5_Print(hash));
            Con_Printf("Removing conflicting lump\n");
            HPAK_RemoveLump("custom.hpk", &custResource);
            return;
        }
    }
    if (!buf || !size) {
        Con_Printf("Ingoring customization upload, couldn't find decal locally\n");
        return;
    }
    Netchan_CreateFileFragmentsFromBuffer(cls_netchan, name, buf, size);
    Netchan_FragSend(cls_netchan);
    free(buf);
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
}
