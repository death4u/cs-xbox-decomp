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

/* the game DLL's private data of an edict, freed (inlined) */
static inline void ReleaseEntityDLLFields(edict_t *e)
{
    if (e->pvPrivateData) {
        if (gNewDLLFunctions) gNewDLLFunctions(e);
        free(e->pvPrivateData);
    }
    e->pvPrivateData = 0;
}

/* ED_ClearEdict (inlined) */
static inline void ED_ClearEdict(edict_t *e)
{
    Q_memset(&e->v, 0, sizeof(entvars_t));
    e->free = 0;
    ReleaseEntityDLLFields(e);
    e->v.pContainingEntity = e;
}

/* 07B3B0: ED_Alloc: a free edict after the clients (one freed at least 0.5 s ago, or during the first 2 s), else a
 * new one */
edict_t *ED_Alloc(void)
{
    int i;
    edict_t *e;
    for (i = svs_maxclients + 1; i < sv_num_edicts; i++) {
        e = &sv_edicts[i];
        if (e->free && (e->freetime < 2.0f || sv_time - e->freetime > 0.5)) {
            ED_ClearEdict(e);
            return e;
        }
    }
    if (i >= sv_max_edicts) {
        if (!sv_max_edicts) Sys_Error("ED_Alloc: No edicts yet");
        Sys_Error("ED_Alloc: no free edicts");
    }
    sv_num_edicts++;
    e = &sv_edicts[i];
    ED_ClearEdict(e);
    return e;
}

/* 07B4D0: ED_Free (esi = ed): marks the edict free (SV_UnlinkEdict inlined) */
void ED_Free(edict_t *ed)
{
    if (ed->free) return;
    if (ed->area.prev) {
        ed->area.next->prev = ed->area.prev;
        ed->area.prev->next = ed->area.next;
        ed->area.next = 0;
        ed->area.prev = 0;
    }
    ReleaseEntityDLLFields(ed);
    ed->free = 1;
    ed->serialnumber++;
    ed->v.flags = 0;
    ed->v.model = 0;
    ed->v.takedamage = 0;
    ed->v.modelindex = 0;
    ed->v.colormap = 0;
    ed->v.skin = 0;
    ed->v.frame = 0;
    ed->v.scale = 0;
    ed->v.gravity = 0;
    ed->v.origin[0] = vec3_origin[0]; ed->v.origin[1] = vec3_origin[1]; ed->v.origin[2] = vec3_origin[2];
    ed->v.angles[0] = vec3_origin[0]; ed->v.angles[1] = vec3_origin[1]; ed->v.angles[2] = vec3_origin[2];
    ed->v.nextthink = -1.0f;
    ed->v.solid = 0;
    ed->freetime = sv_time;
}

/* 07B5C0: ED_NewString (ebx = string): a hunk copy with "\n" escapes turned into newlines */
char *ED_NewString(const char *string)
{
    int l = 0;
    while (string[l]) l++;
    l++;
    char *new = Hunk_Alloc(l);
    char *new_p = new;
    for (int i = 0; i < l; i++) {
        if (string[i] == '\\' && i < l - 1) {
            i++;
            if (string[i] == 'n') *new_p++ = '\n';
            else *new_p++ = '\\';
        } else {
            *new_p++ = string[i];
        }
    }
    return new;
}
