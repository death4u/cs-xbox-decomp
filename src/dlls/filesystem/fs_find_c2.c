/* fs_find_c2.c - CBaseFileSystem: FindFirst / FindNext, and the tokenizer of the interface (decompiled from default.xbe) */
#include "fs_base_c2.h"
#include "plat_svt.h"
GLOBAL(byte, s_bBreakSetsReady);                 /* 5BDA21 */
GLOBAL(byte, s_bIgnoreColons);                   /* 5BDA20: is a colon a token of its own? (0 = yes) */
GLOBAL(char, s_BreakSet[256]);                   /* 527730 */
GLOBAL(char, s_BreakSetWithColons[256]);         /* 527630 */

char *ctime_xb(const int *time);

/* 112600: IsWildcardMatch (* and ?, any case) */
int IsWildcardMatch(const char *name, const char *wildcard)
{
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) return FALSE;
    if (strcmp(wildcard, "*.*") == 0) return TRUE;
    while (*wildcard && *name) {
        if (*wildcard == '*') {
            wildcard++;
            if (!*wildcard) return TRUE;
            while (toupper(*wildcard) != toupper(*name))      /* the next place where the rest may start; no way back */
                if (!*++name) return FALSE;
        } else if (*wildcard != '?' && toupper(*wildcard) != toupper(*name)) {
            return FALSE;
        }
        wildcard++;
        name++;
    }
    return !*wildcard && !*name;
}

/* 1126F0: CBaseFileSystem_SearchPakFile: the next name in a pack that matches */
const char *CBaseFileSystem_SearchPakFile(CFileSystem *self, int pathIndex, byte first, const char *pattern)
{
    if (first) SEARCHPATH(self, pathIndex).m_iFindEntry = 0;
    while ((unsigned)SEARCHPATH(self, pathIndex).m_iFindEntry < (unsigned)SEARCHPATH(self, pathIndex).m_PackFiles.m_NumElements) {
        CSearchPath *path = &SEARCHPATH(self, pathIndex);
        const char *fileName = SymbolString(path->m_PackFiles.m_pElements[path->m_iFindEntry].m_Data.m_Name);
        int match = IsWildcardMatch(fileName, pattern);
        SEARCHPATH(self, pathIndex).m_iFindEntry++;
        if (match) return fileName;
    }
    return NULL;
}

/* look for the wildcard in the directory of the current search path */
static int FindFirstInDirectory(CFileSystem *self, FindData_t *find)
{
    FULL_PATH(fullPath, &SEARCHPATH(self, find->m_iSearchPath), (const char *)find->m_Wildcard.m_pMemory);
    find->m_hFind = V_IFileSystem_FS_FindFirstFile(self, fullPath, &find->findData);
    return find->m_hFind != -1;
}

/* 1127A0: CBaseFileSystem_FindFirst */
const char *CBaseFileSystem_FindFirst(CFileSystem *self, const char *pWildCard, int *pHandle)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    int hFind = FindDataVector_InsertBefore(&self->m_FindData, self->m_FindData.m_Size);
    FindData_t *find = (FindData_t *)self->m_FindData.m_pMemory + hFind;
    StringPool_InsertMultiple(&find->m_Wildcard, strlen(pWildCard) + 1);
    strcpy(find->m_Wildcard.m_pMemory, pWildCard);
    FixSlashes((char *)find->m_Wildcard.m_pMemory);
    for (find->m_iSearchPath = 0; find->m_iSearchPath < self->m_SearchPaths.m_Size; find->m_iSearchPath++) {
        if (SEARCHPATH(self, find->m_iSearchPath).m_bIsPackFile) {
            const char *fname = CBaseFileSystem_SearchPakFile(self, find->m_iSearchPath, TRUE, find->m_Wildcard.m_pMemory);
            if (!fname) break;       /* sic: the other search paths are not looked at */
            *pHandle = hFind;
            return fname;
        }
        if (FindFirstInDirectory(self, find)) {
            *pHandle = hFind;
            return find->findData.cFileName;
        }
    }
    /* nothing found: remove the search again */
    FindData_Destruct((FindData_t *)self->m_FindData.m_pMemory + hFind);
    int numToMove = self->m_FindData.m_Size - hFind - 1;
    FindData_t *data = (FindData_t *)self->m_FindData.m_pMemory + hFind;
    if (numToMove > 0) memmove(data, data + 1, numToMove * sizeof(FindData_t));
    self->m_FindData.m_Size--;
    return NULL;
}

/* the name (without directory) of the next match in the pack of the current search path */
static int FindInPack(CFileSystem *self, FindData_t *find, byte first)
{
    const char *fname = CBaseFileSystem_SearchPakFile(self, find->m_iSearchPath, first, find->m_Wildcard.m_pMemory);
    if (!fname) return FALSE;
    strcpy(find->findData.cFileName, strrchr(fname, SLASH) + 1);
    FixSlashes(find->findData.cFileName);
    return TRUE;
}

/* 112A40: CBaseFileSystem_FindNextFileHelper */
byte CBaseFileSystem_FindNextFileHelper(CFileSystem *self, FindData_t *find)
{
    /* more in the current search path? */
    if (SEARCHPATH(self, find->m_iSearchPath).m_bIsPackFile) {
        if (FindInPack(self, find, FALSE)) return TRUE;
    } else if (V_IFileSystem_FS_FindNextFile(self, find->m_hFind, &find->findData)) {
        return TRUE;
    }
    find->m_iSearchPath++;
    if (find->m_hFind != -1) V_IFileSystem_FS_FindClose(self, find->m_hFind);
    find->m_hFind = -1;
    for (; find->m_iSearchPath < self->m_SearchPaths.m_Size; find->m_iSearchPath++) {
        if (SEARCHPATH(self, find->m_iSearchPath).m_bIsPackFile ? FindInPack(self, find, TRUE) : FindFirstInDirectory(self, find)) return TRUE;
    }
    return FALSE;
}

/* 112CB0: CBaseFileSystem_FindNext */
const char *CBaseFileSystem_FindNext(CFileSystem *self, int handle)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!self->m_FindData.m_Size || handle >= self->m_FindData.m_Size) return NULL;
    FindData_t *find = (FindData_t *)self->m_FindData.m_pMemory + handle;
    return CBaseFileSystem_FindNextFileHelper(self, find) ? find->findData.cFileName : NULL;
}

/* 112CF0: CBaseFileSystem_FindIsDirectory */
byte CBaseFileSystem_FindIsDirectory(CFileSystem *self, int handle)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    return ((unsigned)((FindData_t *)self->m_FindData.m_pMemory)[handle].findData.attributes >> 4) & 1;
}

/* 112D10: CBaseFileSystem_FindClose */
void CBaseFileSystem_FindClose(CFileSystem *self, int handle)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!self->m_FindData.m_Size || handle >= self->m_FindData.m_Size) return;
    FindData_t *find = (FindData_t *)self->m_FindData.m_pMemory + handle;
    if (find->m_hFind != -1) V_IFileSystem_FS_FindClose(self, find->m_hFind);
    find->m_hFind = 0;
    find->m_Wildcard.m_Size = 0;
    CUtlMemory_Purge(&find->m_Wildcard);
    FindDataVector_FastRemove(&self->m_FindData, handle);
}

static void InitBreakSet(char *set, const char *characters)
{
    memset(set, 0, 256);
    for (; *characters; characters++) set[(int)*characters] = 1;
}

/* 112D90: InitBreakSets */
void InitBreakSets(void)
{
    if (s_bBreakSetsReady) return;
    InitBreakSet(s_BreakSet, "{}()'");
    InitBreakSet(s_BreakSetWithColons, "{}()':");
    s_bBreakSetsReady = TRUE;
}

/* 112E00: CBaseFileSystem_ParseFile: the next token of a text (COM_Parse); returns where the text goes on, NULL at the end */
char *CBaseFileSystem_ParseFile(CFileSystem *self, char *data, char *pToken, byte *pWasQuoted)
{
    int len = 0;
    if (pWasQuoted) *pWasQuoted = FALSE;
    if (!data) return NULL;
    InitBreakSets();
    const char *breaks = s_bIgnoreColons ? s_BreakSet : s_BreakSetWithColons;
    pToken[0] = '\0';
    for (;;) {
        for (; *data <= ' '; data++) if (!*data) return NULL;        /* skip whitespace */
        if (data[0] != '/' || data[1] != '/') break;
        while (*data && *data != '\n') data++;                       /* skip // comments */
    }
    if (*data == '"') {
        if (pWasQuoted) *pWasQuoted = TRUE;
        char c = data[1];
        data += 2;
        while (c != '"' && c) {
            pToken[len++] = c;
            c = *data++;
        }
        pToken[len] = '\0';
        return data;
    }
    if (breaks[(int)*data]) {        /* a single character */
        pToken[0] = *data;
        pToken[1] = '\0';
        return data + 1;
    }
    do pToken[len++] = *data++;
    while (!breaks[(int)*data] && *data > ' ');
    pToken[len] = '\0';
    return data;
}

/* 112F50: CBaseFileSystem_FileTimeToString */
void CBaseFileSystem_FileTimeToString(CFileSystem *self, char *pString, int maxCharsIncludingTerminator, int fileTime)
{
    strncpy(pString, ctime_xb(&fileTime), maxCharsIncludingTerminator);
    pString[maxCharsIncludingTerminator - 1] = '\0';
}
