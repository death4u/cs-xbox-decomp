/* utlsymbol_c2.h - CUtlSymbol / CUtlSymbolTable (utlsymbol.h of the Valve tier libraries): strings as 16-bit numbers */
#ifndef UTLSYMBOL_C2_H
#define UTLSYMBOL_C2_H
#include "utlvector_c2.h"
typedef unsigned short CUtlSymbol;
#define UTL_INVAL_SYMBOL 0xFFFF
typedef byte (*SymbolLessFunc)(const int *a, const int *b);
typedef struct { unsigned short m_Left, m_Right, m_Parent, m_Tag; int m_Data; } SymbolNode;      /* m_Data: offset of the string */
typedef struct { SymbolLessFunc m_LessFunc; SymbolNode *m_pElements; int m_nAllocated, m_nGrowSize; unsigned short m_Root, m_NumElements, m_FirstFree, m_TotalElements; } SymbolTree;
typedef struct { SymbolTree m_Lookup; CUtlVector m_Strings; } CUtlSymbolTable;
GLOBAL(CUtlSymbolTable *, CUtlSymbol_s_pSymbolTable);        /* 552964 */

void CUtlSymbol_Initialize(void);
CUtlSymbol *CUtlSymbol_Construct(CUtlSymbol *self, const char *pStr);
CUtlSymbolTable *CUtlSymbolTable_Construct(CUtlSymbolTable *self, int initSize, byte caseInsensitive, int growSize);
void CUtlSymbolTable_Destruct(CUtlSymbolTable *self);
CUtlSymbol *CUtlSymbolTable_AddString(CUtlSymbolTable *self, CUtlSymbol *result, const char *string);
int StringPool_InsertMultiple(CUtlVector *self, int num);
void StringPool_GrowVector(CUtlVector *self, int num);
void CUtlVector_PurgeBytes(CUtlVector *self);

/* CUtlSymbolTable::String */
static inline const char *CUtlSymbolTable_String(CUtlSymbolTable *self, CUtlSymbol id)
{
    return id == UTL_INVAL_SYMBOL ? "" : (const char *)self->m_Strings.m_pMemory + self->m_Lookup.m_pElements[id].m_Data;
}
#endif
