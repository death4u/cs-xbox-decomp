/* delta_p4.c - delta.c: DELTA_AddEncoder (agent p4), the game DLL's pfnDeltaAddEncoder */
#include "w38.h"

/* 044EE0: DELTA_AddEncoder - a named conditional encoder, first in the list (an empty name is kept as NULL) */
void DELTA_AddEncoder(char *name, void *conditionalencode)
{
    w38_delta_encoder_t *p = malloc(sizeof(w38_delta_encoder_t));
    char *copy = NULL;
    p->next = NULL;
    p->name = NULL;
    p->conditionalencode = NULL;
    if (name) {
        unsigned len = strlen(name);
        if (len) {
            copy = malloc(len + 1);
            if (copy) memcpy(copy, name, len + 1);
        }
    }
    p->name = copy;
    p->conditionalencode = conditionalencode;
    p->next = g_encoders;
    g_encoders = p;
}
