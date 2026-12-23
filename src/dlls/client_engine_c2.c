/* client_engine_c2.c - the parts of client.cpp the engine calls: frame functions, precaching, network state (decompiled from default.xbe; ReGameDLL client.cpp) */
#include "gamerules_c2.h"
#include "netstate_c2.h"
enum { FL_SKIPLOCALHOST = 1 << 8, FL_DUCKING = 1 << 14, FL_CUSTOMENTITY = 1 << 29 };

GLOBAL(int, g_ulFrameCount);                 /* 5425C0 */
GLOBAL(int, g_bServerActive);                /* 552ABC */
GLOBAL(cvar_c2_t *, g_pSkill);               /* 5BDA4C */
GLOBAL(int, g_iSkillLevel);                  /* 5425D8 */
GLOBAL(unsigned char, g_bClientShield);      /* 552BA8 */
/* CLocalNav: the hostages' queue of path requests (all reset when a map ends) */
GLOBAL(float, m_flNextCvarCheck);
GLOBAL(float, m_flLastThinkTime);
GLOBAL(int, m_NumRequest);
GLOBAL(int, m_CurRequest);
GLOBAL(int, m_NodeValue);
GLOBAL(int, m_NumHostages);
GLOBAL(const char *, g_pszPlayerModels[3]);  /* 5430D8 */
GLOBAL(int, g_bPrecacheEnemyTerrorist);      /* 552974 */
GLOBAL(unsigned short, m_usC4Explosion);     /* 5425F4 */
GLOBAL(unsigned short, m_usExplosion);       /* 5425F8 */
GLOBAL(unsigned short, g_usResetDecals);     /* 5283E8 */

/* which entities a client has seen lately: keeps them in his packets for another second */
typedef struct { float m_fTimeEnteredPVS[905]; int headnode; int num_leafs; short leafnums[48]; } PLAYERPVSSTATUS;
GLOBAL(PLAYERPVSSTATUS, g_PVSStatus[32]);    /* 5283F0 */

typedef struct { char name[32]; int field; } entity_field_alias_t;
GLOBAL(entity_field_alias_t, entity_field_alias[6]);          /* 37C7F8: origin and angles */
GLOBAL(entity_field_alias_t, player_field_alias[3]);          /* 37C8D0: origin */
GLOBAL(entity_field_alias_t, custom_entity_field_alias[9]);   /* 37C940: origin, angles, skin, sequence, animtime */
GLOBAL(int, entity_encode_initialized);      /* 5BDA48 */
GLOBAL(int, player_encode_initialized);      /* 5BDA44 */
GLOBAL(int, custom_encode_initialized);      /* 5BDA40 */

void LinkUserMessages(void);
int CChangeLevel_ChangeList(LEVELLIST *pLevelList, int maxList);
void CLocalNav_Think(void);
void CBotManager_StartFrame(CBotManager *self);
void CBasePlayer_SetCustomDecalFrames(CBasePlayer *self, int nFrames);
void CBaseSpectator_SpectatorThink(CBaseEntity *self);
int CLIENT_PrecacheEvent(int type, const char *psz);
void Sys_Error(const char *format, ...);

/* 140DD0: ServerDeactivate */
void ServerDeactivate(void)
{
    if (g_bServerActive != TRUE) return;   /* it's possible that the engine will call this function more times than is necessary */
    g_bServerActive = FALSE;
    m_flNextCvarCheck = 0;                 /* CLocalNav::Reset */
    m_flLastThinkTime = 0;
    m_NumRequest = 0;
    m_CurRequest = 0;
    m_NodeValue = 0;
    m_NumHostages = 0;
    V_CBotManager_ServerDeactivate(TheBots);
}

/* 140E10: ServerActivate */
void ServerActivate(edict_t *pEdictList, int edictCount, int clientMax)
{
    g_bServerActive = TRUE;   /* every call to ServerActivate should be matched by a call to ServerDeactivate */
    edict_t *pEdict = pEdictList;
    for (int i = 0; i < edictCount; i++, pEdict = NEXT_EDICT(pEdict)) {
        if (EDICT_FREE(pEdict)) continue;
        /* clients aren't necessarily initialized until ClientPutInServer() */
        if (i < clientMax || !pEdict->pvPrivateData) continue;
        CBaseEntity *pClass = CBaseEntity_InstanceEdict(pEdict);
        /* activate this entity if it's got a class & isn't dormant */
        if (pClass && !(pClass->pev->flags & FL_DORMANT)) V_CBaseEntity_Activate(pClass);
        else g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Can't instance %s\n", STRING(pEdict->v.classname));
    }
    LinkUserMessages();   /* link user messages here to make sure first client can get them */
    if (g_pGameRules) V_CHalfLifeMultiplay_CheckMapConditions(g_pGameRules);
    V_CBotManager_ServerActivate(TheBots);
}

/* 140EC0: PlayerPreThink (called every frame before physics are run) */
void PlayerPreThink(edict_t *pEntity)
{
    if (pEntity && pEntity->pvPrivateData) V_CBasePlayer_PreThink(pEntity->pvPrivateData);
}

/* 140EE0: PlayerPostThink (called every frame after physics are run) */
void PlayerPostThink(edict_t *pEntity)
{
    if (pEntity && pEntity->pvPrivateData) V_CBasePlayer_PostThink(pEntity->pvPrivateData);
}

/* 140F00: ParmsChangeLevel (retrieve the pointer to the save data; build the list of connected levels) */
void ParmsChangeLevel(void)
{
    SAVERESTOREDATA *pSaveData = gpGlobals->pSaveData;
    if (pSaveData) pSaveData->connectionCount = CChangeLevel_ChangeList(pSaveData->levelList, 16);
}

/* 140F30: StartFrame (called every frame by the server) */
void StartFrame(void)
{
    if (g_pGameRules) V_CHalfLifeMultiplay_Think(g_pGameRules);
    if (g_fGameOver) return;
    CLocalNav_Think();
    if (!g_pSkill) g_pSkill = g_engfuncs.pfnCVarGetPointer("skill");
    gpGlobals->teamplay = 1;
    g_iSkillLevel = g_pSkill ? (int)g_pSkill->value : 0;
    CBotManager_StartFrame(TheBots);
    g_ulFrameCount++;
}

static void PrecacheSounds(const char *const *names, int count)
{
    for (int i = 0; i < count; i++)
        if (!g_fClientSide) g_engfuncs.pfnPrecacheSound(names[i]);
}

static void PrecacheModels(const char *const *names, int count)
{
    for (int i = 0; i < count; i++)
        if (!g_fClientSide) g_engfuncs.pfnPrecacheModel(names[i]);
}

static unsigned short PrecacheEvent(const char *name)
{
    return g_fClientSide ? CLIENT_PrecacheEvent(1, name) : g_engfuncs.pfnPrecacheEvent(1, name);
}

/* 140FB0: ClientPrecache (setup precaches always needed) */
void ClientPrecache(void)
{
    static const char *const sounds[] = {
        "weapon/dropweapon.wav", "weapons/dryfire_pistol.wav", "weapons/dryfire_rifle.wav", "player/pl_shot1.wav", "player/pl_die1.wav",
        "player/headshot1.wav", "player/headshot2.wav", "player/headshot3.wav", "player/bhit_flesh-1.wav", "player/bhit_flesh-2.wav",
        "player/bhit_flesh-3.wav", "player/bhit_kevlar-1.wav", "player/bhit_helmet-1.wav", "player/die1.wav", "player/die2.wav", "player/die3.wav",
        "player/death6.wav", "radio/locknload.wav", "radio/letsgo.wav", "radio/moveout.wav", "radio/com_go.wav", "radio/rescued.wav",
        "radio/rounddraw.wav", "items/kevlar.wav", "items/ammopickup2.wav", "items/nvg_on.wav", "items/nvg_off.wav", "items/equip_nvg.wav",
        "weapons/c4_beep1.wav", "weapons/c4_beep2.wav", "weapons/c4_beep3.wav", "weapons/c4_beep4.wav", "weapons/c4_beep5.wav", "weapons/c4_explode1.wav",
        "weapons/c4_distexplode.wav", "weapons/c4_plant.wav", "weapons/c4_disarm.wav", "weapons/c4_disarmed.wav", "weapons/explode3.wav",
        "weapons/explode4.wav", "weapons/explode5.wav", "player/sprayer.wav", "player/pl_fallpain2.wav", "player/pl_fallpain3.wav", "player/pl_snow1.wav",
        "player/pl_snow2.wav", "player/pl_snow3.wav", "player/pl_snow4.wav", "player/pl_snow5.wav", "player/pl_snow6.wav", "player/pl_step1.wav",
        "player/pl_step2.wav", "player/pl_step3.wav", "player/pl_step4.wav", "common/npc_step1.wav", "common/npc_step2.wav", "common/npc_step3.wav",
        "common/npc_step4.wav", "player/pl_metal1.wav", "player/pl_metal2.wav", "player/pl_metal3.wav", "player/pl_metal4.wav", "player/pl_dirt1.wav",
        "player/pl_dirt2.wav", "player/pl_dirt3.wav", "player/pl_dirt4.wav", "player/pl_duct1.wav", "player/pl_duct2.wav", "player/pl_duct3.wav",
        "player/pl_duct4.wav", "player/pl_grate1.wav", "player/pl_grate2.wav", "player/pl_grate3.wav", "player/pl_grate4.wav", "player/pl_slosh1.wav",
        "player/pl_slosh2.wav", "player/pl_slosh3.wav", "player/pl_slosh4.wav", "player/pl_tile1.wav", "player/pl_tile2.wav", "player/pl_tile3.wav",
        "player/pl_tile4.wav", "player/pl_tile5.wav", "player/pl_swim1.wav", "player/pl_swim2.wav", "player/pl_swim3.wav", "player/pl_swim4.wav",
        "player/pl_ladder1.wav", "player/pl_ladder2.wav", "player/pl_ladder3.wav", "player/pl_ladder4.wav", "player/pl_wade1.wav", "player/pl_wade2.wav",
        "player/pl_wade3.wav", "player/pl_wade4.wav", "debris/wood1.wav", "debris/wood2.wav", "debris/wood3.wav", "plats/train_use1.wav",
        "plats/vehicle_ignition.wav", "buttons/spark5.wav", "buttons/spark6.wav", "debris/glass1.wav", "debris/glass2.wav", "debris/glass3.wav",
        "items/flashlight1.wav", "items/flashlight1.wav", "common/bodysplat.wav", "player/pl_pain2.wav", "player/pl_pain4.wav", "player/pl_pain5.wav",
        "player/pl_pain6.wav", "player/pl_pain7.wav",
    };
    static const char *const weaponModels[] = {
        "models/p_ak47.mdl", "models/p_aug.mdl", "models/p_awp.mdl", "models/p_c4.mdl", "models/w_c4.mdl", "models/p_deagle.mdl",
        "models/p_flashbang.mdl", "models/p_hegrenade.mdl", "models/p_glock18.mdl", "models/p_p228.mdl", "models/p_smokegrenade.mdl", "models/p_usp.mdl",
        "models/p_fiveseven.mdl", "models/shield/p_shield_fiveseven.mdl", "models/p_knife.mdl", "models/w_flashbang.mdl", "models/w_hegrenade.mdl",
        "models/p_sg550.mdl", "models/p_g3sg1.mdl", "models/p_m249.mdl", "models/p_m3.mdl", "models/p_m4a1.mdl", "models/p_mac10.mdl", "models/p_mp5.mdl",
        "models/p_ump45.mdl", "models/p_p90.mdl", "models/p_scout.mdl", "models/p_sg552.mdl", "models/w_smokegrenade.mdl", "models/p_tmp.mdl",
        "models/p_elite.mdl", "models/p_xm1014.mdl", "models/p_galil.mdl", "models/p_famas.mdl", "models/p_shield.mdl",
    };
    static const char *const sprites[] = {
        "sprites/wall_puff1.spr", "sprites/wall_puff2.spr", "sprites/wall_puff3.spr", "sprites/wall_puff4.spr", "sprites/gas_puff_01.spr",
        "sprites/zerog-frag1.spr", "sprites/flare1.spr", "sprites/flare3.spr", "sprites/black_smoke1.spr", "sprites/black_smoke2.spr",
        "sprites/black_smoke3.spr", "sprites/black_smoke4.spr", "sprites/fast_wallpuff1.spr", "sprites/pistol_smoke1.spr", "sprites/pistol_smoke2.spr",
        "sprites/rifle_smoke1.spr", "sprites/rifle_smoke2.spr", "sprites/rifle_smoke3.spr", "sprites/gas_puff_01.spr",
    };
    PrecacheSounds(sounds, sizeof(sounds) / sizeof(sounds[0]));
    PrecacheModels(g_pszPlayerModels, 3);
    PrecacheModels(weaponModels, sizeof(weaponModels) / sizeof(weaponModels[0]));
    if (g_bPrecacheEnemyTerrorist) UTIL_PrecacheOther("enemy_terrorist");
    PrecacheModels(sprites, sizeof(sprites) / sizeof(sprites[0]));
    m_usC4Explosion = PrecacheEvent("events/C4explosion.sc");
    m_usExplosion = PrecacheEvent("events/explosion.sc");
    g_usResetDecals = PrecacheEvent("events/decal_reset.sc");
}

/* 1421E0: GetGameDescription (returns the descriptive name of this .dll, e.g. Half-Life, or Team Fortress 2) */
const char *GetGameDescription(void) { return g_pGameRules ? V_CHalfLifeMultiplay_GetGameDescription(g_pGameRules) : "Half-Life"; }

/* 142200: PlayerCustomization (a new player customization has been registered on the server) */
void PlayerCustomization(edict_t *pEntity, customization_t *pCust)
{
    CBasePlayer *pPlayer = pEntity ? pEntity->pvPrivateData : NULL;
    if (!pPlayer) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "PlayerCustomization:  Couldn't get player!\n");
        return;
    }
    if (!pCust) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "PlayerCustomization:  NULL customization!\n");
        return;
    }
    switch (pCust->resource_type) {
    case t_decal: CBasePlayer_SetCustomDecalFrames(pPlayer, pCust->nUserData2); break;   /* second int is max # of frames */
    case t_sound:
    case t_skin:
    case t_model: break;   /* ignore for now */
    default: g_engfuncs.pfnAlertMessage(AT_CONSOLE, "PlayerCustomization:  Unknown customization type!\n"); break;
    }
}

/* 142280: SpectatorConnect (a spectator has joined the game) */
void SpectatorConnect(edict_t *pEntity)
{
    CBaseEntity *pPlayer = pEntity ? pEntity->pvPrivateData : NULL;
    if (!pPlayer) return;
    pPlayer->pev->flags = FL_SPECTATOR;
    pPlayer->pev->solid = SOLID_NOT;
    pPlayer->pev->movetype = MOVETYPE_NOCLIP;
    pPlayer->m_pGoalEnt = NULL;
}

/* 1422C0: SpectatorThink */
void SpectatorThink(edict_t *pEntity)
{
    if (pEntity && pEntity->pvPrivateData) CBaseSpectator_SpectatorThink(pEntity->pvPrivateData);
}

/* 1422E0: SetupVisibility (a client can have a separate "view entity" indicating that his/her view should depend on the origin of that view entity) */
void SetupVisibility(edict_t *pViewEntity, edict_t *pClient, unsigned char **pvs, unsigned char **pas)
{
    edict_t *pView = pViewEntity ? pViewEntity : pClient;
    if (pClient->v.flags & FL_PROXY) {
        *pvs = NULL;   /* the spectator proxy sees and hears everything */
        *pas = NULL;
        return;
    }
    CBasePlayer *pPlayer = pClient->pvPrivateData;
    if (pPlayer->pev->iuser2 && EHANDLE_Get(&pPlayer->m_hObserverTarget) && (pPlayer->m_afPhysicsFlags & PFLAG_OBSERVER)) {
        CBaseEntity *target = EHANDLE_Get(&pPlayer->m_hObserverTarget);
        pView = ENT(target->pev);
        UTIL_SetOrigin(pPlayer->pev, target->pev->origin);
    }
    float org[3];
    for (int i = 0; i < 3; i++) org[i] = (xreal)pView->v.view_ofs[i] + pView->v.origin[i];
    if (pView->v.flags & FL_DUCKING) org[2] = (xreal)org[2] - 18;   /* the difference between the hull mins */
    *pvs = g_engfuncs.pfnSetFatPVS(org);
    *pas = g_engfuncs.pfnSetFatPAS(org);
}

/* 142440: ResetPlayerPVS */
void ResetPlayerPVS(edict_t *client, int clientnum)
{
    PLAYERPVSSTATUS *pvs = &g_PVSStatus[clientnum];
    memset(pvs, 0, sizeof(PLAYERPVSSTATUS));
    pvs->headnode = client->headnode;
    pvs->num_leafs = client->num_leafs;
    memcpy(pvs->leafnums, client->leafnums, sizeof(pvs->leafnums));
}

/* 142480: CheckPlayerPVSLeafChanged */
byte CheckPlayerPVSLeafChanged(edict_t *client, int clientnum)
{
    PLAYERPVSSTATUS *pvs = &g_PVSStatus[clientnum];
    if (pvs->headnode != client->headnode || pvs->num_leafs != client->num_leafs) return TRUE;
    for (int i = 0; i < client->num_leafs; i++)
        if (client->leafnums[i] != pvs->leafnums[i]) return TRUE;
    return FALSE;
}

static void MarkEntityInPVS(int clientnum, int entitynum, float time, BOOL inpvs) { g_PVSStatus[clientnum].m_fTimeEnteredPVS[entitynum] = inpvs ? time : 0; }

/* 1424E0: CheckEntityRecentlyInPVS */
byte CheckEntityRecentlyInPVS(int clientnum, int entitynum, float currenttime)
{
    float entered = g_PVSStatus[clientnum].m_fTimeEnteredPVS[entitynum];
    /* if we've entered the pvs less than a second ago, always consider it in the pvs */
    return entered != 0 && (xreal)entered + 1 >= currenttime;
}

/* 142520: AddToFullPack (return 1 if the entity state has been filled in for the ent and the entity will be propagated to the client, 0 otherwise).
 * hostflags: whether the host player has client side weapon prediction */
int AddToFullPack(entity_state_t *state, int e, edict_t *ent, edict_t *host, int hostflags, BOOL player, unsigned char *pSet)
{
    /* don't send if flagged for NODRAW and it's not the host getting the message */
    if ((ent->v.effects & EF_NODRAW) && ent != host) return FALSE;
    /* ignore ents without valid / visible models */
    if (!ent->v.modelindex || !STRING(ent->v.model)) return FALSE;
    /* don't send spectators to other players */
    if ((ent->v.flags & FL_SPECTATOR) && ent != host) return FALSE;
    int hostnum = g_engfuncs.pfnIndexOfEdict(host) - 1;
    if (CheckPlayerPVSLeafChanged(host, hostnum)) ResetPlayerPVS(host, hostnum);
    if (ent != host && !CheckEntityRecentlyInPVS(hostnum, e, gpGlobals->time)) {
        if (!g_engfuncs.pfnCheckVisibility(ent, pSet)) {
            MarkEntityInPVS(hostnum, e, 0, FALSE);
            return FALSE;
        }
        MarkEntityInPVS(hostnum, e, gpGlobals->time, TRUE);
    }
    /* don't send entity to local client if the client says it's predicting the entity itself */
    if ((ent->v.flags & FL_SKIPLOCALHOST) && (hostflags & 1) && ent->v.owner == host) return FALSE;
    if (host->v.groupinfo) {
        g_groupmask = host->v.groupinfo;
        g_groupop = GROUP_OP_AND;
        g_engfuncs.pfnSetGroupMask(g_groupmask, g_groupop);
        /* should always be set, of course */
        if (ent->v.groupinfo) {
            if (g_groupop == GROUP_OP_AND) {
                if (!(ent->v.groupinfo & host->v.groupinfo)) return FALSE;
            } else if (g_groupop == GROUP_OP_NAND) {
                if (ent->v.groupinfo & host->v.groupinfo) return FALSE;
            }
        }
        UTIL_UnsetGroupTrace();
    }
    memset(state, 0, sizeof(entity_state_t));
    /* assign index so we can track this entity from frame to frame and delta from it */
    state->number = e;
    state->entityType = ENTITY_NORMAL;
    if (ent->v.flags & FL_CUSTOMENTITY) state->entityType = ENTITY_BEAM;   /* flag custom entities */
    /* round animtime to nearest millisecond */
    state->animtime = (int)((xreal)ent->v.animtime * 1000.0) * 0.001;
    SetVec(state->origin, ent->v.origin);
    SetVec(state->angles, ent->v.angles);
    SetVec(state->mins, ent->v.mins);
    SetVec(state->maxs, ent->v.maxs);
    state->modelindex = ent->v.modelindex;
    state->frame = ent->v.frame;
    state->skin = ent->v.skin;
    state->effects = ent->v.effects;
    /* non-player entities that do not move by themselves are interpolated */
    if (!player && ent->v.animtime != 0 && ent->v.velocity[0] == 0 && ent->v.velocity[1] == 0 && ent->v.velocity[2] == 0) state->eflags |= EFLAG_SLERP;
    state->scale = ent->v.scale;
    state->solid = ent->v.solid;
    state->colormap = ent->v.colormap;
    state->movetype = ent->v.movetype;
    state->sequence = ent->v.sequence;
    state->framerate = ent->v.framerate;
    state->body = ent->v.body;
    for (int i = 0; i < 4; i++) state->controller[i] = ((byte *)ent->v.controller)[i];
    for (int i = 0; i < 2; i++) state->blending[i] = ((byte *)ent->v.blending)[i];
    state->rendermode = ent->v.rendermode;
    state->renderamt = (int)ent->v.renderamt;
    state->renderfx = ent->v.renderfx;
    state->rendercolor[0] = (int)ent->v.rendercolor[0];
    state->rendercolor[1] = (int)ent->v.rendercolor[1];
    state->rendercolor[2] = (int)ent->v.rendercolor[2];
    state->aiment = 0;
    if (ent->v.aiment) state->aiment = g_engfuncs.pfnIndexOfEdict(ent->v.aiment);
    state->owner = 0;
    if (ent->v.owner) {
        int owner = g_engfuncs.pfnIndexOfEdict(ent->v.owner);
        /* only care if owned by a player */
        if (owner >= 1 && owner <= gpGlobals->maxClients) state->owner = owner;
    }
    if (!player) {
        state->playerclass = ent->v.playerclass;
        return TRUE;
    }
    /* special stuff for players only */
    SetVec(state->basevelocity, ent->v.basevelocity);
    state->weaponmodel = g_engfuncs.pfnModelIndex(STRING(ent->v.weaponmodel));
    state->gaitsequence = ent->v.gaitsequence;
    state->spectator = ent->v.flags & FL_SPECTATOR;
    state->friction = ent->v.friction;
    state->gravity = ent->v.gravity;
    state->usehull = (ent->v.flags & FL_DUCKING) ? 1 : 0;
    state->health = (int)ent->v.health;
    return TRUE;
}

/* 142950: CreateBaseline (creates baselines used for network encoding, especially for player data since players are not spawned until connect time) */
void CreateBaseline(int player, int eindex, entity_state_t *baseline, edict_t *entity, int playermodelindex, float minx, float miny, float minz, float maxx, float maxy, float maxz)
{
    SetVec(baseline->origin, entity->v.origin);
    SetVec(baseline->angles, entity->v.angles);
    baseline->frame = entity->v.frame;
    baseline->skin = entity->v.skin;
    /* render information */
    baseline->rendermode = (byte)entity->v.rendermode;
    baseline->renderamt = (int)entity->v.renderamt;
    baseline->rendercolor[0] = (int)entity->v.rendercolor[0];
    baseline->rendercolor[1] = (int)entity->v.rendercolor[1];
    baseline->rendercolor[2] = (int)entity->v.rendercolor[2];
    baseline->renderfx = (byte)entity->v.renderfx;
    if (player) {
        baseline->mins[0] = minx;
        baseline->mins[1] = miny;
        baseline->mins[2] = minz;
        baseline->maxs[0] = maxx;
        baseline->maxs[1] = maxy;
        baseline->maxs[2] = maxz;
        baseline->colormap = eindex;
        baseline->modelindex = playermodelindex;
        baseline->friction = 1;
        baseline->movetype = MOVETYPE_WALK;
        baseline->scale = entity->v.scale;
        baseline->solid = SOLID_SLIDEBOX;
        baseline->framerate = 1;
        baseline->gravity = 1;
    } else {
        SetVec(baseline->mins, entity->v.mins);
        SetVec(baseline->maxs, entity->v.maxs);
        baseline->colormap = 0;
        baseline->modelindex = entity->v.modelindex;
        baseline->movetype = entity->v.movetype;
        baseline->scale = entity->v.scale;
        baseline->solid = entity->v.solid;
        baseline->framerate = entity->v.framerate;
        baseline->gravity = entity->v.gravity;
        SetVec(baseline->vuser1, entity->v.vuser1);
    }
}

static void FieldInit(void *pFields, entity_field_alias_t *alias, int count)
{
    for (int i = 0; i < count; i++) alias[i].field = g_engfuncs.pfnDeltaFindField(pFields, alias[i].name);
}

static void SetOriginFields(void *pFields)
{
    g_engfuncs.pfnDeltaSetFieldByIndex(pFields, entity_field_alias[0].field);
    g_engfuncs.pfnDeltaSetFieldByIndex(pFields, entity_field_alias[1].field);
    g_engfuncs.pfnDeltaSetFieldByIndex(pFields, entity_field_alias[2].field);
}

static void UnsetFields(void *pFields, const entity_field_alias_t *alias, int first, int count)
{
    for (int i = first; i < first + count; i++) g_engfuncs.pfnDeltaUnsetFieldByIndex(pFields, alias[i].field);
}

/* 142AF0: Entity_FieldInit */
void Entity_FieldInit(void *pFields) { FieldInit(pFields, entity_field_alias, 6); }

/* the origin is left out for the local player and for entities that follow another one, and always sent when an entity starts to follow */
static void EncodeOrigin(void *pFields, const entity_state_t *f, const entity_state_t *t)
{
    /* never send origin to local player, it's sent with more resolution in clientdata_t structure */
    if (t->number - 1 == g_engfuncs.pfnGetCurrentPlayer()) UnsetFields(pFields, entity_field_alias, 0, 3);
    if (t->movetype == MOVETYPE_FOLLOW && t->aiment != 0) UnsetFields(pFields, entity_field_alias, 0, 3);
    else if (t->aiment != f->aiment) SetOriginFields(pFields);
}

/* 142B60: Entity_Encode (callback for sending entity_state_t info over network) */
void Entity_Encode(void *pFields, const entity_state_t *from, const entity_state_t *to)
{
    if (!entity_encode_initialized) {
        Entity_FieldInit(pFields);
        entity_encode_initialized = 1;
    }
    EncodeOrigin(pFields, from, to);
}

/* 142C40: Player_Encode (callback for sending entity_state_t for players info over network.  Uses the field numbers of entity_state_t, as the original does) */
void Player_Encode(void *pFields, const entity_state_t *from, const entity_state_t *to)
{
    if (!player_encode_initialized) {
        FieldInit(pFields, player_field_alias, 3);
        player_encode_initialized = 1;
    }
    EncodeOrigin(pFields, from, to);
}

enum { CUSTOMFIELD_ORIGIN0, CUSTOMFIELD_ANGLES0 = 3, CUSTOMFIELD_SKIN = 6, CUSTOMFIELD_SEQUENCE, CUSTOMFIELD_ANIMTIME };

/* 142D50: Custom_Entity_FieldInit */
void Custom_Entity_FieldInit(void *pFields) { FieldInit(pFields, custom_entity_field_alias, 9); }

/* 142DF0: Custom_Encode (callback for sending entity_state_t info (for custom entities) over network) */
void Custom_Encode(void *pFields, const entity_state_t *from, const entity_state_t *to)
{
    enum { BEAM_POINTS, BEAM_ENTPOINT, BEAM_ENTS };
    if (!custom_encode_initialized) {
        Custom_Entity_FieldInit(pFields);
        custom_encode_initialized = 1;
    }
    int beamType = to->rendermode & 0x0F;
    if (beamType != BEAM_POINTS && beamType != BEAM_ENTPOINT) UnsetFields(pFields, custom_entity_field_alias, CUSTOMFIELD_ORIGIN0, 3);
    if (beamType != BEAM_POINTS) UnsetFields(pFields, custom_entity_field_alias, CUSTOMFIELD_ANGLES0, 3);
    if (beamType != BEAM_ENTS && beamType != BEAM_ENTPOINT) UnsetFields(pFields, custom_entity_field_alias, CUSTOMFIELD_SKIN, 2);
    /* animtime is compared by rounding first */
    if ((int)from->animtime == (int)to->animtime) UnsetFields(pFields, custom_entity_field_alias, CUSTOMFIELD_ANIMTIME, 1);
}

/* 142ED0: RegisterEncoders (allows game .dll to override network encoding of certain types of entities and tweak values, etc.) */
void RegisterEncoders(void)
{
    g_engfuncs.pfnDeltaAddEncoder("Entity_Encode", (void *)Entity_Encode);
    g_engfuncs.pfnDeltaAddEncoder("Custom_Encode", (void *)Custom_Encode);
    g_engfuncs.pfnDeltaAddEncoder("Player_Encode", (void *)Player_Encode);
}

static float AtLeast(float value) { return value > -0.001 ? value : -0.001f; }

/* 142F10: GetWeaponData (the state of the player's weapons for the client side prediction) */
int GetWeaponData(edict_t *player, weapon_data_t *info)
{
    CBasePlayer *pl = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(&player->v));
    weapon_data_t data[32];
    byte bPresent[32];
    memset(data, 0, sizeof(data));
    memset(bPresent, 0, sizeof(bPresent));
    memset(info, 0, sizeof(weapon_data_t) * 8);
    if (!pl) return TRUE;
    /* go through all of the weapons and make a list of the ones to pack */
    for (int i = 0; i < 6; i++)
        for (CBasePlayerItem *pItem = pl->m_rgpPlayerItems[i]; pItem; pItem = pItem->m_pNext) {
            CBasePlayerWeapon *weapon = V_CBasePlayerItem_GetWeaponPtr(pItem);
            if (!weapon || !V_CBasePlayerItem_UseDecrement(weapon)) continue;
            /* get the ID */
            ItemInfo II;
            memset(&II, 0, sizeof(II));
            V_CBasePlayerItem_GetItemInfo(weapon, &II);
            if (II.iId < 0 || II.iId >= 32) continue;
            bPresent[II.iId] = TRUE;
            weapon_data_t *item = &data[II.iId];
            item->m_iId = II.iId;
            item->m_iClip = weapon->m_iClip;
            item->m_flTimeWeaponIdle = AtLeast(weapon->m_flTimeWeaponIdle);
            item->m_flNextPrimaryAttack = AtLeast(weapon->m_flNextPrimaryAttack);
            item->m_flNextSecondaryAttack = AtLeast(weapon->m_flNextSecondaryAttack);
            item->m_flNextReload = AtLeast(weapon->m_flNextReload);
            item->m_fInReload = weapon->m_fInReload;
            item->m_fInSpecialReload = weapon->m_fInSpecialReload;
            item->m_fInZoom = weapon->m_iShotsFired;
            item->m_fAimedDamage = weapon->m_flLastFire;
            item->m_iWeaponState = weapon->m_iWeaponState;
            item->fuser2 = weapon->m_flStartThrow;
            item->fuser3 = weapon->m_flReleaseThrow;
            item->iuser1 = weapon->m_iSwing;
        }
    /* the client gets at most eight, in the order of their ids */
    int count = 0;
    for (int i = 0; i < 32; i++)
        if (bPresent[i]) {
            if (count >= 8) Sys_Error("Badness too many weapon_data_t stuff\nCall JCAB\n", TRUE);
            info[count++] = data[i];
        }
    for (; count < 8; count++) info[count].m_iId = 32;   /* unused */
    return TRUE;
}

/* 1431F0: UpdateClientData (data sent to current client only.  Engine sets cd to 0 before calling) */
void UpdateClientData(const edict_t *ent, int sendweapons, clientdata_t *cd)
{
    enum { PLAYER_CAN_SHOOT = 1, PLAYER_FREEZE_TIME_OVER = 2, PLAYER_IN_BOMB_ZONE = 4, PLAYER_HOLDING_SHIELD = 8, OBS_IN_EYE = 4 };
    const entvars_t *pev = &ent->v, *pevOrg = NULL;
    CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(pev));
    if (pPlayer->pev->iuser1 == OBS_IN_EYE && EHANDLE_Get(&pPlayer->m_hObserverTarget)) {
        /* the client looks through the eyes of somebody else: he gets that player's state */
        pevOrg = pev;
        pev = EHANDLE_Get(&pPlayer->m_hObserverTarget)->pev;
        pPlayer = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(pev));
    }
    cd->flags = pev->flags;
    cd->health = pev->health;
    cd->viewmodel = g_engfuncs.pfnModelIndex(STRING(pev->viewmodel));
    cd->waterlevel = pev->waterlevel;
    cd->watertype = pev->watertype;
    cd->weapons = pev->weapons;
    /* vectors */
    SetVec(cd->origin, pev->origin);
    SetVec(cd->velocity, pev->velocity);
    SetVec(cd->view_ofs, pev->view_ofs);
    SetVec(cd->punchangle, pev->punchangle);
    cd->bInDuck = pev->bInDuck;
    cd->flTimeStepSound = pev->flTimeStepSound;
    cd->flDuckTime = pev->flDuckTime;
    cd->flSwimTime = pev->flSwimTime;
    cd->waterjumptime = (int)pev->teleport_time;
    strcpy_(cd->physinfo, g_engfuncs.pfnGetPhysicsInfoString((edict_t *)ent));
    cd->maxspeed = pev->maxspeed;
    cd->fov = pev->fov;
    cd->weaponanim = pev->weaponanim;
    cd->pushmsec = pev->pushmsec;
    /* spectator mode */
    const entvars_t *view = pevOrg ? pevOrg : pev;
    cd->iuser1 = view->iuser1;
    cd->iuser2 = view->iuser2;
    cd->iuser3 = view->iuser3;
    cd->fuser1 = pev->fuser1;
    if (!sendweapons || !pPlayer) return;
    cd->ammo_shells = pPlayer->ammo_buckshot;
    cd->ammo_nails = pPlayer->ammo_9mm;
    cd->ammo_cells = pPlayer->ammo_556nato;
    cd->ammo_rockets = pPlayer->ammo_556natobox;
    cd->vuser2[0] = pPlayer->ammo_762nato;
    cd->vuser2[1] = pPlayer->ammo_45acp;
    cd->vuser2[2] = pPlayer->ammo_50ae;
    cd->vuser3[0] = pPlayer->ammo_338mag;
    cd->vuser3[1] = pPlayer->ammo_57mm;
    cd->vuser3[2] = pPlayer->ammo_357sig;
    cd->m_flNextAttack = pPlayer->m_flNextAttack;
    int iUser3 = 0;
    if (pPlayer->m_bCanShoot == TRUE && !pPlayer->m_bIsDefusing) iUser3 |= PLAYER_CAN_SHOOT;
    if (V_CHalfLifeMultiplay_IsFreezePeriod(g_pGameRules)) iUser3 |= PLAYER_FREEZE_TIME_OVER;
    if (pPlayer->m_signals.m_flState & SIGNAL_BOMB) iUser3 |= PLAYER_IN_BOMB_ZONE;
    if (g_fClientSide ? g_bClientShield : pPlayer->pev && (pPlayer->pev->weapons & 1 << 2)) iUser3 |= PLAYER_HOLDING_SHIELD;   /* HasShield */
    if (!pPlayer->pev->iuser1 && !pevOrg) cd->iuser3 = iUser3;
    if (!pPlayer->m_pActiveItem) return;
    CBasePlayerWeapon *weapon = V_CBasePlayerItem_GetWeaponPtr(pPlayer->m_pActiveItem);
    if (weapon && V_CBasePlayerItem_UseDecrement(weapon)) {
        ItemInfo II;
        memset(&II, 0, sizeof(II));
        V_CBasePlayerItem_GetItemInfo(weapon, &II);
        cd->m_iId = II.iId;
        cd->vuser4[0] = weapon->m_iPrimaryAmmoType;
        cd->vuser4[1] = pPlayer->m_rgAmmo[weapon->m_iPrimaryAmmoType];
    }
}

/* 143570: CmdStart (we're about to run this usercmd for the specified player.  We can set up groupinfo and masking here, etc.) */
void CmdStart(const edict_t *player, const void *cmd, unsigned random_seed)
{
    CBasePlayer *pl = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(&player->v));
    if (!pl) return;
    if (pl->pev->groupinfo) {
        g_groupmask = pl->pev->groupinfo;
        g_groupop = GROUP_OP_AND;
        g_engfuncs.pfnSetGroupMask(g_groupmask, g_groupop);
    }
    pl->random_seed = random_seed;
}

/* 1435D0: CmdEnd (each cmdstart is exactly matched with a cmd end, clean up any group trace flags, etc. here) */
void CmdEnd(const edict_t *player)
{
    CBasePlayer *pl = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(&player->v));
    if (!pl) return;
    if (pl->pev->groupinfo) UTIL_UnsetGroupTrace();
    if (pl->pev->flags & FL_DUCKING) {
        float mins[3] = { -16, -16, -18 }, maxs[3] = { 16, 16, 32 };
        g_engfuncs.pfnSetSize(ENT(pl->pev), mins, maxs);
    }
}

/* 143690: InconsistentFile (one of the ENGINE_FORCE_UNMODIFIED files failed the consistency check for the specified player) */
int InconsistentFile(const edict_t *player, const char *filename, char *disconnect_message)
{
    /* server doesn't care? */
    if (g_engfuncs.pfnCVarGetFloat("mp_consistency") != 1) return FALSE;
    sprintf(disconnect_message, "Server is enforcing file consistency for %s\n", filename);   /* default behavior is to kick the player */
    return TRUE;   /* kick now with specified disconnect message */
}

GLOBAL(int, g_bClientDllCall);               /* 7D6D4C: running as the client's prediction: no messages */
int FStrEq_(const char *a, const char *b);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);

/* 140C50: ClientUserInfoChanged (agent p4) - a new name: '%' become spaces; a dead player gets it at respawn (the
 * info buffer keeps the old name meanwhile), then the game rules see the new info */
void ClientUserInfoChanged(edict_t *pEntity, char *infobuffer)
{
    CBasePlayer *pPlayer = (CBasePlayer *)pEntity->pvPrivateData;
    char *szBufferName, *p;
    int iClientIndex;
    char szName[32];
    if (!pPlayer) return;
    szBufferName = g_engfuncs.pfnInfoKeyValue(infobuffer, "name");
    iClientIndex = g_engfuncs.pfnIndexOfEdict(pPlayer->pev->pContainingEntity);
    if (pEntity->v.netname && STRING(pEntity->v.netname)[0] && !FStrEq_(szBufferName, STRING(pEntity->v.netname))) {
        _snprintf(szName, sizeof(szName), "%s", szBufferName);
        for (p = szName; *p; p++)
            if (*p == '%') *p = ' ';
        if (pPlayer->pev->deadflag) {
            pPlayer->m_bHasChangedName = 1;
            _snprintf(pPlayer->m_szNewName, sizeof(pPlayer->m_szNewName), "%s", szName);
            if (!g_bClientDllCall) {
                MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, pPlayer->pev->pContainingEntity);
                WRITE_BYTE(3);   /* HUD_PRINTTALK */
                WRITE_STRING("#Name_change_at_respawn");
                MESSAGE_END();
            }
            g_engfuncs.pfnSetClientKeyValue(iClientIndex, infobuffer, "name", (char *)STRING(pEntity->v.netname));
        } else
            g_engfuncs.pfnSetClientKeyValue(iClientIndex, infobuffer, "name", szName);
    }
    V_CHalfLifeMultiplay_ClientUserInfoChanged(g_pGameRules, GetClassPtr_CBasePlayer(&pEntity->v), infobuffer);
}
