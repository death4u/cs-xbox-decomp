/* delta_w38.c - delta.c leftovers (agent w38) */
#include "w38.h"

/* 044F60: DELTA_ClearEncoders */
void DELTA_ClearEncoders(void)
{
    w38_delta_encoder_t *p, *n;

    for (p = g_encoders; p; p = n) {
        n = p->next;
        free(p->name);
        free(p);
    }
    g_encoders = NULL;
}

/* 045770: DELTA_ClearDefinitions */
void DELTA_ClearDefinitions(void)
{
    delta_definition_list_t *p, *n;

    for (p = g_defs; p; p = n) {
        n = p->next;
        free(p->ptypename);
        free(p);
    }
    g_defs = NULL;
}

/* 046000: DELTA_ClearRegistrations (DELTA_FreeDescription inlined) */
void DELTA_ClearRegistrations(void)
{
    w38_delta_registry_t *p, *n;
    w38_delta_t **ppdesc;

    for (p = g_deltaregistry; p; p = n) {
        n = p->next;
        free(p->name);
        ppdesc = &p->pdesc;
        if (*ppdesc && ppdesc && *ppdesc) {
            if ((*ppdesc)->dynamic)
                free((*ppdesc)->pdd);
            free(*ppdesc);
            *ppdesc = NULL;
        }
        free(p);
    }
    g_deltaregistry = NULL;
}

/* 043DA0: DELTA_FindField (eax = pFields) - the field description by name (any case) */
w38_delta_desc_t *DELTA_FindField(w38_delta_t *pFields, const char *pszField)
{
    w38_delta_desc_t *pitem;
    int i;

    pitem = pFields->pdd;
    for (i = 0; i < pFields->fieldCount; i++, pitem++)
        if (!Q_stricmp_w38(pitem->fieldName, pszField))
            return pitem;
    Con_Printf("DELTA_FindField:  Warning, couldn't find %s\n", pszField);
    return NULL;
}

/* 043F00: DELTA_SetField */
void DELTA_SetField(w38_delta_t *pFields, const char *fieldname)
{
    w38_delta_desc_t *p = DELTA_FindField(pFields, fieldname);
    if (p)
        p->flags |= W38_FDT_MARK;
}

/* 043F20: DELTA_UnsetField */
void DELTA_UnsetField(w38_delta_t *pFields, const char *fieldname)
{
    w38_delta_desc_t *p = DELTA_FindField(pFields, fieldname);
    if (p)
        p->flags &= ~W38_FDT_MARK;
}

/* 043F40: DELTA_SetFieldByIndex */
void DELTA_SetFieldByIndex(w38_delta_t *pFields, int fieldNumber)
{
    pFields->pdd[fieldNumber].flags |= W38_FDT_MARK;
}

/* 043F60: DELTA_UnsetFieldByIndex */
void DELTA_UnsetFieldByIndex(w38_delta_t *pFields, int fieldNumber)
{
    pFields->pdd[fieldNumber].flags &= ~W38_FDT_MARK;
}
