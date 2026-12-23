/* hashpak_w38.c - hashpak.c continued (agent w38; w34 did the queue, HPAK_AddLump and HPAK_CheckSize) */
#include "w38.h"

/* Q_strncmp(stamp, "HPAK", 4) as the compiler inlines it */
static int HPAK_BadStamp_w38(const char *stamp)
{
    static const char hpak[] = "HPAK";
    int i;
    for (i = 0; i < 4; i++) {
        if (stamp[i] != hpak[i])
            return 1;
        if (!stamp[i])
            break;
    }
    return 0;
}

/* the 16 bytes of two MD5 hashes, compared from the end as the original does */
static int HPAK_SameHash_w38(const byte *a, const byte *b)
{
    int j;
    for (j = 16; j > 0; j--)
        if (a[j - 1] != b[j - 1])
            return 0;
    return 1;
}

/* 0590B0: HPAK_GetDataPointer - the data of the lump with pResource's MD5 hash: from the host queue, or read
 * from <pakname>.hpk (*pbuffer is malloc'ed) */
int HPAK_GetDataPointer(const char *pakname, w34_resource_t *pResource, byte **pbuffer, int *bufsize)
{
    w34_hpakqueue_t *p;
    byte *pbuf;
    char name[256];
    w34_hpakheader_t header;
    w34_hpakdir_t directory;
    w34_hpakentry_t *entry;
    w20_FileHandle_t fp;
    int i, retval;

    retval = 0;
    if (pbuffer)
        *pbuffer = NULL;
    if (bufsize)
        *bufsize = 0;
    for (p = hash_pak_queue; p; p = p->next) {
        if (Q_stricmp_w38(p->pakname, pakname))
            continue;
        if (!HPAK_SameHash_w38(p->resource.rgucMD5_hash, pResource->rgucMD5_hash))
            continue;
        if (pbuffer) {
            pbuf = malloc(p->datasize);
            if (!pbuf)
                Sys_Error("Error allocating %i bytes for hpak!", p->datasize);
            Q_memcpy(pbuf, p->data, p->datasize);
            *pbuffer = pbuf;
        }
        if (bufsize)
            *bufsize = p->datasize;
        return 1;
    }
    Q_snprintf(name, sizeof name, "%s", pakname);
    COM_DefaultExtension(name, ".hpk");
    fp = FS34_Open(name, "rb");
    if (!fp)
        return 0;
    FS34_Read(&header, sizeof header, fp);
    if (HPAK_BadStamp_w38(header.szFileStamp)) {
        Con_Printf("%s is not an HPAK file\n", name);
        FS34_Close(fp);
        return 0;
    }
    if (header.version != 1) {
        Con_Printf("HPAK_List:  version mismatch\n");
        FS34_Close(fp);
        return 0;
    }
    FS34_Seek(fp, header.nDirectoryOffset, 0);
    FS34_Read(&directory.nEntries, 4, fp);
    if (directory.nEntries < 1 || directory.nEntries > W38_HPAK_MAX_ENTRIES) {
        Con_Printf("ERROR: HPAK had bogus # of directory entries:  %i\n", directory.nEntries);
        FS34_Close(fp);
        return 0;
    }
    directory.p_rgEntries = Mem_ZeroMalloc(sizeof(w34_hpakentry_t) * directory.nEntries);
    FS34_Read(directory.p_rgEntries, sizeof(w34_hpakentry_t) * directory.nEntries, fp);
    for (i = 0; i < directory.nEntries; i++) {
        entry = &directory.p_rgEntries[i];
        if (!HPAK_SameHash_w38(entry->resource.rgucMD5_hash, pResource->rgucMD5_hash))
            continue;
        FS34_Seek(fp, entry->nOffset, 0);
        retval = 1;
        if (pbuffer && entry->nFileLength > 0) {
            if (bufsize)
                *bufsize = entry->nFileLength;
            pbuf = malloc(entry->nFileLength);
            if (!pbuf) {
                Con_Printf("Couln't allocate %i bytes for HPAK entry\n", entry->nFileLength);
                if (bufsize)
                    *bufsize = 0;
                retval = 0;
            } else {
                FS34_Read(pbuf, entry->nFileLength, fp);
                *pbuffer = pbuf;
            }
        }
        break;
    }
    free(directory.p_rgEntries);
    FS34_Close(fp);
    return retval;
}
