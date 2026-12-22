#ifndef CS_WEAPONS_W7_H
#define CS_WEAPONS_W7_H
/* cs_weapons_w7.h: additions to cs_weapons.h by agent w7 (candidates to merge into it) */
#include "cs_weapons.h"

/* W_ShootBulletEx with the scale of the punch angle in the event's iparams (100 in most weapons) */
static inline void W_ShootBulletP(CBasePlayerWeapon *w, float flSpread, float flDamage, float flBulletType, int iPenetration,
                                  float flRangeModifier, unsigned short usFireEvent, int bparam1, int bparam2, float punchscale)
{
    FireBullets3Args args;
    float evangles[3];
    W_FireBullets(w, 1, flSpread, flDamage, flBulletType, iPenetration, flRangeModifier, 0.0f, &args, evangles);
    entvars_t *pev = w->m_pPlayer->pev;
    int ipx = (int)(pev->punchangle[0] * punchscale);
    int ipy = (int)(pev->punchangle[1] * punchscale);
    W_Event(w, usFireEvent, evangles, args.vecSpreadRand[0], args.vecSpreadRand[1], ipx, ipy, bparam1, bparam2);
}
#endif
