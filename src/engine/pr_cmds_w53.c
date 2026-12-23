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

static void w53_strncpy(char *dest, const char *src, int count)   /* Q_strncpy as inlined */
{
    while (*src && count--)
        *dest++ = *src++;
    if (count > 0)
        *dest = 0;
}
static int w53_streq(const char *a, const char *b)                 /* !Q_strcmp as inlined */
{
    while (*a == *b) {
        if (!*a)
            return 1;
        a++;
        b++;
    }
    return 0;
}

/* 07BA90: SuckOutClassname - finds the classname key of an entity's text and hands it to the game DLL first
 * (pfnKeyValue), so that the entity gets its class before the other keys */
void SuckOutClassname(char *szInputStream, void *pEdict)
{
    char szKeyName[256];
    w53_kvd_t kvd;

    szInputStream = eng_COM_Parse(szInputStream);
    while (eng_com_token[0] != '}') {
        w53_strncpy(szKeyName, eng_com_token, sizeof(szKeyName) - 1);
        szKeyName[sizeof(szKeyName) - 1] = 0;
        szInputStream = eng_COM_Parse(szInputStream);
        if (w53_streq(szKeyName, "classname")) {
            kvd.szClassName = 0;
            kvd.szKeyName = szKeyName;
            kvd.szValue = eng_com_token;
            kvd.fHandled = 0;
            gEntityInterface.pfnKeyValue(pEdict, &kvd);
            if (!kvd.fHandled)
                Host_Error("SuckOutClassname: parse error");
            return;
        }
        szInputStream = eng_COM_Parse(szInputStream);
    }
}

/* 07B620: ED_ParseEdict (ebx = ent) - clears the entvars (not the world's), lets the game DLL create the entity
 * by class (or as "custom" with customclass), then passes every key / value to pfnKeyValue: "angle" becomes
 * "angles" (-1 up, -2 down); an entity no init function took is freed.  Returns the text after the '}' */
char *ED_ParseEdict(char *data, void *ent)
{
    char keyname[256];
    w53_kvd_t kvd;
    w53_entityinit_t pEntityInit;
    const char *className;
    int init = 0, n;

    if ((unsigned char *)ent != sv_edicts)
        Q_memset(ED_V(ent), 0, ENTVARS_SIZE);
    ED_CONTAINING(ent) = ent;
    SuckOutClassname(data, ent);
    className = pr_strings + ED_CLASSNAME(ent);

    for (n = 0; n < g_iextdllMac; n++) {
        pEntityInit = (w53_entityinit_t)GetDispatch(className);
        if (pEntityInit) {
            pEntityInit(ED_V(ent));
            init = 1;
            goto parse;
        }
    }
    pEntityInit = GetEntityInit("custom");
    if (pEntityInit) {
        pEntityInit(ED_V(ent));
        kvd.szClassName = "custom";
        kvd.szKeyName = "customclass";
        kvd.szValue = pr_strings + ED_CLASSNAME(ent);
        kvd.fHandled = 0;
        gEntityInterface.pfnKeyValue(ent, &kvd);
        init = 1;
    }

parse:
    data = eng_COM_Parse(data);
    while (eng_com_token[0] != '}') {
        if (!data)
            Sys_Error("ED_ParseEntity: EOF without closing brace");
        w53_strncpy(keyname, eng_com_token, sizeof(keyname) - 1);
        keyname[sizeof(keyname) - 1] = 0;
        for (n = 0; keyname[n]; n++)
            ;
        while (n && keyname[n - 1] == ' ') {
            keyname[n - 1] = 0;
            n--;
        }
        data = eng_COM_Parse(data);
        if (!data)
            Sys_Error("ED_ParseEntity: EOF without closing brace");
        if (eng_com_token[0] == '}')
            Sys_Error("ED_ParseEntity: closing brace without data");
        className = pr_strings + ED_CLASSNAME(ent);
        if (!className || !w53_streq(className, eng_com_token)) {
            if (w53_streq(keyname, "angle")) {
                xreal yaw = Q_atof(eng_com_token);
                if (yaw >= 0.0f)
                    Q_snprintf(eng_com_token, sizeof(eng_com_token), "%f %f %f", (double)ED_F(ent, 0xD0), (double)yaw,
                               (double)ED_F(ent, 0xD8));
                else if (Q_ftol(yaw) == -1)
                    Q_snprintf(eng_com_token, sizeof(eng_com_token), "-90 0 0");
                else
                    Q_snprintf(eng_com_token, sizeof(eng_com_token), "90 0 0");
                {
                    const char *a = "angles";
                    char *k = keyname;
                    while ((*k++ = *a++) != 0)
                        ;
                }
            }
            kvd.szClassName = pr_strings + ED_CLASSNAME(ent);
            kvd.szKeyName = keyname;
            kvd.szValue = eng_com_token;
            kvd.fHandled = 0;
            gEntityInterface.pfnKeyValue(ent, &kvd);
        }
        data = eng_COM_Parse(data);
    }
    if (!init) {
        ED_FREE(ent) = 1;
        ED_SERIAL(ent)++;
    }
    return data;
}

/* 07B930: ED_LoadFromFile (eax = data) - the map's entity text: the first entity is the world (its private data
 * freed), every other one a new edict; spawned through pfnSpawn unless it has no classname, is
 * SF_NOT_DEATHMATCH in deathmatch, or the game refuses or kills it */
void ED_LoadFromFile(char *data)
{
    unsigned char *ent = 0;

    gGlobalVariables_time = (float)sv_time;
    while ((data = eng_COM_Parse(data)) != 0) {
        if (eng_com_token[0] != '{')
            Sys_Error("ED_LoadFromFile: found %s when expecting {", eng_com_token);
        if (!ent) {
            ent = sv_edicts;
            if (ED_PVPRIVATE(ent)) {
                if (gNewDLLFunctions)
                    gNewDLLFunctions(ent);
                free(ED_PVPRIVATE(ent));
            }
            ED_PVPRIVATE(ent) = 0;
            ED_CONTAINING(ent) = ent;
        } else
            ent = ED_Alloc();
        data = ED_ParseEdict(data, ent);
        if (ED_FREE(ent))
            continue;
        if (deathmatch.value != 0.0f && (ED_SPAWNFLAGS(ent) & SF_NOT_DEATHMATCH)) {
            ED_Free(ent);
            continue;
        }
        if (!ED_CLASSNAME(ent)) {
            Con_Printf("No classname for:\n");
            ED_Free(ent);
            continue;
        }
        if (gEntityInterface.pfnSpawn(ent) < 0 || (ED_I(ent, ED_FLAGS_OFS) & FL_KILLME))
            ED_Free(ent);
    }
}
