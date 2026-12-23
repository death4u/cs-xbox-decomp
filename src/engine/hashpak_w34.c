/* hashpak_w34.c - hashpak.c (agent w34): the hash paks (custom.hpk: the players' logos and sprays by MD5) */
#include "w34.h"

/* COM_FixSlashes, inlined: '/' -> '\\' */
static void COM_FixSlashes_hpk_w34(char *pname)
{
    for (; *pname; pname++)
        if (*pname == '/')
            *pname = '\\';
}

/* 059490: HPAK_FindResource (eax = pDir, edx = hash) - the directory entry with the MD5 hash (copied out) */
int HPAK_FindResource(w34_hpakdir_t *pDir, const byte *hash, w34_resource_t *pResourceEntry)
{
    int i, j;
    for (i = 0; i < pDir->nEntries; i++) {
        for (j = 16; j > 0; j--)
            if (hash[j - 1] != pDir->p_rgEntries[i].resource.rgucMD5_hash[j - 1])
                break;
        if (j == 0) {
            if (pResourceEntry)
                *pResourceEntry = pDir->p_rgEntries[i].resource;
            return 1;
        }
    }
    return 0;
}

/* 059500: HPAK_AddToQueue (eax = pakname) - queues a lump for HPAK_FlushHostQueue (data copied from pData or read
 * from fpSource) */
void HPAK_AddToQueue(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource)
{
    w34_hpakqueue_t *n;
    char *s;
    int len;

    n = malloc(sizeof(w34_hpakqueue_t));
    if (!n)
        Sys_Error("Unable to allocate %i bytes for hpak queue!", (int)sizeof(w34_hpakqueue_t));
    memset(n, 0, sizeof(w34_hpakqueue_t));
    s = NULL;
    if (pakname) {
        len = strlen(pakname);
        if (len) {
            s = malloc(len + 1);
            if (s)
                memcpy(s, pakname, len + 1);
        }
    }
    n->pakname = s;
    n->resource = *pResource;
    n->datasize = pResource->nDownloadSize;
    n->data = malloc(pResource->nDownloadSize);
    if (!n->data)
        Sys_Error("Unable to allocate %i bytes for hpak queue!", n->datasize);
    if (pData)
        Q_memcpy(n->data, pData, n->datasize);
    else if (fpSource)
        FS34_Read(n->data, n->datasize, fpSource);
    else
        Sys_Error("Add to Queue called without data or file pointer!");
    n->next = hash_pak_queue;
    hash_pak_queue = n;
}

/* 0596E0: HPAK_FlushHostQueue - writes the queued lumps into their hash paks (HPAK_AddLump inlined: the lump goes
 * into <pak>.hp2 with the directory sorted by MD5, which then replaces <pak>.hpk) */
void HPAK_FlushHostQueue(void)
{
    w34_hpakqueue_t *p;
    const char *pakname;
    w34_resource_t *pResource;
    void *pData;
    w34_md5ctx_t ctx;
    byte md5[16];
    char srcname[256], dstname[256], szOriginalPath[256];
    w20_FileHandle_t iRead, iWrite;
    w34_hpakdir_t olddirectory, newdirectory;
    w34_hpakentry_t *pNewEntry;
    int i, j, size;

    while ((p = hash_pak_queue) != NULL) {
        hash_pak_queue = p->next;
        pakname = p->pakname;
        pResource = &p->resource;
        pData = p->data;
        if (!pakname) {
            Con_Printf("HPAK_AddLump called with invalid arguments:  no .pak filename\n");
            goto next;
        }
        if (!pResource) {
            Con_Printf("HPAK_AddLump called with invalid arguments:  no lump to add\n");
            goto next;
        }
        if (!pData) {
            Con_Printf("HPAK_AddLump called with invalid arguments:  no file handle\n");
            goto next;
        }
        if (pResource->nDownloadSize < 1024 || pResource->nDownloadSize > 0x20000) {
            Con_Printf("HPAK_AddLump called with bogus lump, size:  %i\n", pResource->nDownloadSize);
            goto next;
        }
        Q_memset(&ctx, 0, sizeof ctx);
        ctx.bits[0] = 0;
        ctx.bits[1] = 0;
        ctx.buf[0] = 0x67452301;
        ctx.buf[1] = 0xEFCDAB89;
        ctx.buf[2] = 0x98BADCFE;
        ctx.buf[3] = 0x10325476;
        MD5Update(&ctx, pData, pResource->nDownloadSize);
        MD5Final(md5, &ctx);
        for (j = 16; j > 0; j--)
            if (pResource->rgucMD5_hash[j - 1] != md5[j - 1])
                break;
        if (j) {
            Con_Printf("HPAK_AddLump called with bogus lump, md5 mismatch\n");
            Con_Printf("Purported:  %s\n", MD5_Print(pResource->rgucMD5_hash));
            Con_Printf("Actual   :  %s\n", MD5_Print(md5));
            Con_Printf("Ignoring lump addition\n");
            goto next;
        }
        Q_snprintf(srcname, sizeof srcname, "%s", pakname);
        COM_DefaultExtension(srcname, ".hpk");
        COM_FixSlashes(srcname);
        Q_strncpy_w32(szOriginalPath, srcname, 255);
        szOriginalPath[255] = 0;
        iRead = FS34_Open(srcname, "rb");
        if (!iRead) {
            HPAK_CreatePak(pakname, pResource, pData, NULL);
            goto next;
        }
        COM_StripExtension(srcname, dstname);
        COM_DefaultExtension(dstname, ".hp2");
        iWrite = FS34_Open(dstname, "ab");
        if (!iWrite) {
            FS34_Close(iRead);
            Con_Printf("ERROR: couldn't open %s.\n", srcname);
            goto next;
        }
        FS34_Read(&hash_pack_header, sizeof hash_pack_header, iRead);
        if (hash_pack_header.version != 1) {
            FS34_Close(iRead);
            FS34_Close(iWrite);
            remove(dstname);
            Con_Printf("Invalid .hpk version in HPAK_AddLump\n");
            goto next;
        }
        FS34_Seek(iRead, 0, 2);
        size = FS34_Tell(iRead);
        FS34_Seek(iRead, 0, 0);
        COM_CopyFileChunk(iWrite, iRead, size);
        FS34_Seek(iRead, hash_pack_header.nDirectoryOffset, 0);
        FS34_Read(&olddirectory.nEntries, sizeof(int), iRead);
        if (olddirectory.nEntries < 0 || olddirectory.nEntries > 0x8000) {
            Con_Printf("ERROR: .hpk had bogus # of directory entries:  %i\n", olddirectory.nEntries);
            FS34_Close(iRead);
            FS34_Close(iWrite);
            remove(dstname);
            goto next;
        }
        olddirectory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * (olddirectory.nEntries + 1));
        FS34_Read(olddirectory.p_rgEntries, sizeof(w34_hpakentry_t) * olddirectory.nEntries, iRead);
        FS34_Close(iRead);
        if (HPAK_FindResource(&olddirectory, pResource->rgucMD5_hash, NULL)) {
            FS34_Close(iWrite);
            remove(dstname);
            free(olddirectory.p_rgEntries);
            goto next;
        }
        newdirectory.nEntries = olddirectory.nEntries + 1;
        newdirectory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * newdirectory.nEntries);
        Q_memset(newdirectory.p_rgEntries, 0, sizeof(w34_hpakentry_t) * newdirectory.nEntries);
        Q_memcpy(newdirectory.p_rgEntries, olddirectory.p_rgEntries, sizeof(w34_hpakentry_t) * olddirectory.nEntries);
        pNewEntry = NULL;
        for (i = 0; i < olddirectory.nEntries; i++) {
            for (j = 16; j > 0; j--)
                if (pResource->rgucMD5_hash[j - 1] != olddirectory.p_rgEntries[i].resource.rgucMD5_hash[j - 1])
                    break;
            if (j) {
                pNewEntry = &newdirectory.p_rgEntries[i];
                for (; i < olddirectory.nEntries; i++)
                    newdirectory.p_rgEntries[i + 1] = olddirectory.p_rgEntries[i];
                break;
            }
        }
        if (!pNewEntry)
            pNewEntry = &newdirectory.p_rgEntries[newdirectory.nEntries - 1];
        Q_memset(pNewEntry, 0, sizeof(w34_hpakentry_t));
        FS34_Seek(iWrite, hash_pack_header.nDirectoryOffset, 0);
        pNewEntry->resource = *pResource;
        pNewEntry->nOffset = FS34_Tell(iWrite);
        pNewEntry->nFileLength = pResource->nDownloadSize;
        FS34_Write(pData, pResource->nDownloadSize, iWrite);
        hash_pack_header.nDirectoryOffset = FS34_Tell(iWrite);
        FS34_Write(&newdirectory.nEntries, sizeof(int), iWrite);
        for (i = 0; i < newdirectory.nEntries; i++)
            FS34_Write(&newdirectory.p_rgEntries[i], sizeof(w34_hpakentry_t), iWrite);
        if (newdirectory.p_rgEntries)
            free(newdirectory.p_rgEntries);
        if (olddirectory.p_rgEntries)
            free(olddirectory.p_rgEntries);
        FS34_Seek(iWrite, 0, 0);
        FS34_Write(&hash_pack_header, sizeof hash_pack_header, iWrite);
        FS34_Close(iWrite);
        remove(szOriginalPath);
        rename(dstname, szOriginalPath);
next:
        free(p->pakname);
        free(p->data);
        free(p);
    }
}

/* 05BAB0: HPAK_CheckSize (ecx = pakname) - deletes the hash pak when it outgrew hpk_maxsize (MB) */
void HPAK_CheckSize(const char *pakname)
{
    char fullname[256];
    float maxSize, actualSize;
    w20_FileHandle_t hfile;

    if (hpk_maxsize.value == 0.0f || !pakname)
        return;
    if (hpk_maxsize.value < 0.0f) {
        Con_Printf("hpk_maxsize < 0, setting to 0\n");
        Cvar_DirectSet(&hpk_maxsize, "0");
        return;
    }
    Q_snprintf(fullname, sizeof fullname, "%s", pakname);
    COM_DefaultExtension(fullname, ".hpk");
    COM_FixSlashes_hpk_w34(fullname);
    maxSize = hpk_maxsize.value * 1000000.0f;
    actualSize = 0.0f;
    hfile = FS34_Open(fullname, "rb");
    if (hfile) {
        actualSize = (float)(unsigned int)FS34_Size(hfile);
        FS34_Close(hfile);
    }
    if (actualSize >= maxSize) {
        Con_Printf("Server: Size of %s > %f MB, deleting.\n", fullname, (double)hpk_maxsize.value);
        Log_Printf("Server: Size of %s > %f MB, deleting.\n", fullname, (double)hpk_maxsize.value);
        FS34_RemoveFile(fullname);
    }
}
