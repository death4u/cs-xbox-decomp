/* cl_ents_w5.c - client entities (GoldSrc cl_ents.c; decompiled from default.xbe) */
#include "cl_ents_w5.h"

/* 023200: CL_EntityTeleported (eax = ent) - moved more than 128 units along an axis (in the positive direction only,
 * as the original compares without fabs) since the previous state */
int CL_EntityTeleported(void *ent)
{
    float d[3];
    d[0] = EV(ent, ENT_CURSTATE + ES_ORIGIN)[0] - EV(ent, ENT_PREVSTATE + ES_ORIGIN)[0];
    d[1] = EV(ent, ENT_CURSTATE + ES_ORIGIN)[1] - EV(ent, ENT_PREVSTATE + ES_ORIGIN)[1];
    d[2] = EV(ent, ENT_CURSTATE + ES_ORIGIN)[2] - EV(ent, ENT_PREVSTATE + ES_ORIGIN)[2];
    for (int i = 0; i < 3; i++)
        if (d[i] > 128.0) return 1;
    return 0;
}

/* 0266E0: CL_UpdatePositions (eax = ent) - the current state into the next slot of the position history */
void CL_UpdatePositions(void *ent)
{
    int cp = (EF(ent, ENT_CURRENT_POSITION, int) + 1) & 31;
    EF(ent, ENT_CURRENT_POSITION, int) = cp;
    ufloat *ph = EV(ent, ENT_PH + cp * 0x1C);
    ph[4] = EV(ent, ENT_CURSTATE + ES_ANGLES)[0];
    ph[5] = EV(ent, ENT_CURSTATE + ES_ANGLES)[1];
    ph[6] = EV(ent, ENT_CURSTATE + ES_ANGLES)[2];
    ph[1] = EV(ent, ENT_CURSTATE + ES_ORIGIN)[0];
    ph[2] = EV(ent, ENT_CURSTATE + ES_ORIGIN)[1];
    ph[3] = EV(ent, ENT_CURSTATE + ES_ORIGIN)[2];
    ph[0] = EF(ent, ENT_CURSTATE + ES_ANIMTIME, float);
}

model_t *CL_GetModelByIndex(int index) W5O(CL_GetModelByIndex); /* 02C200 (edi = index) */
void R_UpdateLatchedVars(void *ent) W5O(R_UpdateLatchedVars);    /* 092350 (eax = ent): its C is in r_studio_api_c2.c (p4: was declared as R_ResetLatched, 092430) */

/* 023260: CL_ProcessEntityUpdate (esi = ent) - after a new state arrived: model, angles, animtime of brush models
 * and non-animating movetypes, latched state on a jump in time, the player's pitch, origin/angles/attachments */
void CL_ProcessEntityUpdate(void *ent)
{
    EF(ent, ENT_INDEX, int) = EF(ent, ENT_CURSTATE + ES_NUMBER, short);
    model_t *m = CL_GetModelByIndex(EF(ent, ENT_CURSTATE + ES_MODELINDEX, int));
    EF(ent, ENT_MODEL, model_t *) = m;
    ufloat *angles = EV(ent, ENT_CURSTATE + ES_ANGLES);
    NormalizeAngles(angles);
    if (m && *(char *)m == '*')
        EF(ent, ENT_CURSTATE + ES_ANIMTIME, float) = EF(ent, ENT_CURSTATE + ES_MSG_TIME, float);
    else {
        unsigned char mt = EF(ent, ENT_CURSTATE + ES_MOVETYPE, unsigned char);
        if (mt != 4 && mt != 0 && mt != 3 && mt != 5)
            EF(ent, ENT_CURSTATE + ES_ANIMTIME, float) = EF(ent, ENT_CURSTATE + ES_MSG_TIME, float);
    }
    int a = Q_ftol(EF(ent, ENT_CURSTATE + ES_ANIMTIME, float) * (xreal)-1000.0);
    int b = Q_ftol(EF(ent, ENT_PREVSTATE + ES_ANIMTIME, float) * (xreal)-1000.0);
    int d = b - a;
    if (d < 0) d = -d;
    if (d > 1 || !EF(ent, ENT_CURSTATE + ES_MOVETYPE, unsigned char)) {
        R_UpdateLatchedVars(ent);
        CL_UpdatePositions(ent);
    }
    if (EF(ent, ENT_PLAYER, int)) angles[0] = angles[0] * (xreal)(-1.0 / 3);
    ufloat *o = EV(ent, ENT_CURSTATE + ES_ORIGIN);
    for (int i = 0; i < 3; i++) EV(ent, ENT_ORIGIN)[i] = o[i];
    for (int i = 0; i < 3; i++) EV(ent, ENT_ANGLES)[i] = angles[i];
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < 3; i++) EV(ent, ENT_ATTACHMENT + 12 * k)[i] = o[i];
}
