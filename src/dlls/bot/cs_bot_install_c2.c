/* cs_bot_install_c2.c - bot manager set-up and console variables (decompiled from default.xbe; ReGameDLL cs_bot_init.cpp) */
#include "basedll_c22.h"

GLOBAL(CBotManager *, TheBots);                    /* 552A8C */
CBotManager *CCSBotManager_CCSBotManager(void *memory);
void StdList_Clear(StdList *self);
#define SIZEOF_CCSBotManager 0x2D0

GLOBAL(cvar_t, cv_bot_traceview);
GLOBAL(cvar_t, cv_bot_stop);
GLOBAL(cvar_t, cv_bot_show_nav);
GLOBAL(cvar_t, cv_bot_show_danger);
GLOBAL(cvar_t, cv_bot_nav_edit);
GLOBAL(cvar_t, cv_bot_nav_zdraw);
GLOBAL(cvar_t, cv_bot_walk);
GLOBAL(cvar_t, cv_bot_difficulty);
GLOBAL(cvar_t, cv_bot_debug);
GLOBAL(cvar_t, cv_bot_quicksave);
GLOBAL(cvar_t, cv_bot_quota);
GLOBAL(cvar_t, cv_bot_quota_match);
GLOBAL(cvar_t, cv_bot_prefix);
GLOBAL(cvar_t, cv_bot_allow_rogues);
GLOBAL(cvar_t, cv_bot_allow_pistols);
GLOBAL(cvar_t, cv_bot_allow_shotguns);
GLOBAL(cvar_t, cv_bot_allow_sub_machine_guns);
GLOBAL(cvar_t, cv_bot_allow_rifles);
GLOBAL(cvar_t, cv_bot_allow_machine_guns);
GLOBAL(cvar_t, cv_bot_allow_grenades);
GLOBAL(cvar_t, cv_bot_allow_snipers);
GLOBAL(cvar_t, cv_bot_allow_shield);
GLOBAL(cvar_t, cv_bot_join_team);
GLOBAL(cvar_t, cv_bot_join_after_player);
GLOBAL(cvar_t, cv_bot_auto_vacate);
GLOBAL(cvar_t, cv_bot_zombie);
GLOBAL(cvar_t, cv_bot_firedelay_easy_min);
GLOBAL(cvar_t, cv_bot_firedelay_easy_max);
GLOBAL(cvar_t, cv_bot_firedelay_normal_min);
GLOBAL(cvar_t, cv_bot_firedelay_normal_max);
GLOBAL(cvar_t, cv_bot_firedelay_hard_min);
GLOBAL(cvar_t, cv_bot_firedelay_hard_max);
GLOBAL(cvar_t, cv_bot_firedelay_expert_min);
GLOBAL(cvar_t, cv_bot_firedelay_expert_max);
GLOBAL(cvar_t, cv_bot_aim_error);

/* 12A800: InstallBotControl */
void InstallBotControl(void)
{
    if (TheBots) {      /* the destructor is inlined */
        StdList_Clear(&TheBots->m_activeGrenadeList);
        if (TheBots->m_activeGrenadeList.head) free(TheBots->m_activeGrenadeList.head);
        TheBots->m_activeGrenadeList.head = NULL;
        free(TheBots);
    }
    void *memory = malloc(SIZEOF_CCSBotManager);
    TheBots = memory ? CCSBotManager_CCSBotManager(memory) : NULL;
}

/* 12A900: Bot_RegisterCvars (bot_quota and bot_quota_match are registered elsewhere) */
void Bot_RegisterCvars(void)
{
    static cvar_t *const cvars[] = {
        &cv_bot_traceview,
        &cv_bot_stop,
        &cv_bot_show_nav,
        &cv_bot_show_danger,
        &cv_bot_nav_edit,
        &cv_bot_nav_zdraw,
        &cv_bot_walk,
        &cv_bot_difficulty,
        &cv_bot_debug,
        &cv_bot_quicksave,
        &cv_bot_prefix,
        &cv_bot_allow_rogues,
        &cv_bot_allow_pistols,
        &cv_bot_allow_shotguns,
        &cv_bot_allow_sub_machine_guns,
        &cv_bot_allow_rifles,
        &cv_bot_allow_machine_guns,
        &cv_bot_allow_grenades,
        &cv_bot_allow_snipers,
        &cv_bot_allow_shield,
        &cv_bot_join_team,
        &cv_bot_join_after_player,
        &cv_bot_auto_vacate,
        &cv_bot_zombie,
        &cv_bot_firedelay_easy_min,
        &cv_bot_firedelay_easy_max,
        &cv_bot_firedelay_normal_min,
        &cv_bot_firedelay_normal_max,
        &cv_bot_firedelay_hard_min,
        &cv_bot_firedelay_hard_max,
        &cv_bot_firedelay_expert_min,
        &cv_bot_firedelay_expert_max,
        &cv_bot_aim_error,
    };
    for (unsigned i = 0; i < sizeof(cvars) / sizeof(cvars[0]); i++) g_engfuncs.pfnCVarRegister(cvars[i]);
}

/* 12AA80: StdList_Clear (std::list<T>::clear) */
void StdList_Clear(StdList *self)
{
    StdListNode *node = self->head->next, *next;
    self->head->next = self->head;
    self->head->prev = self->head;
    self->size = 0;
    for (; node != self->head; node = next) {
        next = node->next;
        free(node);
    }
}

/* 12A8A0: CBotManager_dCBotManager */
void CBotManager_dCBotManager(CBotManager *self)
{
    StdList_Clear(&self->m_activeGrenadeList);
    if (self->m_activeGrenadeList.head) free(self->m_activeGrenadeList.head);
    self->m_activeGrenadeList.head = NULL;
}

/* 12A8D0: Bot_ServerCommand */
void Bot_ServerCommand(void)
{
    if (TheBots) V_CBotManager_ServerCommand(TheBots, g_engfuncs.pfnCmd_Argv(0));
}
