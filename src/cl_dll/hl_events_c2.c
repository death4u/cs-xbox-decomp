/* hl_events_c2.c: the table of the events that the server plays on the clients (hlsdk cl_dll/hl/hl_events.cpp) */
#include "ev_hldm_c2.h"
void EV_FireGlock1(event_args_t *args); void EV_FireGlock2(event_args_t *args); void EV_FireShotGunSingle(event_args_t *args);
void EV_FireShotGunDouble(event_args_t *args); void EV_FireMP5(event_args_t *args); void EV_FirePython(event_args_t *args);
void EV_FireGauss(event_args_t *args); void EV_SpinGauss(event_args_t *args); void EV_TrainPitchAdjust(event_args_t *args);
void EV_VehiclePitchAdjust(event_args_t *args); void EV_FireUSP(event_args_t *args); void EV_FireMP5N(event_args_t *args);
void EV_FireAK47(event_args_t *args); void EV_FireAUG(event_args_t *args); void EV_FireDEAGLE(event_args_t *args);
void EV_FireG3SG1(event_args_t *args); void EV_FireSG550(event_args_t *args); void EV_FireGlock18(event_args_t *args);
void EV_FireM249(event_args_t *args); void EV_FireM3(event_args_t *args); void EV_FireM4A1(event_args_t *args);
void EV_FireMAC10(event_args_t *args); void EV_FireP90(event_args_t *args); void EV_FireP228(event_args_t *args);
void EV_FireAWP(event_args_t *args); void EV_FireScout(event_args_t *args); void EV_FireSG552(event_args_t *args);
void EV_FireTMP(event_args_t *args); void EV_FireFiveSeven(event_args_t *args); void EV_FireUMP45(event_args_t *args);
void EV_FireXM1014(event_args_t *args); void EV_FireEliteLeft(event_args_t *args); void EV_FireEliteRight(event_args_t *args);
void EV_Knife(event_args_t *args); void EV_FireGalil(event_args_t *args); void EV_FireFamas(event_args_t *args);
void EV_DecalReset(event_args_t *args); void EV_FireShieldGun(event_args_t *args); void EV_Explosion(event_args_t *args);
void EV_C4Explosion(event_args_t *args); void EV_CreateSmoke(event_args_t *args); void EV_CreateGlass(event_args_t *args);

/* 1DE3E0: Game_HookEvents */
void Game_HookEvents(void)
{
    gEngfuncs.pfnHookEvent("events/glock1.sc", EV_FireGlock1);
    gEngfuncs.pfnHookEvent("events/glock2.sc", EV_FireGlock2);
    gEngfuncs.pfnHookEvent("events/shotgun1.sc", EV_FireShotGunSingle);
    gEngfuncs.pfnHookEvent("events/shotgun2.sc", EV_FireShotGunDouble);
    gEngfuncs.pfnHookEvent("events/mp5.sc", EV_FireMP5);
    gEngfuncs.pfnHookEvent("events/python.sc", EV_FirePython);
    gEngfuncs.pfnHookEvent("events/gauss.sc", EV_FireGauss);
    gEngfuncs.pfnHookEvent("events/gaussspin.sc", EV_SpinGauss);
    gEngfuncs.pfnHookEvent("events/train.sc", EV_TrainPitchAdjust);
    gEngfuncs.pfnHookEvent("events/vehicle.sc", EV_VehiclePitchAdjust);
    gEngfuncs.pfnHookEvent("events/usp.sc", EV_FireUSP);
    gEngfuncs.pfnHookEvent("events/mp5n.sc", EV_FireMP5N);
    gEngfuncs.pfnHookEvent("events/ak47.sc", EV_FireAK47);
    gEngfuncs.pfnHookEvent("events/aug.sc", EV_FireAUG);
    gEngfuncs.pfnHookEvent("events/deagle.sc", EV_FireDEAGLE);
    gEngfuncs.pfnHookEvent("events/g3sg1.sc", EV_FireG3SG1);
    gEngfuncs.pfnHookEvent("events/sg550.sc", EV_FireSG550);
    gEngfuncs.pfnHookEvent("events/glock18.sc", EV_FireGlock18);
    gEngfuncs.pfnHookEvent("events/m249.sc", EV_FireM249);
    gEngfuncs.pfnHookEvent("events/m3.sc", EV_FireM3);
    gEngfuncs.pfnHookEvent("events/m4a1.sc", EV_FireM4A1);
    gEngfuncs.pfnHookEvent("events/mac10.sc", EV_FireMAC10);
    gEngfuncs.pfnHookEvent("events/p90.sc", EV_FireP90);
    gEngfuncs.pfnHookEvent("events/p228.sc", EV_FireP228);
    gEngfuncs.pfnHookEvent("events/awp.sc", EV_FireAWP);
    gEngfuncs.pfnHookEvent("events/scout.sc", EV_FireScout);
    gEngfuncs.pfnHookEvent("events/sg552.sc", EV_FireSG552);
    gEngfuncs.pfnHookEvent("events/tmp.sc", EV_FireTMP);
    gEngfuncs.pfnHookEvent("events/fiveseven.sc", EV_FireFiveSeven);
    gEngfuncs.pfnHookEvent("events/ump45.sc", EV_FireUMP45);
    gEngfuncs.pfnHookEvent("events/xm1014.sc", EV_FireXM1014);
    gEngfuncs.pfnHookEvent("events/elite_left.sc", EV_FireEliteLeft);
    gEngfuncs.pfnHookEvent("events/elite_right.sc", EV_FireEliteRight);
    gEngfuncs.pfnHookEvent("events/knife.sc", EV_Knife);
    gEngfuncs.pfnHookEvent("events/galil.sc", EV_FireGalil);
    gEngfuncs.pfnHookEvent("events/famas.sc", EV_FireFamas);
    gEngfuncs.pfnHookEvent("events/decal_reset.sc", EV_DecalReset);
    gEngfuncs.pfnHookEvent("events/shieldgun.sc", EV_FireShieldGun);
    gEngfuncs.pfnHookEvent("events/explosion.sc", EV_Explosion);
    gEngfuncs.pfnHookEvent("events/C4Explosion.sc", EV_C4Explosion);
    gEngfuncs.pfnHookEvent("events/createsmoke.sc", EV_CreateSmoke);
    gEngfuncs.pfnHookEvent("events/createexplo.sc", EV_CreateSmoke);
    gEngfuncs.pfnHookEvent("events/create_glass.sc", EV_CreateGlass);
}
