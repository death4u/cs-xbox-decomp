/* pr_cmds_w53.c - pr_cmds.c / pr_edict.c continued (agent w53) */
#include "pr_cmds_w53.h"

/* 0795F0: PF_GetAimVector (pfnGetAimVector) - v_forward, unless something aimable (takedamage DAMAGE_AIM, not a
 * team mate, not a fake client) is visible within sv_aim of it: then the direction to the best such target
 * (the Xbox build aims at origin + 3/4 of (mins + maxs) and does not flatten the result) */
void PF_GetAimVector(void *ent, float speed, float *rgflReturn)
{
    float start[3], dir[3], end[3], bestdir[3], bestdist, dist;
    unsigned char *check;
    trace_t tr;
    int i;

    if (!ent || (ED_I(ent, ED_FLAGS_OFS) & FL_FAKECLIENT)) {
        rgflReturn[0] = gGlobalVariables_v_forward[0];
        rgflReturn[1] = gGlobalVariables_v_forward[1];
        rgflReturn[2] = gGlobalVariables_v_forward[2];
        return;
    }
    dir[0] = gGlobalVariables_v_forward[0];
    dir[1] = gGlobalVariables_v_forward[1];
    dir[2] = gGlobalVariables_v_forward[2];
    start[0] = ED_F(ent, ED_ORIGIN_OFS) + ED_F(ent, ED_VIEWOFS_OFS);
    start[1] = ED_F(ent, ED_ORIGIN_OFS + 4) + ED_F(ent, ED_VIEWOFS_OFS + 4);
    start[2] = ED_F(ent, ED_ORIGIN_OFS + 8) + ED_F(ent, ED_VIEWOFS_OFS + 8);
    end[0] = dir[0] * 2048.0f + start[0];
    end[1] = dir[1] * 2048.0f + start[1];
    end[2] = dir[2] * 2048.0f + start[2];
    tr = SV_Move(start, vec3_origin, vec3_origin, end, 0, ent, 0);
    if (tr.ent && ED_F(tr.ent, ED_TAKEDAMAGE_OFS) == DAMAGE_AIM
        && (ED_I(ent, ED_TEAM_OFS) <= 0 || ED_I(ent, ED_TEAM_OFS) != ED_I(tr.ent, ED_TEAM_OFS))) {
        rgflReturn[0] = gGlobalVariables_v_forward[0];
        rgflReturn[1] = gGlobalVariables_v_forward[1];
        rgflReturn[2] = gGlobalVariables_v_forward[2];
        return;
    }

    bestdir[0] = dir[0];
    bestdir[1] = dir[1];
    bestdir[2] = dir[2];
    bestdist = sv_aim.value;
    for (i = 1; i < sv_num_edicts; i++) {
        xreal d;
        check = sv_edicts + EDICT_SIZE * i;
        if (ED_F(check, ED_TAKEDAMAGE_OFS) != DAMAGE_AIM)
            continue;
        if (ED_I(check, ED_FLAGS_OFS) & FL_FAKECLIENT)
            continue;
        if (check == ent)
            continue;
        if (ED_I(ent, ED_TEAM_OFS) > 0 && ED_I(ent, ED_TEAM_OFS) == ED_I(check, ED_TEAM_OFS))
            continue;
        end[0] = ((xreal)ED_F(check, 0x168) + ED_F(check, 0x15C)) * 0.75 + (xreal)ED_F(ent, ED_VIEWOFS_OFS) * 0.0 + ED_F(check, ED_ORIGIN_OFS);
        end[1] = ((xreal)ED_F(check, 0x16C) + ED_F(check, 0x160)) * 0.75 + (xreal)ED_F(ent, ED_VIEWOFS_OFS + 4) * 0.0 + ED_F(check, ED_ORIGIN_OFS + 4);
        end[2] = ((xreal)ED_F(check, 0x170) + ED_F(check, 0x164)) * 0.75 + (xreal)ED_F(ent, ED_VIEWOFS_OFS + 8) * 0.0 + ED_F(check, ED_ORIGIN_OFS + 8);
        dir[0] = end[0] - start[0];
        dir[1] = end[1] - start[1];
        dir[2] = end[2] - start[2];
        VectorNormalize(dir);
        d = (xreal)gGlobalVariables_v_forward[2] * dir[2] + (xreal)gGlobalVariables_v_forward[1] * dir[1]
            + (xreal)gGlobalVariables_v_forward[0] * dir[0];
        dist = (float)d;
        if (d < bestdist)
            continue;
        tr = SV_Move(start, vec3_origin, vec3_origin, end, 0, ent, 0);
        if ((unsigned char *)tr.ent == check) {
            bestdist = dist;
            bestdir[0] = dir[0];
            bestdir[1] = dir[1];
            bestdir[2] = dir[2];
        }
    }
    rgflReturn[0] = bestdir[0];
    rgflReturn[1] = bestdir[1];
    rgflReturn[2] = bestdir[2];
}
