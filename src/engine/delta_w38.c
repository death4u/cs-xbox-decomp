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
