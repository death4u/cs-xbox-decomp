#ifndef BOT_CVARS_C2_H
#define BOT_CVARS_C2_H
/* bot_cvars_c2.h: console variables of the bots (bot_xxx -> cv_bot_xxx), registered by Bot_RegisterCvars */
typedef struct cvar_s { const char *name, *string; int flags; float value; struct cvar_s *next; } cvar_t;
GLOBAL(cvar_t, cv_bot_traceview);                 /* 37BEC8, default "0" */
GLOBAL(cvar_t, cv_bot_stop);                      /* 37BEDC, default "0" */
GLOBAL(cvar_t, cv_bot_show_nav);                  /* 37BEF0, default "0" */
GLOBAL(cvar_t, cv_bot_show_danger);               /* 37BF04, default "0" */
GLOBAL(cvar_t, cv_bot_nav_edit);                  /* 37BF18, default "0" */
GLOBAL(cvar_t, cv_bot_nav_zdraw);                 /* 37BF2C, default "4" */
GLOBAL(cvar_t, cv_bot_walk);                      /* 37BF40, default "0" */
GLOBAL(cvar_t, cv_bot_difficulty);                /* 37BF54, default "0" */
GLOBAL(cvar_t, cv_bot_debug);                     /* 37BF68, default "0" */
GLOBAL(cvar_t, cv_bot_quicksave);                 /* 37BF7C, default "0" */
GLOBAL(cvar_t, cv_bot_quota);                     /* 37BF90, default "0" */
GLOBAL(cvar_t, cv_bot_quota_match);               /* 37BFA4, default "0" */
GLOBAL(cvar_t, cv_bot_prefix);                    /* 37BFB8, default "" */
GLOBAL(cvar_t, cv_bot_allow_rogues);              /* 37BFCC, default "1" */
GLOBAL(cvar_t, cv_bot_allow_pistols);             /* 37BFE0, default "1" */
GLOBAL(cvar_t, cv_bot_allow_shotguns);            /* 37BFF4, default "1" */
GLOBAL(cvar_t, cv_bot_allow_sub_machine_guns);    /* 37C008, default "1" */
GLOBAL(cvar_t, cv_bot_allow_rifles);              /* 37C01C, default "1" */
GLOBAL(cvar_t, cv_bot_allow_machine_guns);        /* 37C030, default "1" */
GLOBAL(cvar_t, cv_bot_allow_grenades);            /* 37C044, default "1" */
GLOBAL(cvar_t, cv_bot_allow_snipers);             /* 37C058, default "1" */
GLOBAL(cvar_t, cv_bot_allow_shield);              /* 37C06C, default "0" */
GLOBAL(cvar_t, cv_bot_join_team);                 /* 37C080, default "any" */
GLOBAL(cvar_t, cv_bot_join_after_player);         /* 37C094, default "1" */
GLOBAL(cvar_t, cv_bot_auto_vacate);               /* 37C0A8, default "0" */
GLOBAL(cvar_t, cv_bot_zombie);                    /* 37C0BC, default "0" */
GLOBAL(cvar_t, cv_bot_firedelay_easy_min);        /* 37C0D0, default "2" */
GLOBAL(cvar_t, cv_bot_firedelay_easy_max);        /* 37C0E4, default "4" */
GLOBAL(cvar_t, cv_bot_firedelay_normal_min);      /* 37C0F8, default "1" */
GLOBAL(cvar_t, cv_bot_firedelay_normal_max);      /* 37C10C, default "2" */
GLOBAL(cvar_t, cv_bot_firedelay_hard_min);        /* 37C120, default "0.5" */
GLOBAL(cvar_t, cv_bot_firedelay_hard_max);        /* 37C134, default "1" */
GLOBAL(cvar_t, cv_bot_firedelay_expert_min);      /* 37C148, default "0" */
GLOBAL(cvar_t, cv_bot_firedelay_expert_max);      /* 37C15C, default "0" */
GLOBAL(cvar_t, cv_bot_aim_error);                 /* 37C170, default "2" */
#endif
