/* fs_containers_c2.c - the CUtlVector and CUtlRBTree instances of the file system (decompiled from default.xbe) */
#include "filesystem_c2.h"
GLOBAL(PackFileNode, s_PackFileSentinel);        /* 5BDA10 */
GLOBAL(int, s_PackFileSentinelReady);            /* 5C9638 */

/* the files of a pack: 1134D0 Find, 113820 InsertNode, 113B00 InsertAt, ... */
/* 114110: CPackFileEntry_Construct */
void CPackFileEntry_Construct(CPackFileEntry *self) { if (self) self->m_Name = UTL_INVAL_SYMBOL; }
/* 113AB0: PackFileTree_Links */
/* 113D30: PackFileTree_NewNode */
/* 113F70: PackFileTree_RotateLeft */
/* 114040: PackFileTree_RotateRight */
/* 113DC0: PackFileTree_InsertRebalance */
/* 113B00: PackFileTree_InsertAt */
/* 113820: PackFileTree_InsertNode */
/* 1134D0: PackFileTree_Find */
#define RB_TREE PackFileTree
#define RB_NODE PackFileNode
#define RB_INDEX int
#define RB_INVALID (-1)
#define RB_ELEM CPackFileEntry
#define RB_FN(name) PackFileTree_##name
#define RB_SENTINEL s_PackFileSentinel
#define RB_SENTINEL_READY s_PackFileSentinelReady
#define RB_CONSTRUCT(elem) CPackFileEntry_Construct(elem)
#include "utlrbtree_c2.h"

/* 113890: CPackFileEntry_CopyConstruct */
void CPackFileEntry_CopyConstruct(CPackFileEntry *self, const CPackFileEntry *from)
{
    if (!self) return;
    self->m_Name = from->m_Name;
    self->m_nPosition = from->m_nPosition;
    self->m_nLength = from->m_nLength;
}

/* 1134A0: PackFileTree_Insert */
int PackFileTree_Insert(PackFileTree *self, const CPackFileEntry *entry)
{
    int i = PackFileTree_InsertNode(self, entry);
    CPackFileEntry_CopyConstruct(&self->m_pElements[i].m_Data, entry);
    return i;
}

/* 114880: CPackFileEntry_Less */
byte CPackFileEntry_Less(const CPackFileEntry *a, const CPackFileEntry *b) { return a->m_Name < b->m_Name; }

/* 1139B0: CUtlMemory_PurgeFn */
void CUtlMemory_PurgeFn(CUtlVector *self) { CUtlMemory_Purge(self); }

/* the element elem has been appended as a hole: move everything from elem on up by one */
static void ShiftRight(CUtlVector *self, int elem, int elementSize)
{
    int numToMove = self->m_Size - elem - 1;
    char *hole = (char *)self->m_pMemory + elem * elementSize;
    if (numToMove > 0) memmove(hole + elementSize, hole, numToMove * elementSize);
}

static void ShiftLeft(CUtlVector *self, int elem, int elementSize)
{
    int numToMove = self->m_Size - elem - 1;
    char *hole = (char *)self->m_pMemory + elem * elementSize;
    if (numToMove > 0) memmove(hole, hole + elementSize, numToMove * elementSize);
}

/* --- COpenedFile: an open file and its name */
static char *CopyString(const char *string)
{
    char *copy = malloc(strlen(string) + 1);
    return strcpy(copy, string);
}

/* 113290: COpenedFile_CopyConstruct */
void COpenedFile_CopyConstruct(COpenedFile *self, const COpenedFile *from)
{
    self->m_pFile = from->m_pFile;
    self->m_pName = from->m_pName ? CopyString(from->m_pName) : NULL;
}

/* 1132E0: COpenedFile_SetName */
void COpenedFile_SetName(COpenedFile *self, const char *name)
{
    if (self->m_pName) free(self->m_pName);
    self->m_pName = CopyString(name);
}

/* 113BE0: COpenedFile_CopyConstructAt */
void COpenedFile_CopyConstructAt(COpenedFile *self, const COpenedFile *from) { if (self) COpenedFile_CopyConstruct(self, from); }

/* 113B70: OpenedFileVector_GrowVector */
void OpenedFileVector_GrowVector(CUtlVector *self, int num) { CUtlVector_Grow(self, num, sizeof(COpenedFile)); }

/* 113570: OpenedFileVector_AddToTail */
int OpenedFileVector_AddToTail(CUtlVector *self, const COpenedFile *file)
{
    int elem = self->m_Size;
    OpenedFileVector_GrowVector(self, 1);
    ShiftRight(self, elem, sizeof(COpenedFile));
    COpenedFile_CopyConstructAt((COpenedFile *)self->m_pMemory + elem, file);
    return elem;
}

/* 1135C0: OpenedFileVector_FindAndRemove */
void OpenedFileVector_FindAndRemove(CUtlVector *self, const COpenedFile *file)
{
    COpenedFile *files = self->m_pMemory;
    for (int i = 0; i < self->m_Size; i++) {
        if (files[i].m_pFile != file->m_pFile) continue;
        if (files[i].m_pName) free(files[i].m_pName);
        ShiftLeft(self, i, sizeof(COpenedFile));
        self->m_Size--;
        return;
    }
}

/* 1138B0: OpenedFileVector_Destruct */
void OpenedFileVector_Destruct(CUtlVector *self)
{
    for (int i = self->m_Size - 1; i >= 0; i--) {
        char *name = ((COpenedFile *)self->m_pMemory)[i].m_pName;
        if (name) free(name);
    }
    self->m_Size = 0;
    CUtlMemory_Purge(self);
}

/* 113540: OpenedFileVector_DestructFull (the destructor of the memory follows) */
void OpenedFileVector_DestructFull(CUtlVector *self)
{
    OpenedFileVector_Destruct(self);
    CUtlMemory_Purge(self);
}

/* --- FILE pointers of the open packs */
/* 113630: FileVector_Find (-1: not there) */
int FileVector_Find(const CUtlVector *self, void *const *file)
{
    void **files = self->m_pMemory;
    for (int i = 0; i < self->m_Size; i++) if (files[i] == *file) return i;
    return -1;
}

/* 113660: FileVector_FindAndRemove */
void FileVector_FindAndRemove(CUtlVector *self, void *const *file)
{
    void **files = self->m_pMemory;
    for (int i = 0; i < self->m_Size; i++) {
        if (files[i] != *file) continue;
        ShiftLeft(self, i, sizeof(void *));
        self->m_Size--;
        return;
    }
}

/* --- CSearchPath */
/* 113320: CSearchPath_Construct */
CSearchPath *CSearchPath_Construct(CSearchPath *self)
{
    CUtlSymbol symbol;
    self->m_Path = UTL_INVAL_SYMBOL;
    self->m_PathID = UTL_INVAL_SYMBOL;
    self->m_PackFiles.m_LessFunc = CPackFileEntry_Less;
    self->m_PackFiles.m_pElements = NULL;
    self->m_PackFiles.m_nAllocated = 32;
    self->m_PackFiles.m_nGrowSize = 0;
    self->m_PackFiles.m_pElements = malloc(32 * sizeof(PackFileNode));
    self->m_PackFiles.m_Root = self->m_PackFiles.m_FirstFree = -1;
    self->m_PackFiles.m_NumElements = self->m_PackFiles.m_TotalElements = 0;
    CUtlSymbol_Initialize();
    symbol = *CUtlSymbolTable_AddString(CUtlSymbol_s_pSymbolTable, &symbol, "");
    self->m_bIsPackFile = FALSE;
    self->m_bIsMapPath = FALSE;
    self->m_nPackFileTime = 0;
    self->m_nNumPackFiles = 0;
    self->m_Path = symbol;
    return self;
}

/* 113CF0: CSearchPath_ConstructAt */
void CSearchPath_ConstructAt(CSearchPath *self) { if (self) CSearchPath_Construct(self); }

/* 1133D0: CSearchPath_Destruct: closes the pack */
void CSearchPath_Destruct(CSearchPath *self)
{
    if (self->m_bIsPackFile && self->m_hPackFile) {
        FileVector_FindAndRemove(&g_pBaseFileSystem->m_PackFileHandles, &self->m_hPackFile->m_pFile);
        V_IFileSystem_Close(g_pBaseFileSystem, self->m_hPackFile);
    }
    CUtlMemory_Purge((CUtlVector *)&self->m_PackFiles.m_pElements);
}

/* 113C80: SearchPathVector_GrowVector */
void SearchPathVector_GrowVector(CUtlVector *self, int num) { CUtlVector_Grow(self, num, sizeof(CSearchPath)); }

/* 113780: SearchPathVector_AddToTail */
int SearchPathVector_AddToTail(CUtlVector *self)
{
    int elem = self->m_Size;
    SearchPathVector_GrowVector(self, 1);
    ShiftRight(self, elem, sizeof(CSearchPath));
    CSearchPath_ConstructAt((CSearchPath *)self->m_pMemory + elem);
    return elem;
}

/* 1137D0: SearchPathVector_RemoveAll (and free the memory) */
void SearchPathVector_RemoveAll(CUtlVector *self)
{
    for (int i = self->m_Size - 1; i >= 0; i--) CSearchPath_Destruct((CSearchPath *)self->m_pMemory + i);
    self->m_Size = 0;
    CUtlMemory_Purge(self);
}

/* 113720: SearchPathVector_Destruct */
void SearchPathVector_Destruct(CUtlVector *self)
{
    SearchPathVector_RemoveAll(self);
    CUtlMemory_Purge(self);
}

/* --- FindData_t: a search with wildcards that is going on */
/* 113C60: FindData_Construct */
void FindData_Construct(FindData_t *self)
{
    if (!self) return;
    self->m_Wildcard.m_pMemory = NULL;
    self->m_Wildcard.m_nAllocated = 0;
    self->m_Wildcard.m_nGrowSize = 0;
    self->m_Wildcard.m_Size = 0;
}

/* 1139E0: FindData_Destruct */
void FindData_Destruct(FindData_t *self) { CUtlVector_PurgeBytes(&self->m_Wildcard); }

/* 113BF0: FindDataVector_GrowVector */
void FindDataVector_GrowVector(CUtlVector *self, int num) { CUtlVector_Grow(self, num, sizeof(FindData_t)); }

/* 113900: FindDataVector_InsertBefore */
int FindDataVector_InsertBefore(CUtlVector *self, int elem)
{
    FindDataVector_GrowVector(self, 1);
    ShiftRight(self, elem, sizeof(FindData_t));
    FindData_Construct((FindData_t *)self->m_pMemory + elem);
    return elem;
}

/* 1136E0: FindDataVector_FastRemove: the last element takes the place of the removed one */
void FindDataVector_FastRemove(CUtlVector *self, int elem)
{
    FindData_Destruct((FindData_t *)self->m_pMemory + elem);
    if (self->m_Size > 0) {
        FindData_t *data = self->m_pMemory;
        memcpy(&data[elem], &data[self->m_Size - 1], sizeof(FindData_t));
        self->m_Size--;
    }
}

/* 113960: FindDataVector_Destruct */
void FindDataVector_Destruct(CUtlVector *self)
{
    for (int i = self->m_Size - 1; i >= 0; i--) FindData_Destruct((FindData_t *)self->m_pMemory + i);
    self->m_Size = 0;
    CUtlMemory_Purge(self);
}

/* 1136B0: FindDataVector_DestructFull (the destructor of the memory follows) */
void FindDataVector_DestructFull(CUtlVector *self)
{
    FindDataVector_Destruct(self);
    CUtlMemory_Purge(self);
}

/* CUtlVector<FILE *>::AddToTail, inlined in the original */
int FileVector_AddToTail(CUtlVector *self, void *const *file)
{
    int elem = self->m_Size;
    PointerVector_GrowVector(self, 1);
    ShiftRight(self, elem, sizeof(void *));
    void **p = (void **)self->m_pMemory + elem;
    if (p) *p = *file;
    return elem;
}
