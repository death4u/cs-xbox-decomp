/* utlsymbol_c2.c - CUtlSymbol / CUtlSymbolTable (decompiled from default.xbe; the file system keeps its path names in one) */
#include "utlsymbol_c2.h"
GLOBAL(const char *, s_pSearchString);           /* 5622B0: the string that is looked up ... */
GLOBAL(CUtlSymbolTable *, s_pSearchTable);       /* 5622B4: ... and in which table */
GLOBAL(byte, s_bSymbolsInitialized);             /* 5BDA3C */
GLOBAL(SymbolNode, s_SymbolSentinel);            /* 5BDA34 */
GLOBAL(int, s_SymbolSentinelReady);              /* 5C9630 */
enum { MAX_STRING_POOL_SIZE = 256, SEARCH_STRING = -1 };

/* the instance of the tree */
/* 115EC0: SymbolTree_Links */
/* 115FC0: SymbolTree_NewNode */
/* 116210: SymbolTree_RotateLeft */
/* 1162F0: SymbolTree_RotateRight */
/* 116050: SymbolTree_InsertRebalance */
/* 115F20: SymbolTree_InsertAt */
/* 115E40: SymbolTree_InsertNode */
/* 115DC0: SymbolTree_Find */
#define RB_TREE SymbolTree
#define RB_NODE SymbolNode
#define RB_INDEX unsigned short
#define RB_INVALID UTL_INVAL_SYMBOL
#define RB_ELEM int
#define RB_FN(name) SymbolTree_##name
#define RB_SENTINEL s_SymbolSentinel
#define RB_SENTINEL_READY s_SymbolSentinelReady
#define RB_CONSTRUCT(elem) ((void)0)
#include "utlrbtree_c2.h"

static const char *SearchString(const int *offset) { return *offset == SEARCH_STRING ? s_pSearchString : (const char *)s_pSearchTable->m_Strings.m_pMemory + *offset; }

/* 115BA0: CUtlSymbolTable_SymLess */
byte CUtlSymbolTable_SymLess(const int *a, const int *b) { return strcmp(SearchString(a), SearchString(b)) < 0; }

/* 115C20: CUtlSymbolTable_SymLessi */
byte CUtlSymbolTable_SymLessi(const int *a, const int *b) { return stricmp(SearchString(a), SearchString(b)) < 0; }

/* 115C70: CUtlSymbolTable_Construct */
CUtlSymbolTable *CUtlSymbolTable_Construct(CUtlSymbolTable *self, int initSize, byte caseInsensitive, int growSize)
{
    self->m_Lookup.m_LessFunc = caseInsensitive ? CUtlSymbolTable_SymLessi : CUtlSymbolTable_SymLess;
    self->m_Lookup.m_pElements = NULL;
    self->m_Lookup.m_nAllocated = initSize;
    self->m_Lookup.m_nGrowSize = growSize;
    if (initSize) self->m_Lookup.m_pElements = malloc(initSize * sizeof(SymbolNode));
    self->m_Lookup.m_Root = self->m_Lookup.m_FirstFree = UTL_INVAL_SYMBOL;
    self->m_Lookup.m_NumElements = self->m_Lookup.m_TotalElements = 0;
    self->m_Strings.m_pMemory = NULL;
    self->m_Strings.m_nAllocated = 0;
    self->m_Strings.m_nGrowSize = MAX_STRING_POOL_SIZE;
    self->m_Strings.m_Size = 0;
    return self;
}

/* 1139F0: CUtlVector_PurgeBytes (~CUtlVector<char>: RemoveAll, Purge and the destructor of the memory) */
void CUtlVector_PurgeBytes(CUtlVector *self)
{
    self->m_Size = 0;
    CUtlMemory_Purge(self);
    CUtlMemory_Purge(self);
}

/* 115CE0: CUtlSymbolTable_Destruct */
void CUtlSymbolTable_Destruct(CUtlSymbolTable *self)
{
    CUtlVector_PurgeBytes(&self->m_Strings);
    CUtlMemory_Purge((CUtlVector *)&self->m_Lookup.m_pElements);
}

/* 113A40: StringPool_GrowVector */
void StringPool_GrowVector(CUtlVector *self, int num) { CUtlVector_Grow(self, num, 1); }

/* 113460: StringPool_InsertMultiple: room for num bytes at the end; returns where */
int StringPool_InsertMultiple(CUtlVector *self, int num)
{
    int idx = self->m_Size;
    if (num == 0) return idx;
    StringPool_GrowVector(self, num);
    int numToMove = self->m_Size - idx - num;     /* always 0: nothing lies behind the end */
    if (numToMove > 0 && num > 0) memmove((char *)self->m_pMemory + idx + num, (char *)self->m_pMemory + idx, numToMove);
    return idx;
}

/* 115D10: CUtlSymbolTable_AddString: the number of a string, which is added if it is new */
CUtlSymbol *CUtlSymbolTable_AddString(CUtlSymbolTable *self, CUtlSymbol *result, const char *string)
{
    if (!string) {
        *result = UTL_INVAL_SYMBOL;
        return result;
    }
    int offset = SEARCH_STRING;
    s_pSearchString = string;
    s_pSearchTable = self;
    CUtlSymbol id = SymbolTree_Find(&self->m_Lookup, &offset);
    if (id == UTL_INVAL_SYMBOL) {
        int len = strlen(string) + 1;
        offset = StringPool_InsertMultiple(&self->m_Strings, len + 1);
        memcpy((char *)self->m_Strings.m_pMemory + offset, string, len);
        id = SymbolTree_InsertNode(&self->m_Lookup, &offset);
        self->m_Lookup.m_pElements[id].m_Data = offset;
    }
    *result = id;
    return result;
}

/* 115AE0: CUtlSymbol_Initialize: the table all CUtlSymbols share */
void CUtlSymbol_Initialize(void)
{
    if (s_bSymbolsInitialized) return;
    CUtlSymbolTable *table = malloc(sizeof(CUtlSymbolTable));
    if (table) CUtlSymbolTable_Construct(table, 32, FALSE, 0);
    CUtlSymbol_s_pSymbolTable = table;
    s_bSymbolsInitialized = TRUE;
}

/* 115B70: CUtlSymbol_Construct */
CUtlSymbol *CUtlSymbol_Construct(CUtlSymbol *self, const char *pStr)
{
    CUtlSymbol id;
    CUtlSymbol_Initialize();
    *self = *CUtlSymbolTable_AddString(CUtlSymbol_s_pSymbolTable, &id, pStr);
    return self;
}
