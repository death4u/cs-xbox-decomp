/* game_c2.c - console variables of the game rules and the skill levels (decompiled from default.xbe; ReGameDLL game.cpp) */
#include "gamerules_c2.h"

GLOBAL(cvar_c2_t *, g_psv_gravity);      /* 552AE0 */
GLOBAL(cvar_c2_t *, g_psv_aim);          /* 552AE4 */
GLOBAL(cvar_c2_t *, g_footsteps);        /* 552AE8 */
GLOBAL(cvar_c2_t *, g_psv_accelerate);   /* 552AEC */
GLOBAL(cvar_c2_t *, g_psv_friction);     /* 552AF0 */
GLOBAL(cvar_c2_t *, g_psv_stopspeed);    /* 552AF4 */
GLOBAL(cvar_c2_t, cv_displaysoundlist);  /* 37D448 */
GLOBAL(cvar_c2_t, cv_mp_fragsleft);      /* 37D45C */
/* damage and health for the skill levels 1 to 3 (37D790-37EB03; Half-Life's list, only partly used by Counter-Strike) */
extern cvar_c2_t
    cv_sk_agrunt_health1, cv_sk_agrunt_health2, cv_sk_agrunt_health3, cv_sk_agrunt_dmg_punch1, cv_sk_agrunt_dmg_punch2, cv_sk_agrunt_dmg_punch3,
    cv_sk_apache_health1, cv_sk_apache_health2, cv_sk_apache_health3, cv_sk_barney_health1, cv_sk_barney_health2, cv_sk_barney_health3,
    cv_sk_bullsquid_health1, cv_sk_bullsquid_health2, cv_sk_bullsquid_health3, cv_sk_bullsquid_dmg_bite1, cv_sk_bullsquid_dmg_bite2,
    cv_sk_bullsquid_dmg_bite3, cv_sk_bullsquid_dmg_whip1, cv_sk_bullsquid_dmg_whip2, cv_sk_bullsquid_dmg_whip3, cv_sk_bullsquid_dmg_spit1,
    cv_sk_bullsquid_dmg_spit2, cv_sk_bullsquid_dmg_spit3, cv_sk_bigmomma_health_factor1, cv_sk_bigmomma_health_factor2, cv_sk_bigmomma_health_factor3,
    cv_sk_bigmomma_dmg_slash1, cv_sk_bigmomma_dmg_slash2, cv_sk_bigmomma_dmg_slash3, cv_sk_bigmomma_dmg_blast1, cv_sk_bigmomma_dmg_blast2,
    cv_sk_bigmomma_dmg_blast3, cv_sk_bigmomma_radius_blast1, cv_sk_bigmomma_radius_blast2, cv_sk_bigmomma_radius_blast3, cv_sk_gargantua_health1,
    cv_sk_gargantua_health2, cv_sk_gargantua_health3, cv_sk_gargantua_dmg_slash1, cv_sk_gargantua_dmg_slash2, cv_sk_gargantua_dmg_slash3,
    cv_sk_gargantua_dmg_fire1, cv_sk_gargantua_dmg_fire2, cv_sk_gargantua_dmg_fire3, cv_sk_gargantua_dmg_stomp1, cv_sk_gargantua_dmg_stomp2,
    cv_sk_gargantua_dmg_stomp3, cv_sk_hassassin_health1, cv_sk_hassassin_health2, cv_sk_hassassin_health3, cv_sk_headcrab_health1, cv_sk_headcrab_health2,
    cv_sk_headcrab_health3, cv_sk_headcrab_dmg_bite1, cv_sk_headcrab_dmg_bite2, cv_sk_headcrab_dmg_bite3, cv_sk_hgrunt_health1, cv_sk_hgrunt_health2,
    cv_sk_hgrunt_health3, cv_sk_hgrunt_kick1, cv_sk_hgrunt_kick2, cv_sk_hgrunt_kick3, cv_sk_hgrunt_pellets1, cv_sk_hgrunt_pellets2, cv_sk_hgrunt_pellets3,
    cv_sk_hgrunt_gspeed1, cv_sk_hgrunt_gspeed2, cv_sk_hgrunt_gspeed3, cv_sk_houndeye_health1, cv_sk_houndeye_health2, cv_sk_houndeye_health3,
    cv_sk_houndeye_dmg_blast1, cv_sk_houndeye_dmg_blast2, cv_sk_houndeye_dmg_blast3, cv_sk_islave_health1, cv_sk_islave_health2, cv_sk_islave_health3,
    cv_sk_islave_dmg_claw1, cv_sk_islave_dmg_claw2, cv_sk_islave_dmg_claw3, cv_sk_islave_dmg_clawrake1, cv_sk_islave_dmg_clawrake2,
    cv_sk_islave_dmg_clawrake3, cv_sk_islave_dmg_zap1, cv_sk_islave_dmg_zap2, cv_sk_islave_dmg_zap3, cv_sk_ichthyosaur_health1, cv_sk_ichthyosaur_health2,
    cv_sk_ichthyosaur_health3, cv_sk_ichthyosaur_shake1, cv_sk_ichthyosaur_shake2, cv_sk_ichthyosaur_shake3, cv_sk_leech_health1, cv_sk_leech_health2,
    cv_sk_leech_health3, cv_sk_leech_dmg_bite1, cv_sk_leech_dmg_bite2, cv_sk_leech_dmg_bite3, cv_sk_controller_health1, cv_sk_controller_health2,
    cv_sk_controller_health3, cv_sk_controller_dmgzap1, cv_sk_controller_dmgzap2, cv_sk_controller_dmgzap3, cv_sk_controller_speedball1,
    cv_sk_controller_speedball2, cv_sk_controller_speedball3, cv_sk_controller_dmgball1, cv_sk_controller_dmgball2, cv_sk_controller_dmgball3,
    cv_sk_nihilanth_health1, cv_sk_nihilanth_health2, cv_sk_nihilanth_health3, cv_sk_nihilanth_zap1, cv_sk_nihilanth_zap2, cv_sk_nihilanth_zap3,
    cv_sk_scientist_health1, cv_sk_scientist_health2, cv_sk_scientist_health3, cv_sk_snark_health1, cv_sk_snark_health2, cv_sk_snark_health3,
    cv_sk_snark_dmg_bite1, cv_sk_snark_dmg_bite2, cv_sk_snark_dmg_bite3, cv_sk_snark_dmg_pop1, cv_sk_snark_dmg_pop2, cv_sk_snark_dmg_pop3,
    cv_sk_zombie_health1, cv_sk_zombie_health2, cv_sk_zombie_health3, cv_sk_zombie_dmg_one_slash1, cv_sk_zombie_dmg_one_slash2, cv_sk_zombie_dmg_one_slash3,
    cv_sk_zombie_dmg_both_slash1, cv_sk_zombie_dmg_both_slash2, cv_sk_zombie_dmg_both_slash3, cv_sk_turret_health1, cv_sk_turret_health2,
    cv_sk_turret_health3, cv_sk_miniturret_health1, cv_sk_miniturret_health2, cv_sk_miniturret_health3, cv_sk_sentry_health1, cv_sk_sentry_health2,
    cv_sk_sentry_health3, cv_sk_plr_crowbar1, cv_sk_plr_crowbar2, cv_sk_plr_crowbar3, cv_sk_plr_9mm_bullet1, cv_sk_plr_9mm_bullet2, cv_sk_plr_9mm_bullet3,
    cv_sk_plr_357_bullet1, cv_sk_plr_357_bullet2, cv_sk_plr_357_bullet3, cv_sk_plr_9mmAR_bullet1, cv_sk_plr_9mmAR_bullet2, cv_sk_plr_9mmAR_bullet3,
    cv_sk_plr_9mmAR_grenade1, cv_sk_plr_9mmAR_grenade2, cv_sk_plr_9mmAR_grenade3, cv_sk_plr_buckshot1, cv_sk_plr_buckshot2, cv_sk_plr_buckshot3,
    cv_sk_plr_xbow_bolt_monster1, cv_sk_plr_xbow_bolt_monster2, cv_sk_plr_xbow_bolt_monster3, cv_sk_plr_xbow_bolt_client1, cv_sk_plr_xbow_bolt_client2,
    cv_sk_plr_xbow_bolt_client3, cv_sk_plr_rpg1, cv_sk_plr_rpg2, cv_sk_plr_rpg3, cv_sk_plr_gauss1, cv_sk_plr_gauss2, cv_sk_plr_gauss3, cv_sk_plr_egon_narrow1,
    cv_sk_plr_egon_narrow2, cv_sk_plr_egon_narrow3, cv_sk_plr_egon_wide1, cv_sk_plr_egon_wide2, cv_sk_plr_egon_wide3, cv_sk_plr_hand_grenade1,
    cv_sk_plr_hand_grenade2, cv_sk_plr_hand_grenade3, cv_sk_plr_satchel1, cv_sk_plr_satchel2, cv_sk_plr_satchel3, cv_sk_plr_tripmine1, cv_sk_plr_tripmine2,
    cv_sk_plr_tripmine3, cv_sk_12mm_bullet1, cv_sk_12mm_bullet2, cv_sk_12mm_bullet3, cv_sk_9mmAR_bullet1, cv_sk_9mmAR_bullet2, cv_sk_9mmAR_bullet3,
    cv_sk_9mm_bullet1, cv_sk_9mm_bullet2, cv_sk_9mm_bullet3, cv_sk_hornet_dmg1, cv_sk_hornet_dmg2, cv_sk_hornet_dmg3, cv_sk_suitcharger1, cv_sk_suitcharger2,
    cv_sk_suitcharger3, cv_sk_battery1, cv_sk_battery2, cv_sk_battery3, cv_sk_healthcharger1, cv_sk_healthcharger2, cv_sk_healthcharger3, cv_sk_healthkit1,
    cv_sk_healthkit2, cv_sk_healthkit3, cv_sk_scientist_heal1, cv_sk_scientist_heal2, cv_sk_scientist_heal3, cv_sk_monster_head1, cv_sk_monster_head2,
    cv_sk_monster_head3, cv_sk_monster_chest1, cv_sk_monster_chest2, cv_sk_monster_chest3, cv_sk_monster_stomach1, cv_sk_monster_stomach2,
    cv_sk_monster_stomach3, cv_sk_monster_arm1, cv_sk_monster_arm2, cv_sk_monster_arm3, cv_sk_monster_leg1, cv_sk_monster_leg2, cv_sk_monster_leg3,
    cv_sk_player_head1, cv_sk_player_head2, cv_sk_player_head3, cv_sk_player_chest1, cv_sk_player_chest2, cv_sk_player_chest3, cv_sk_player_stomach1,
    cv_sk_player_stomach2, cv_sk_player_stomach3, cv_sk_player_arm1, cv_sk_player_arm2, cv_sk_player_arm3, cv_sk_player_leg1, cv_sk_player_leg2,
    cv_sk_player_leg3;
void Bot_RegisterCvars(void);

/* 14E260: GameDLLInit (register your console variables here; this gets called one time when the game is initialized) */
void GameDLLInit(void)
{
    static cvar_c2_t *const cvars[] = {
        &cv_displaysoundlist, &cv_mp_timelimit, &cv_mp_friendlyfire, &cv_mp_flashlight, &cv_decalfrequency, &cv_mp_allowmonsters, &cv_mp_roundtime,
        &cv_mp_buytime, &cv_mp_freezetime, &cv_mp_c4timer, &cv_mp_ghostfrequency, &cv_mp_autokick, &cv_sv_restartround, &cv_sv_restart, &cv_mp_limitteams,
        &cv_mp_autoteambalance, &cv_mp_tkpunish, &cv_mp_hostagepenalty, &cv_mp_mirrordamage, &cv_mp_logmessages, &cv_mp_bombsexplode, &cv_mp_numberofbombers,
        &cv_mp_bombmagnitude, &cv_mp_autobalance, &cv_mp_forcecamera, &cv_mp_forcechasecam, &cv_mp_mapvoteratio, &cv_mp_maxrounds, &cv_mp_winlimit,
        &cv_mp_fadetoblack, &cv_mp_match_option_preset, &cv_mp_logdetail, &cv_mp_startmoney, &cv_mp_maxplayerweapons, &cv_mp_maxteamweapons, &cv_mp_playerid,
        &cv_allow_spectators, &cv_mp_chattime, &cv_mp_kickpercent, &cv_mp_fragsleft, &cv_mp_timeleft, &cv_sk_agrunt_health1, &cv_sk_agrunt_health2,
        &cv_sk_agrunt_health3, &cv_sk_agrunt_dmg_punch1, &cv_sk_agrunt_dmg_punch2, &cv_sk_agrunt_dmg_punch3, &cv_sk_apache_health1, &cv_sk_apache_health2,
        &cv_sk_apache_health3, &cv_sk_barney_health1, &cv_sk_barney_health2, &cv_sk_barney_health3, &cv_sk_bullsquid_health1, &cv_sk_bullsquid_health2,
        &cv_sk_bullsquid_health3, &cv_sk_bullsquid_dmg_bite1, &cv_sk_bullsquid_dmg_bite2, &cv_sk_bullsquid_dmg_bite3, &cv_sk_bullsquid_dmg_whip1,
        &cv_sk_bullsquid_dmg_whip2, &cv_sk_bullsquid_dmg_whip3, &cv_sk_bullsquid_dmg_spit1, &cv_sk_bullsquid_dmg_spit2, &cv_sk_bullsquid_dmg_spit3,
        &cv_sk_bigmomma_health_factor1, &cv_sk_bigmomma_health_factor2, &cv_sk_bigmomma_health_factor3, &cv_sk_bigmomma_dmg_slash1,
        &cv_sk_bigmomma_dmg_slash2, &cv_sk_bigmomma_dmg_slash3, &cv_sk_bigmomma_dmg_blast1, &cv_sk_bigmomma_dmg_blast2, &cv_sk_bigmomma_dmg_blast3,
        &cv_sk_bigmomma_radius_blast1, &cv_sk_bigmomma_radius_blast2, &cv_sk_bigmomma_radius_blast3, &cv_sk_gargantua_health1, &cv_sk_gargantua_health2,
        &cv_sk_gargantua_health3, &cv_sk_gargantua_dmg_slash1, &cv_sk_gargantua_dmg_slash2, &cv_sk_gargantua_dmg_slash3, &cv_sk_gargantua_dmg_fire1,
        &cv_sk_gargantua_dmg_fire2, &cv_sk_gargantua_dmg_fire3, &cv_sk_gargantua_dmg_stomp1, &cv_sk_gargantua_dmg_stomp2, &cv_sk_gargantua_dmg_stomp3,
        &cv_sk_hassassin_health1, &cv_sk_hassassin_health2, &cv_sk_hassassin_health3, &cv_sk_headcrab_health1, &cv_sk_headcrab_health2,
        &cv_sk_headcrab_health3, &cv_sk_headcrab_dmg_bite1, &cv_sk_headcrab_dmg_bite2, &cv_sk_headcrab_dmg_bite3, &cv_sk_hgrunt_health1,
        &cv_sk_hgrunt_health2, &cv_sk_hgrunt_health3, &cv_sk_hgrunt_kick1, &cv_sk_hgrunt_kick2, &cv_sk_hgrunt_kick3, &cv_sk_hgrunt_pellets1,
        &cv_sk_hgrunt_pellets2, &cv_sk_hgrunt_pellets3, &cv_sk_hgrunt_gspeed1, &cv_sk_hgrunt_gspeed2, &cv_sk_hgrunt_gspeed3, &cv_sk_houndeye_health1,
        &cv_sk_houndeye_health2, &cv_sk_houndeye_health3, &cv_sk_houndeye_dmg_blast1, &cv_sk_houndeye_dmg_blast2, &cv_sk_houndeye_dmg_blast3,
        &cv_sk_islave_health1, &cv_sk_islave_health2, &cv_sk_islave_health3, &cv_sk_islave_dmg_claw1, &cv_sk_islave_dmg_claw2, &cv_sk_islave_dmg_claw3,
        &cv_sk_islave_dmg_clawrake1, &cv_sk_islave_dmg_clawrake2, &cv_sk_islave_dmg_clawrake3, &cv_sk_islave_dmg_zap1, &cv_sk_islave_dmg_zap2,
        &cv_sk_islave_dmg_zap3, &cv_sk_ichthyosaur_health1, &cv_sk_ichthyosaur_health2, &cv_sk_ichthyosaur_health3, &cv_sk_ichthyosaur_shake1,
        &cv_sk_ichthyosaur_shake2, &cv_sk_ichthyosaur_shake3, &cv_sk_leech_health1, &cv_sk_leech_health2, &cv_sk_leech_health3, &cv_sk_leech_dmg_bite1,
        &cv_sk_leech_dmg_bite2, &cv_sk_leech_dmg_bite3, &cv_sk_controller_health1, &cv_sk_controller_health2, &cv_sk_controller_health3,
        &cv_sk_controller_dmgzap1, &cv_sk_controller_dmgzap2, &cv_sk_controller_dmgzap3, &cv_sk_controller_speedball1, &cv_sk_controller_speedball2,
        &cv_sk_controller_speedball3, &cv_sk_controller_dmgball1, &cv_sk_controller_dmgball2, &cv_sk_controller_dmgball3, &cv_sk_nihilanth_health1,
        &cv_sk_nihilanth_health2, &cv_sk_nihilanth_health3, &cv_sk_nihilanth_zap1, &cv_sk_nihilanth_zap2, &cv_sk_nihilanth_zap3, &cv_sk_scientist_health1,
        &cv_sk_scientist_health2, &cv_sk_scientist_health3, &cv_sk_snark_health1, &cv_sk_snark_health2, &cv_sk_snark_health3, &cv_sk_snark_dmg_bite1,
        &cv_sk_snark_dmg_bite2, &cv_sk_snark_dmg_bite3, &cv_sk_snark_dmg_pop1, &cv_sk_snark_dmg_pop2, &cv_sk_snark_dmg_pop3, &cv_sk_zombie_health1,
        &cv_sk_zombie_health2, &cv_sk_zombie_health3, &cv_sk_zombie_dmg_one_slash1, &cv_sk_zombie_dmg_one_slash2, &cv_sk_zombie_dmg_one_slash3,
        &cv_sk_zombie_dmg_both_slash1, &cv_sk_zombie_dmg_both_slash2, &cv_sk_zombie_dmg_both_slash3, &cv_sk_turret_health1, &cv_sk_turret_health2,
        &cv_sk_turret_health3, &cv_sk_miniturret_health1, &cv_sk_miniturret_health2, &cv_sk_miniturret_health3, &cv_sk_sentry_health1, &cv_sk_sentry_health2,
        &cv_sk_sentry_health3, &cv_sk_plr_crowbar1, &cv_sk_plr_crowbar2, &cv_sk_plr_crowbar3, &cv_sk_plr_9mm_bullet1, &cv_sk_plr_9mm_bullet2,
        &cv_sk_plr_9mm_bullet3, &cv_sk_plr_357_bullet1, &cv_sk_plr_357_bullet2, &cv_sk_plr_357_bullet3, &cv_sk_plr_9mmAR_bullet1, &cv_sk_plr_9mmAR_bullet2,
        &cv_sk_plr_9mmAR_bullet3, &cv_sk_plr_9mmAR_grenade1, &cv_sk_plr_9mmAR_grenade2, &cv_sk_plr_9mmAR_grenade3, &cv_sk_plr_buckshot1, &cv_sk_plr_buckshot2,
        &cv_sk_plr_buckshot3, &cv_sk_plr_xbow_bolt_monster1, &cv_sk_plr_xbow_bolt_monster2, &cv_sk_plr_xbow_bolt_monster3, &cv_sk_plr_xbow_bolt_client1,
        &cv_sk_plr_xbow_bolt_client2, &cv_sk_plr_xbow_bolt_client3, &cv_sk_plr_rpg1, &cv_sk_plr_rpg2, &cv_sk_plr_rpg3, &cv_sk_plr_gauss1, &cv_sk_plr_gauss2,
        &cv_sk_plr_gauss3, &cv_sk_plr_egon_narrow1, &cv_sk_plr_egon_narrow2, &cv_sk_plr_egon_narrow3, &cv_sk_plr_egon_wide1, &cv_sk_plr_egon_wide2,
        &cv_sk_plr_egon_wide3, &cv_sk_plr_hand_grenade1, &cv_sk_plr_hand_grenade2, &cv_sk_plr_hand_grenade3, &cv_sk_plr_satchel1, &cv_sk_plr_satchel2,
        &cv_sk_plr_satchel3, &cv_sk_plr_tripmine1, &cv_sk_plr_tripmine2, &cv_sk_plr_tripmine3, &cv_sk_12mm_bullet1, &cv_sk_12mm_bullet2, &cv_sk_12mm_bullet3,
        &cv_sk_9mmAR_bullet1, &cv_sk_9mmAR_bullet2, &cv_sk_9mmAR_bullet3, &cv_sk_9mm_bullet1, &cv_sk_9mm_bullet2, &cv_sk_9mm_bullet3, &cv_sk_hornet_dmg1,
        &cv_sk_hornet_dmg2, &cv_sk_hornet_dmg3, &cv_sk_suitcharger1, &cv_sk_suitcharger2, &cv_sk_suitcharger3, &cv_sk_battery1, &cv_sk_battery2,
        &cv_sk_battery3, &cv_sk_healthcharger1, &cv_sk_healthcharger2, &cv_sk_healthcharger3, &cv_sk_healthkit1, &cv_sk_healthkit2, &cv_sk_healthkit3,
        &cv_sk_scientist_heal1, &cv_sk_scientist_heal2, &cv_sk_scientist_heal3, &cv_sk_monster_head1, &cv_sk_monster_head2, &cv_sk_monster_head3,
        &cv_sk_monster_chest1, &cv_sk_monster_chest2, &cv_sk_monster_chest3, &cv_sk_monster_stomach1, &cv_sk_monster_stomach2, &cv_sk_monster_stomach3,
        &cv_sk_monster_arm1, &cv_sk_monster_arm2, &cv_sk_monster_arm3, &cv_sk_monster_leg1, &cv_sk_monster_leg2, &cv_sk_monster_leg3, &cv_sk_player_head1,
        &cv_sk_player_head2, &cv_sk_player_head3, &cv_sk_player_chest1, &cv_sk_player_chest2, &cv_sk_player_chest3, &cv_sk_player_stomach1,
        &cv_sk_player_stomach2, &cv_sk_player_stomach3, &cv_sk_player_arm1, &cv_sk_player_arm2, &cv_sk_player_arm3, &cv_sk_player_leg1, &cv_sk_player_leg2,
        &cv_sk_player_leg3,
    };
    g_psv_gravity = g_engfuncs.pfnCVarGetPointer("sv_gravity");
    g_psv_aim = g_engfuncs.pfnCVarGetPointer("sv_aim");
    g_footsteps = g_engfuncs.pfnCVarGetPointer("mp_footsteps");
    g_psv_accelerate = g_engfuncs.pfnCVarGetPointer("sv_accelerate");
    g_psv_friction = g_engfuncs.pfnCVarGetPointer("sv_friction");
    g_psv_stopspeed = g_engfuncs.pfnCVarGetPointer("sv_stopspeed");
    for (unsigned i = 0; i < sizeof(cvars) / sizeof(cvars[0]); i++) g_engfuncs.pfnCVarRegister(cvars[i]);
    Bot_RegisterCvars();
    g_engfuncs.pfnServerCommand("exec skill.cfg\n");
}
