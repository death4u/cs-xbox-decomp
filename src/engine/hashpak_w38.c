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

/* 059D80: HPAK_RemoveLump - copies <pak>.hpk to <pak>.hp2 without the lump with pResource's hash, which then
 * replaces the pak.  The Xbox build takes the pak's name from Cmd_Argv(1), not from pakname (only checked) */
void HPAK_RemoveLump(const char *pakname, w34_resource_t *pResource)
{
    char szTempName[256], szOriginalName[256], szFileName[256];
    w20_FileHandle_t fp, tmp;
    w34_hpakdir_t olddir, newdir;
    int i, n;

    if (!pakname || !*pakname || !pResource) {
        Con_Printf("HPAK_RemoveLump:  Invalid arguments\n");
        return;
    }
    HPAK_FlushHostQueue();
    Q_snprintf(szFileName, sizeof szFileName, "%s", Cmd_Argv(1));
    COM_DefaultExtension(szFileName, ".hpk");
    Q_strncpy_w32(szOriginalName, szFileName, 255);
    szOriginalName[255] = 0;
    fp = FS34_Open(szOriginalName, "rb");
    if (!fp) {
        Con_Printf("Error:  couldn't open HPAK file %s for removal.\n", szFileName);
        return;
    }
    COM_StripExtension(szFileName, szTempName);
    COM_DefaultExtension(szTempName, ".hp2");
    tmp = FS34_Open(szTempName, "w+b");
    if (!tmp) {
        FS34_Close(fp);
        Con_Printf("ERROR: couldn't create %s.\n", szTempName);
        return;
    }
    FS34_Seek(fp, 0, 0);
    FS34_Seek(tmp, 0, 0);
    FS34_Read(&hash_pack_header, sizeof hash_pack_header, fp);
    FS34_Write(&hash_pack_header, sizeof hash_pack_header, tmp);
    if (HPAK_BadStamp_w38(hash_pack_header.szFileStamp)) {
        Con_Printf("%s is not an HPAK file\n", szFileName);
        FS34_Close(tmp);
        FS34_Close(fp);
        remove(szTempName);
        return;
    }
    if (hash_pack_header.version != 1) {
        Con_Printf("ERROR: HPAK version outdated\n");
        FS34_Close(tmp);
        FS34_Close(fp);
        remove(szTempName);
        return;
    }
    FS34_Seek(fp, hash_pack_header.nDirectoryOffset, 0);
    FS34_Read(&olddir.nEntries, 4, fp);
    if (olddir.nEntries < 1 || olddir.nEntries > W38_HPAK_MAX_ENTRIES) {
        Con_Printf("ERROR: HPAK had bogus # of directory entries:  %i\n", olddir.nEntries);
        FS34_Close(tmp);
        FS34_Close(fp);
        remove(szTempName);
        return;
    }
    if (olddir.nEntries == 1) {
        Con_Printf("Removing final lump from HPAK, deleting HPAK:\n  %s\n", szOriginalName);
        FS34_Close(tmp);
        FS34_Close(fp);
        remove(szTempName);
        remove(szOriginalName);
        return;
    }
    olddir.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * olddir.nEntries);
    FS34_Read(olddir.p_rgEntries, sizeof(w34_hpakentry_t) * olddir.nEntries, fp);
    newdir.nEntries = olddir.nEntries - 1;
    newdir.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * newdir.nEntries);
    if (!HPAK_FindResource(&olddir, pResource->rgucMD5_hash, NULL)) {
        Con_Printf("ERROR: HPAK doesn't contain specified lump:  %s\n", pResource->szFileName);
        FS34_Close(tmp);
        FS34_Close(fp);
        remove(szTempName);
        return;                     /* (the directories leak) */
    }
    Con_Printf("Removing %s from HPAK %s.\n", pResource->szFileName, szFileName);
    for (i = 0, n = 0; i < olddir.nEntries; i++) {
        if (HPAK_SameHash_w38(olddir.p_rgEntries[i].resource.rgucMD5_hash, pResource->rgucMD5_hash))
            continue;
        newdir.p_rgEntries[n] = olddir.p_rgEntries[i];
        newdir.p_rgEntries[n].nOffset = FS34_Tell(tmp);
        FS34_Seek(fp, olddir.p_rgEntries[i].nOffset, 0);
        COM_CopyFileChunk(tmp, fp, newdir.p_rgEntries[n].nFileLength);
        n++;
    }
    hash_pack_header.nDirectoryOffset = FS34_Tell(tmp);
    FS34_Write(&newdir.nEntries, 4, tmp);
    for (i = 0; i < newdir.nEntries; i++)
        FS34_Write(&newdir.p_rgEntries[i], sizeof(w34_hpakentry_t), tmp);
    FS34_Seek(tmp, 0, 0);
    FS34_Write(&hash_pack_header, sizeof hash_pack_header, tmp);
    FS34_Close(tmp);
    FS34_Close(fp);
    remove(szOriginalName);
    rename(szTempName, szOriginalName);
    free(newdir.p_rgEntries);
    free(olddir.p_rgEntries);
}

/* 05A380: HPAK_ResourceForIndex (ecx = index) - the resource of directory entry index (1-based) of <pakname>.hpk;
 * console commands only */
int HPAK_ResourceForIndex(int index, const char *pakname, w34_resource_t *pResource)
{
    char name[256];
    w34_hpakheader_t header;
    w34_hpakdir_t directory;
    w20_FileHandle_t fp;

    if (cmd_source != 1)
        return 0;
    Q_snprintf(name, sizeof name, "%s", pakname);
    COM_DefaultExtension(name, ".hpk");
    fp = FS34_Open(name, "rb");
    if (!fp) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return 0;
    }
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
    directory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * directory.nEntries);
    if (index < 1 || index > directory.nEntries) {
        Con_Printf("ERROR: HPAK bogus directory entry request:  %i\n", index);
        FS34_Close(fp);
        return 0;                   /* (the directory leaks) */
    }
    FS34_Read(directory.p_rgEntries, sizeof(w34_hpakentry_t) * directory.nEntries, fp);
    *pResource = directory.p_rgEntries[index - 1].resource;
    FS34_Close(fp);
    free(directory.p_rgEntries);
    return 1;
}

/* 05A5E0: HPAK_ResourceForHash - the resource with the MD5 hash, from the host queue or <pakname>.hpk's directory */
int HPAK_ResourceForHash(const char *pakname, const byte *hash, w34_resource_t *pResourceEntry)
{
    w34_hpakqueue_t *p;
    char name[256];
    w34_hpakheader_t header;
    w34_hpakdir_t directory;
    w20_FileHandle_t fp;
    int bFound;

    for (p = hash_pak_queue; p; p = p->next) {
        if (Q_stricmp_w38(p->pakname, pakname))
            continue;
        if (!HPAK_SameHash_w38(p->resource.rgucMD5_hash, hash))
            continue;
        if (pResourceEntry)
            *pResourceEntry = p->resource;
        return 1;
    }
    Q_snprintf(name, sizeof name, "%s", pakname);
    COM_DefaultExtension(name, ".hpk");
    fp = FS34_Open(name, "rb");
    if (!fp) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return 0;
    }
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
    directory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * directory.nEntries);
    FS34_Read(directory.p_rgEntries, sizeof(w34_hpakentry_t) * directory.nEntries, fp);
    bFound = HPAK_FindResource(&directory, hash, pResourceEntry);
    FS34_Close(fp);
    free(directory.p_rgEntries);
    return bFound;
}

/* the resource type names of HPAK_List_f / HPAK_Validate_f (a switch of sprintf's) */
static void HPAK_TypeName_w38(char *type, int t)
{
    switch (t) {
    case 0: sprintf(type, "sound"); break;
    case 1: sprintf(type, "skin"); break;
    case 2: sprintf(type, "model"); break;
    case 3: sprintf(type, "decal"); break;
    case 4: sprintf(type, "generic"); break;
    case 5: sprintf(type, "event"); break;
    default: sprintf(type, "?"); break;
    }
}

/* 05A880: HPAK_List_f - "hpklist <pak>": the directory of a hash pak */
void HPAK_List_f(void)
{
    char name[256], szFileName[256], type[32];
    w34_hpakheader_t header;
    w34_hpakdir_t directory;
    w34_hpakentry_t *entry;
    w20_FileHandle_t fp;
    int i;

    if (cmd_source != 1)
        return;
    HPAK_FlushHostQueue();
    Q_snprintf(name, sizeof name, "%s", Cmd_Argv_w38(1));
    COM_DefaultExtension(name, ".hpk");
    Con_Printf("Contents for %s.\n", name);
    fp = FS34_Open(name, "rb");
    if (!fp) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return;
    }
    FS34_Read(&header, sizeof header, fp);
    if (HPAK_BadStamp_w38(header.szFileStamp)) {
        Con_Printf("%s is not an HPAK file\n", name);
        FS34_Close(fp);
        return;
    }
    if (header.version != 1) {
        Con_Printf("HPAK_List:  version mismatch\n");
        FS34_Close(fp);
        return;
    }
    FS34_Seek(fp, header.nDirectoryOffset, 0);
    FS34_Read(&directory.nEntries, 4, fp);
    if (directory.nEntries < 1 || directory.nEntries > W38_HPAK_MAX_ENTRIES) {
        Con_Printf("ERROR: HPAK had bogus # of directory entries:  %i\n", directory.nEntries);
        FS34_Close(fp);
        return;
    }
    Con_Printf("# of Entries:  %i\n", directory.nEntries);
    Con_Printf("# Type Size FileName : MD5 Hash\n");
    directory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * directory.nEntries);
    FS34_Read(directory.p_rgEntries, sizeof(w34_hpakentry_t) * directory.nEntries, fp);
    for (i = 0; i < directory.nEntries; i++) {
        entry = &directory.p_rgEntries[i];
        COM_FileBase(entry->resource.szFileName, szFileName);
        HPAK_TypeName_w38(type, entry->resource.type);
        Con_Printf("%i: %10s %.2fK %s\n  :  %s\n", i + 1, type,
                   (double)((xreal)entry->resource.nDownloadSize * (1.0f / 1024)), szFileName,
                   MD5_Print(entry->resource.rgucMD5_hash));
    }
    FS34_Close(fp);
    free(directory.p_rgEntries);
}

/* 05ABA0: HPAK_CreatePak - a new hash pak with one lump (from pData or read from fpSource), MD5 checked */
void HPAK_CreatePak(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource)
{
    char name[256];
    w20_FileHandle_t fp;
    w34_md5ctx_t ctx;
    byte md5[16];
    byte *pDiskData;
    int nPos, nDirectoryOffset, i;

    if ((pData && fpSource) || (!pData && !fpSource)) {
        Con_Printf("HPAK_CreatePak, must specify one of pData or fpSource\n");
        return;
    }
    Q_snprintf(name, sizeof name, "%s", pakname);
    COM_DefaultExtension(name, ".hpk");
    Con_Printf("Creating HPAK %s.\n", name);
    fp = FS34_Open(name, "wb");
    if (!fp) {
        Con_Printf("ERROR: couldn't open new .hpk, check access rights to %s.\n", name);
        return;
    }
    Q_memset(&ctx, 0, sizeof ctx);
    ctx.buf[0] = 0x67452301;
    ctx.buf[1] = 0xEFCDAB89;
    ctx.buf[2] = 0x98BADCFE;
    ctx.buf[3] = 0x10325476;
    ctx.bits[0] = 0;
    ctx.bits[1] = 0;
    if (pData) {
        MD5Update(&ctx, pData, pResource->nDownloadSize);
    } else {
        nPos = FS34_Tell(fpSource);
        pDiskData = malloc(pResource->nDownloadSize + 1);
        Q_memset(pDiskData, 0, pResource->nDownloadSize);
        FS34_Read(pDiskData, pResource->nDownloadSize, fpSource);
        FS34_Seek(fpSource, nPos, 0);
        MD5Update(&ctx, pDiskData, pResource->nDownloadSize);
        free(pDiskData);
    }
    MD5Final(md5, &ctx);
    if (!HPAK_SameHash_w38(pResource->rgucMD5_hash, md5)) {
        Con_Printf("HPAK_CreatePak called with bogus lump, md5 mismatch\n");
        Con_Printf("Purported:  %s\n", MD5_Print(pResource->rgucMD5_hash));
        Con_Printf("Actual   :  %s\n", MD5_Print(md5));
        Con_Printf("Ignoring lump addition\n");
        return;                     /* (fp stays open) */
    }
    Q_memset(&hash_pack_header, 0, sizeof hash_pack_header);
    memcpy(hash_pack_header.szFileStamp, "HPAK", 4);   /* Q_strncpy(.., "HPAK", 4): no terminator */
    hash_pack_header.version = 1;
    hash_pack_header.nDirectoryOffset = 0;
    FS34_Write(&hash_pack_header, sizeof hash_pack_header, fp);
    Q_memset(&hash_pack_dir, 0, sizeof hash_pack_dir);
    hash_pack_dir.nEntries = 1;
    hash_pack_dir.p_rgEntries = malloc(sizeof(w34_hpakentry_t));
    Q_memset(hash_pack_dir.p_rgEntries, 0, sizeof(w34_hpakentry_t) * hash_pack_dir.nEntries);
    hash_pack_dir.p_rgEntries[0].resource = *pResource;
    hash_pack_dir.p_rgEntries[0].nOffset = FS34_Tell(fp);
    hash_pack_dir.p_rgEntries[0].nFileLength = pResource->nDownloadSize;
    if (pData)
        FS34_Write(pData, pResource->nDownloadSize, fp);
    else
        COM_CopyFileChunk(fp, fpSource, pResource->nDownloadSize);
    nDirectoryOffset = FS34_Tell(fp);
    FS34_Write(&hash_pack_dir.nEntries, 4, fp);
    for (i = 0; i < hash_pack_dir.nEntries; i++)
        FS34_Write(&hash_pack_dir.p_rgEntries[i], sizeof(w34_hpakentry_t), fp);
    if (hash_pack_dir.p_rgEntries)
        free(hash_pack_dir.p_rgEntries);
    hash_pack_dir.p_rgEntries = NULL;
    hash_pack_dir.nEntries = 0;
    hash_pack_header.nDirectoryOffset = nDirectoryOffset;
    FS34_Seek(fp, 0, 0);
    FS34_Write(&hash_pack_header, sizeof hash_pack_header, fp);
    FS34_Close(fp);
}

/* 05AFB0: HPAK_Remove_f - "hpkremove <hpk> <index>" */
void HPAK_Remove_f(void)
{
    w34_resource_t resource;
    const char *pakname;
    int index;

    if (cmd_source != 1)
        return;
    HPAK_FlushHostQueue();
    if (Cmd_Argc_w38() != 3) {
        Con_Printf("Usage:  hpkremove <hpk> <index>\n");
        return;
    }
    index = Q_atoi(Cmd_Argv_w38(2));
    pakname = Cmd_Argv_w38(1);
    if (HPAK_ResourceForIndex(index, pakname, &resource)) {
        HPAK_RemoveLump(Cmd_Argv(1), &resource);
    } else {
        pakname = Cmd_Argv(1);
        index = Q_atoi(Cmd_Argv(2));
        Con_Printf("Could not locate resource %i in %s\n", index, pakname);
    }
}

/* 05B0F0: HPAK_Validate_f - "hpkval <hpk>": lists the lumps and checks their MD5 hashes */
void HPAK_Validate_f(void)
{
    char name[256], szFileName[256], type[32];
    w34_hpakheader_t header;
    w34_hpakdir_t directory;
    w34_hpakentry_t *entry;
    w20_FileHandle_t fp;
    w34_md5ctx_t ctx;
    byte md5[16];
    byte *pData;
    int i, nDataSize;

    if (cmd_source != 1)
        return;
    HPAK_FlushHostQueue();
    if (Cmd_Argc_w38() != 2) {
        Con_Printf("Usage:  hpkval hpkname\n");
        return;
    }
    Q_snprintf(name, sizeof name, "%s", Cmd_Argv_w38(1));
    COM_DefaultExtension(name, ".hpk");
    Con_Printf("Validating %s.\n", name);
    fp = FS34_Open(name, "rb");
    if (!fp) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return;
    }
    FS34_Read(&header, sizeof header, fp);
    if (HPAK_BadStamp_w38(header.szFileStamp)) {
        Con_Printf("%s is not an HPAK file\n", name);
        FS34_Close(fp);
        return;
    }
    if (header.version != 1) {
        Con_Printf("hpkval:  version mismatch\n");
        FS34_Close(fp);
        return;
    }
    FS34_Seek(fp, header.nDirectoryOffset, 0);
    FS34_Read(&directory.nEntries, 4, fp);
    if (directory.nEntries < 1 || directory.nEntries > W38_HPAK_MAX_ENTRIES) {
        Con_Printf("ERROR: HPAK had bogus # of directory entries:  %i\n", directory.nEntries);
        FS34_Close(fp);
        return;
    }
    Con_Printf("# of Entries:  %i\n", directory.nEntries);
    Con_Printf("# Type Size FileName : MD5 Hash\n");
    directory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * directory.nEntries);
    FS34_Read(directory.p_rgEntries, sizeof(w34_hpakentry_t) * directory.nEntries, fp);
    for (i = 0; i < directory.nEntries; i++) {
        entry = &directory.p_rgEntries[i];
        COM_FileBase(entry->resource.szFileName, szFileName);
        HPAK_TypeName_w38(type, entry->resource.type);
        Con_Printf("%i: %10s %.2fK %s:  ", i + 1, type,
                   (double)((xreal)entry->resource.nDownloadSize * (1.0f / 1024)), szFileName);
        nDataSize = entry->nFileLength;
        if (nDataSize < 1 || nDataSize >= 0x20000) {
            Con_Printf("Unable to MD5 hash data, size invalid:  %i\n", nDataSize);
            continue;
        }
        pData = malloc(nDataSize + 1);
        Q_memset(pData, 0, nDataSize);
        FS34_Seek(fp, entry->nOffset, 0);
        FS34_Read(pData, nDataSize, fp);
        Q_memset(&ctx, 0, sizeof ctx);
        MD5Init(&ctx);
        MD5Update(&ctx, pData, nDataSize);
        MD5Final(md5, &ctx);
        if (HPAK_SameHash_w38(entry->resource.rgucMD5_hash, md5)) {
            Con_Printf(" OK\n");
        } else {
            Con_Printf(" MISMATCHED\n");
            Con_Printf("--------------------\n");
            Con_Printf(" File  :  %s\n", MD5_Print(entry->resource.rgucMD5_hash));
            Con_Printf(" Actual:  %s\n", MD5_Print(md5));
            Con_Printf("--------------------\n");
        }
        if (pData)
            free(pData);
    }
    FS34_Close(fp);
    free(directory.p_rgEntries);
}

/* 05B580: HPAK_Extract_f - "hpkextract <hpk> [all | single index]": writes lumps to hpklmps\lmpNNNN.wad */
void HPAK_Extract_f(void)
{
    char name[256], szFileName[256], type[32], szOutName[0x104];
    w34_hpakheader_t header;
    w34_hpakdir_t directory;
    w34_hpakentry_t *entry;
    w20_FileHandle_t fp, fpOut;
    byte *pData;
    int i, nIndex, nDataSize;

    nIndex = -1;
    if (cmd_source != 1)
        return;
    HPAK_FlushHostQueue();
    if (Cmd_Argc_w38() != 3) {
        Con_Printf("Usage:  hpkextract hpkname [all | single index]\n");
        return;
    }
    if (Q_strncasecmp("all", Cmd_Argv_w38(2), 99999))
        nIndex = Q_atoi(Cmd_Argv(2));
    Q_snprintf(name, sizeof name, "%s", Cmd_Argv_w38(1));
    COM_DefaultExtension(name, ".hpk");
    if (nIndex == -1)
        Con_Printf("Extracting all lumps from %s.\n", name);
    else
        Con_Printf("Extracting lump %i from %s\n", nIndex, name);
    fp = FS34_Open(name, "rb");
    if (!fp) {
        Con_Printf("ERROR: couldn't open %s.\n", name);
        return;
    }
    FS34_Read(&header, sizeof header, fp);
    if (HPAK_BadStamp_w38(header.szFileStamp)) {
        Con_Printf("%s is not an HPAK file\n", name);
        FS34_Close(fp);
        return;
    }
    if (header.version != 1) {
        Con_Printf("hpkextract:  version mismatch\n");
        FS34_Close(fp);
        return;
    }
    FS34_Seek(fp, header.nDirectoryOffset, 0);
    FS34_Read(&directory.nEntries, 4, fp);
    if (directory.nEntries < 1 || directory.nEntries > W38_HPAK_MAX_ENTRIES) {
        Con_Printf("ERROR: HPAK had bogus # of directory entries:  %i\n", directory.nEntries);
        FS34_Close(fp);
        return;
    }
    Con_Printf("# of Entries:  %i\n", directory.nEntries);
    Con_Printf("# Type Size FileName : MD5 Hash\n");
    directory.p_rgEntries = malloc(sizeof(w34_hpakentry_t) * directory.nEntries);
    FS34_Read(directory.p_rgEntries, sizeof(w34_hpakentry_t) * directory.nEntries, fp);
    for (i = 0; i < directory.nEntries; i++) {
        entry = &directory.p_rgEntries[i];
        if (nIndex != -1 && nIndex != i)
            continue;
        COM_FileBase(entry->resource.szFileName, szFileName);
        HPAK_TypeName_w38(type, entry->resource.type);
        Con_Printf("Extracting %i: %10s %.2fK %s\n", i + 1, type,
                   (double)((xreal)entry->resource.nDownloadSize * (1.0f / 1024)), szFileName);
        nDataSize = entry->nFileLength;
        if (nDataSize < 1 || nDataSize >= 0x20000) {
            Con_Printf("Unable to extract data, size invalid:  %s\n", nDataSize);   /* (sic: %s) */
            continue;
        }
        pData = malloc(nDataSize + 1);
        Q_memset(pData, 0, nDataSize);
        FS34_Seek(fp, entry->nOffset, 0);
        FS34_Read(pData, nDataSize, fp);
        Q_snprintf(szOutName, sizeof szOutName, "hpklmps\\lmp%04i.wad", i);
        COM_FixSlashes(szOutName);
        COM_CreatePath(szOutName);
        fpOut = FS34_Open(szOutName, "wb");
        if (fpOut) {
            FS34_Write(pData, nDataSize, fpOut);
            FS34_Close(fpOut);
        } else {
            Con_Printf("Error creating lump file %s\n", szOutName);
        }
        if (pData)
            free(pData);
    }
    FS34_Close(fp);
    free(directory.p_rgEntries);
}
