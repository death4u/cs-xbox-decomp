/* pr_edict_w6.c - edict allocation and lookup (pr_edict.c), decompiled from default.xbe 0x07B000- */
#include "sv_game_w6.h"

/* 07BA60: NUM_FOR_EDICT (ecx = e) */
int NUM_FOR_EDICT(const edict_t *e)
{
    int b = (unsigned)((const char *)e - (const char *)sv_edicts) / sizeof(edict_t);
    if (b < 0 || b >= sv_num_edicts) Sys_Error("NUM_FOR_EDICT: bad pointer");
    return b;
}

/* 07BA30: EDICT_NUM (esi = n) */
edict_t *EDICT_NUM(int n)
{
    if (n < 0 || n >= sv_max_edicts) Sys_Error("EDICT_NUM: bad number %i", n);
    return &sv_edicts[n];
}
