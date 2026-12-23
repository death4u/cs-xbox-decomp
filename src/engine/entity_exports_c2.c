/* entity_exports_c2.c: names and addresses of the game DLL's functions (sys_dll.cpp, decompiled from default.xbe).  The tables of the
 * DLLs are empty on the Xbox; what counts is the export table of export_table_c2.c. */
#include "resource_c2.h"
#include "extension_dll_c2.h"
#include "export_table_c2.h"
void Con_Printf(const char *format, ...);

/* the name of an exported function */
static const char *FindAddressInTable(const extensiondll_t *pDll, unsigned function)
{
    for (int i = 0; i < pDll->functionCount; i++)
        if (pDll->functionTable[i].pFunction == function) return pDll->functionTable[i].pFunctionName;
    return NULL;
}

/* 0AC540: NameForFunction (engine function of the game DLL) */
const char *NameForFunction(unsigned function)
{
    StdTree *exports;
    NameMapNode *node, *end;
    for (int i = 0; i < g_iextdllMac; i++) {
        const char *name = FindAddressInTable(&g_rgextdll[i], function);
        if (name) return name;
    }
    exports = ExportTable_Get();
    end = exports->head;
    for (node = end->left; node != end; NameMap_Increment(&node))
        if ((unsigned)node->value == function) {
            if (node->name) return node->name;
            break;
        }
    Con_Printf("Can't find address: %08lx\n", function);
    return NULL;
}

/* 0AC5E0: GetEntityInit (the function that creates an entity of this class) */
void *GetEntityInit(const char *pClassName)
{
    for (int i = 0; i < g_iextdllMac; i++) {
        void *function = GetDispatch(pClassName);
        if (function) return function;
    }
    return NULL;
}
